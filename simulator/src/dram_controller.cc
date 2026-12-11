/*
 *    Copyright 2023 The ChampSim Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "dram_controller.h"

#include <algorithm>
#include <cfenv>
#include <cmath>
#include <cstdlib>  // for std::getenv
#include <fstream>  // for ifstream, ofstream
#include <iomanip>  // for std::setw
#include <unistd.h> // for readlink, STDOUT_FILENO

#include <sys/stat.h> // for fstat, S_ISREG
// #include <iostream> // for std::cout

#include "champsim.h"
#include "champsim_constants.h"
#include "channel.h"
#include "deadlock.h"
#include "instruction.h"
#include "ooo_cpu.h" // ✅ extern 변수 포함된 헤더 추가
#include "switch.h"
#include "util/span.h"
#include <fmt/core.h>
#ifdef SWITCH_DRAMSIM_MODE
#include "dramsim3_wrapper.hpp"
#endif

// ========== [GLOBAL DIRECTORY] Definition ==========
std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;
#ifdef FSCALE_DIRECTORY_SCALING
std::array<uint64_t, DRAM_CHANNELS> global_directory_dummy_entries{};
uint64_t global_dummy_buffer_evictions = 0;
static uint64_t global_dummy_local_replacements = 0;
static uint64_t global_dummy_periodic_evictions = 0;

bool directory_consume_dummy(uint32_t channel_id)
{
  if (global_directory_dummy_entries[channel_id] == 0)
    return false;
  --global_directory_dummy_entries[channel_id];
  return true;
}
#endif

static std::size_t directory_logical_size(uint32_t channel_id)
{
  const auto real_entries = global_directory_table[channel_id].size();
#ifdef FSCALE_DIRECTORY_SCALING
  return real_entries + global_directory_dummy_entries[channel_id];
#else
  return real_entries;
#endif
}

static bool directory_logically_full(uint32_t channel_id)
{
  return directory_logical_size(channel_id) >= static_cast<std::size_t>(TABLE_ENTRY_COUNT);
}

static bool directory_replace_dummy(uint32_t channel_id)
{
#ifdef FSCALE_DIRECTORY_SCALING
  if (directory_consume_dummy(channel_id)) {
    ++global_dummy_local_replacements;
    return true;
  }
#else
  (void)channel_id;
#endif
  return false;
}

// 벤치마크 이름 추출 함수
std::string extract_benchmark_name()
{
  extern char** argv_global;
  extern int argc_global;

  if (argc_global > 1) {
    std::string trace_path = argv_global[1];
    size_t last_slash = trace_path.find_last_of("/\\");
    std::string filename = (last_slash != std::string::npos) ? trace_path.substr(last_slash + 1) : trace_path;

    // _thread_pa_included_0.trace 부분 제거
    size_t underscore_pos = filename.find("_thread_pa_included");
    if (underscore_pos != std::string::npos) {
      return filename.substr(0, underscore_pos);
    }

    // .trace 확장자 제거
    size_t dot_pos = filename.find_last_of(".");
    if (dot_pos != std::string::npos) {
      return filename.substr(0, dot_pos);
    }

    return filename;
  }

  return "unknown";
}

///// SF implementation by_mj//////
#include <tuple> // tuple 사용
#include <vector>
std::vector<double> occupancy_vec(DRAM_CHANNELS, 0.0);
std::vector<DelayedEvictionEntry> delayed_eviction_list[DRAM_CHANNELS];
std::vector<RequestRecord> request_list[DRAM_CHANNELS];

// Global channel-0 directory profiling stats (used by OI and baseline 8-case summary)
DirectoryOpStats ch0_dir_stats;

// Per-channel 8-case counters for periodic debug output.
// This is intentionally independent from compile-time profiling mode toggles.
std::array<DirectoryOpStats, DRAM_CHANNELS> baseline_8case_stats;

#ifdef REDIRECTION_WITH_BASELINE
struct RedirectionWithBaselineStats {
  uint64_t record_hits = 0;
  uint64_t record_misses = 0;
  uint64_t redirect_hits = 0;
  uint64_t redirect_inserts = 0;
  uint64_t redirect_recoveries = 0;
  uint64_t remote_penalties = 0;
  uint64_t flush_events = 0;
  uint64_t flush_evictions = 0;
  uint64_t target_full_events = 0;
  uint64_t global_invalid_skips = 0;
};

static RedirectionWithBaselineStats redir_base_stats;
#endif

// REDIRECTION_MODE
std::vector<TrackingStats> tracking_table(DRAM_CHANNELS);
std::vector<std::unordered_map<uint64_t, RedirectRecord>> record_table(DRAM_CHANNELS);

extern std::vector<uint64_t> g_cpu_instr_count; // 각 CPU 별 instruction count 저장
extern uint64_t global_sim_cycle;               // by_mj
extern uint64_t switch_access_count;            // ✅ Switch access count 전역 변수 (by_mj)
extern uint64_t global_num_retired;             // by_mj
extern uint64_t global_remote_penalty_count;    // by_mj
extern uint64_t total_dram_access;              // ✅ Total DRAM access count 전역 변수 (by_mj)

static bool global_valid = true;
static bool new_record_global_valid = true;
// 전역 혹은 클래스 멤버로
std::vector<bool> flush_done(DRAM_CHANNELS, false);

#ifdef SCENARIO_PROFILE
// Warmup scenario (b): RFO arrives for an already shared directory entry.
static uint64_t warmup_scenario_b_event_count = 0;
static uint64_t warmup_scenario_b_cumulative_sharers = 0;

// Main phase: count accesses that hit a line currently in MESI_M.
static uint64_t main_m_state_access_count = 0;

// Warmup phase: count accesses that hit a line currently in MESI_M (RQ path only).
static uint64_t warmup_scenario_c_event_count = 0;

// Warmup scenario (d): count directory-full events in warmup RQ miss path.
static uint64_t warmup_scenario_d_event_count = 0;

// Warmup scenario (d): cumulative sharer count of evicted victim lines.
static uint64_t warmup_scenario_d_cumulative_sharers = 0;
#endif

// std::queue<std::tuple<uint64_t, uint64_t, uint64_t>> eviction_queue; // (addr, v_addr, cpu_mask)

///// SF implementation by_mj//////

// temp_interleave 값 카운트 배열
// std::vector<int> temp_interleave_counts(DRAM_CHANNELS, 0);

uint64_t cycles(double time, int io_freq)
{
  std::fesetround(FE_UPWARD);
  auto result = std::lrint(time * io_freq);
  return result < 0 ? 0 : static_cast<uint64_t>(result);
}

// ✅ 전역 MEMORY_CONTROLLER 포인터 (DRAMSim3 콜백에서 사용)
static MEMORY_CONTROLLER* g_memory_controller = nullptr;

// ✅ DRAMSim3 주파수 상수 정의
constexpr double DRAMSIM_FREQ_GHZ = 2.4;    // DRAMSim3 주파수 (GHz)
constexpr double HOST_FREQ_GHZ = 3.6;       // 호스트(ChampSim) 주파수 (GHz)
constexpr double BASE_FREQ_GHZ = 2.4;       // 기준 주파수 (1.2GHz) (read latency를 구하기 위한것이므로 바꾸지 말기.) 원래는 1.2로 했었음. 지금 2.4면 DDR5-4800
constexpr uint64_t BASE_READ_LATENCY = 340; // 기준 read latency (340 cycles at 1.2GHz). 이것도 scaling 됨.

// ✅ DRAM 용량별 상수는 champsim.h에서 정의됨

// ✅ DRAMSim3 콜백에서 dramsim_finished 플래그 설정하는 전역 함수
void set_dramsim_finished_for_address(uint64_t address)
{
  if (g_memory_controller == nullptr) {
    fmt::print("[WARNING] Memory controller not available for address: 0x{:x}\n", address);
    return;
  }

  // 모든 채널의 bank_request를 확인하여 해당 주소의 dramsim_finished를 true로 설정
  for (auto& channel : g_memory_controller->channels) {
    for (auto& bank_req : channel.bank_request) {
      if (bank_req.valid && bank_req.pkt->has_value() && bank_req.pkt->value().address == address && !bank_req.dramsim_finished) {
        bank_req.dramsim_finished = true;

        // ✅ DRAMSim3 레이턴시 계산
        uint64_t dramsim3_latency = global_sim_cycle - bank_req.pkt->value().sent_global_sim_cycle;

        // ✅ 주파수에 따른 read latency 자동 계산 (비례)
        uint64_t read_latency = static_cast<uint64_t>(BASE_READ_LATENCY * (DRAMSIM_FREQ_GHZ / BASE_FREQ_GHZ));

        // // ✅ DRAM 용량별 penalty 계산 (카운터 기반 - 정확한 횟수 보장)
        uint64_t capacity_penalty = 0;

        // // ✅ 절대값 threshold 기반 penalty 계산 (48, 36, 24, 12, 1)
        // int penalty_count_per_100 = 0;

        // if (switch_access_count > 48) {      // 48 이상
        //     penalty_count_per_100 = 17;  // 100번 중 17번
        // } else if (switch_access_count > 36) { // 36 이상
        //     penalty_count_per_100 = 18;  // 100번 중 18번
        // } else if (switch_access_count > 24) { // 24 이상
        //     penalty_count_per_100 = 19;  // 100번 중 19번
        // } else if (switch_access_count > 12) { // 12 이상
        //     penalty_count_per_100 = 21;  // 100번 중 21번
        // } else if (switch_access_count > 1) {  // 1 이상
        //     penalty_count_per_100 = 32;  // 100번 중 32번
        // } else {
        //     penalty_count_per_100 = 0;   // 1 이하면 penalty 없음
        // }

        // // ✅ 누적 penalty 횟수 추적 (switch_access_count 증가에 따라 비례적으로 penalty 적용)
        // if (penalty_count_per_100 > 0) {
        //     static uint64_t total_penalty_applied = 0;

        //     // 현재까지 적용되어야 할 총 penalty 횟수 계산
        //     uint64_t expected_total_penalties = (switch_access_count * penalty_count_per_100) / 100;

        //     // 아직 적용하지 않은 penalty가 있다면 적용
        //     if (expected_total_penalties > total_penalty_applied) {
        //         capacity_penalty = SWITCH_ROUND_TRIP_PENALTY;
        //         total_penalty_applied++;
        //         // fmt::print("  [CALLBACK CUMULATIVE] PENALTY APPLIED | Applied: {} | Expected: {} | Access: {}\n",
        //         //            total_penalty_applied, expected_total_penalties, switch_access_count);
        //     } else {
        //         capacity_penalty = 0;
        //     }
        // }

        // ✅ 총 레이턴시 = DRAMSim3 + read_latency + capacity_penalty
        uint64_t total_latency = dramsim3_latency + read_latency + capacity_penalty;
        // uint64_t total_latency = dramsim3_latency + capacity_penalty;
        // uint64_t total_latency = dramsim3_latency + capacity_penalty; //for speed test
        // uint64_t total_latency = dramsim3_latency + capacity_penalty; //for speed test
        bank_req.event_cycle += total_latency;

        // // ✅ DRAMSim3 콜백 완료 출력 (용량 상태 포함)
        // fmt::print("[DRAMSIM_CALLBACK] Address: {:#x} | DRAMSim3: {} | read: {} | bank_req.event_cycle: {} | total: {} | ns: {:.1f} | sent_current_cycle: {}
        // | current_cycle: {}\n",
        //  address, dramsim3_latency, read_latency, bank_req.event_cycle,  total_latency, total_latency / 3.6, bank_req.pkt->value().sent_current_cycle,
        //  g_memory_controller->current_cycle);

        // ✅ DRAMSim3 콜백 완료 출력
        // fmt::print("[DRAMSIM_CALLBACK] Address: {:#x} | sent_current_cycle: {} | current_cycle: {} | DRAMSim3_latency: {} cycles | new_event_cycle: {}\n",
        //            address,
        //            bank_req.pkt->value().sent_current_cycle,
        //            g_memory_controller->current_cycle,
        //            dramsim3_latency,
        //            bank_req.event_cycle);
        return;
      }
    }
  }
}

MEMORY_CONTROLLER::MEMORY_CONTROLLER(double freq_scale, int io_freq, double t_rp, double t_rcd, double t_cas, double turnaround,
                                     std::vector<channel_type*>&& ul)
    : champsim::operable(freq_scale), queues(std::move(ul)), tRP(cycles(t_rp / 1000, io_freq)), tRCD(cycles(t_rcd / 1000, io_freq)),
      tCAS(cycles(t_cas / 1000, io_freq)), DRAM_DBUS_TURN_AROUND_TIME(cycles(turnaround / 1000, io_freq)),
      DRAM_DBUS_RETURN_TIME(cycles(std::ceil(BLOCK_SIZE) / std::ceil(DRAM_CHANNEL_WIDTH), 1))
{
  // fmt::print("[MEMORY_CONTROLLER] freq_scale: {}\n", freq_scale);
  // channel_tables is now a reference to global_directory_table, no initialization needed

#ifdef FSCALE_DIRECTORY_SCALING
  global_directory_dummy_entries.fill(static_cast<uint64_t>(TABLE_ENTRY_COUNT));
  fmt::print("[VIRTUAL_FULL_DIRECTORY_CONFIG] channels={} entries_per_gfd={} total_dummy_entries={} table_multiplier={} cores={}\n",
             DRAM_CHANNELS, static_cast<uint64_t>(TABLE_ENTRY_COUNT),
             static_cast<uint64_t>(TABLE_ENTRY_COUNT) * static_cast<uint64_t>(DRAM_CHANNELS), TABLE_ENTRY_COUNT_MULTIPLIER, NUM_CPUS);
#endif

#ifdef SWITCH_CACHE_CONFIG
#if defined(FSCALE_DIRECTORY_EVALUATION)
  // Use SWITCH_CACHE_SIZE as a capacity limit, not as eager pre-allocation.
  // This mirrors queue-style behavior and avoids huge startup allocations.
  switch_dir_cache.clear();
#else
  switch_dir_cache.assign(SWITCH_CACHE_SIZE, switch_cache_entry{});
#endif
#endif

#ifdef SWITCH_DRAMSIM_MODE
  // DRAMSim3 인스턴스 초기화 (static으로 한 번만 생성)
  static bool dramsim3_initialized = false;
  static DRAMSim3_DRAM* shared_dramsim3_instance = nullptr;

  if (!dramsim3_initialized) {
    try {
      // 벤치마크 이름 추출 (main 함수의 argv[1]에서 추출)
      std::string benchmark_name = "default";
      // 환경변수나 프로그램 인자에서 벤치마크 이름 추출 시도
      if (const char* env_name = std::getenv("BENCHMARK_NAME")) {
        benchmark_name = env_name;
      } else {
        // 프로세스 이름에서 추출 (fallback)
        std::ifstream cmdline("/proc/self/cmdline");
        std::string args;
        if (cmdline.is_open()) {
          std::getline(cmdline, args, '\0'); // 첫 번째 인자 (실행파일)
          std::getline(cmdline, args, '\0'); // 두 번째 인자 (첫 번째 트레이스)
          if (!args.empty()) {
            // 파일 경로에서 벤치마크 이름 추출 (예: bfs_thread_pa_included_0.trace -> bfs)
            size_t pos = args.find_last_of('/');
            if (pos != std::string::npos) {
              args = args.substr(pos + 1);
            }
            pos = args.find('_');
            if (pos != std::string::npos) {
              benchmark_name = args.substr(0, pos);
            }
          }
          cmdline.close();
        }
      }

      // 실행 파일 경로 기준으로 설정 파일 경로 구성
      std::string config_path = "dramsim3_ini/DDR5_128GB_16ch_4800222.ini";
      // std::string config_path = "dramsim3_ini/DDR3_8Gb_x4_1866.ini";

      // 설정 파일이 없으면 기본 설정 사용
      std::ifstream config_test(config_path);
      if (!config_test.good()) {
        fmt::print("[WARNING] Config file {} not found, using embedded default config\n", config_path);
        // 임시 기본 설정 파일 생성 (벤치마크별 출력 파일명 포함)
        config_path = "/tmp/dramsim3_" + benchmark_name + ".ini";
        std::ofstream default_config(config_path);
        default_config << R"([dram_structure]
[dram_structure]
protocol = DDR4
bankgroups = 8
banks_per_group = 4
rows = 262144
columns = 2048
device_width = 4
BL = 16

[timing]
tCK = 0.416
AL = 0
CL = 40
CWL = 38 # CL-2 according to some MICRON DDR5 SDRAM datasheet
tRCD = 40
tRP = 40
tRAS = 77
tRFC = 984
tRFCb = 528 
tREFI = 9360
tREFIb = 4680 # All parameters above this have been cross checked
tRPRE = 1 # not used in dramsim3
tWPRE = 2 # not used in dramsim3
tRRD_S = 8 # from DDR5 manual
tRRD_L = 12 # from DDR5 manual
tWTR_S = 54  # CWL+WBL/2+tWR-tRTP
tWTR_L = 24 # CWL+WBL/2 + 10ns
tFAW = 32 # 13.333ns
tWR = 72 # from DDR5 manual
tRTP = 18 # from DDR5 manual
tCCD_S = 8 # from DDR5 manual
tCCD_L = 12 # from DDR5 manual
tCKE = 8 # not used in dramsim3
tCKESR = 13 # tCSH_SRexit
tXS = 984  # tRFC
tXP = 18 # from DDR5 manual
tRTRS = 2 # 1.5 tCK 

[power]
VDD = 1.2 #didn't model power
IDD0 = 57
IPP0 = 3.0
IDD2P = 25
IDD2N = 37
IDD3P = 43
IDD3N = 52
IDD4W = 150
IDD4R = 168
IDD5AB = 250
IDD6x = 30

[system]
channel_size = 65536 #?
channels = 4
bus_width = 32
#address_mapping = rorababgcoch #wtv. default
#address_mapping = rorababgcoch
#address_mapping = rocorababgch
address_mapping = rocorababgch
queue_structure = PER_BANK
refresh_policy = RANK_LEVEL_STAGGERED
row_buf_policy = CLOSE_PAGE
cmd_queue_size = 32 #originally 8. idk if 32 is right, but should be OK to overprovision
trans_queue_size = 32


[other]
epoch_period = 1587301
// epoch_period = 1
output_level = 1
output_prefix = DDR5_baseline_)"
                              + benchmark_name + R"(_16ch_
; DDR5_32GB_2ch_4800.ini config content summary above. this config is DDR5_128GB_16ch_4800.ini!
)";
        default_config.close();
      }

      // 리디렉션된 출력 경로에서 디렉토리 추출
      std::string output_dir = ".";

      // stdout이 파일로 리디렉션되었는지 확인
      struct stat stat_buf;
      if (fstat(STDOUT_FILENO, &stat_buf) == 0 && S_ISREG(stat_buf.st_mode)) {
        // stdout이 일반 파일로 리디렉션된 경우, /proc/self/fd/1을 통해 경로 확인
        char link_path[256];
        ssize_t len = readlink("/proc/self/fd/1", link_path, sizeof(link_path) - 1);
        if (len > 0) {
          link_path[len] = '\0';
          std::string stdout_path(link_path);

          // 파일명에서 디렉토리 부분 추출
          size_t last_slash = stdout_path.find_last_of("/");
          if (last_slash != std::string::npos) {
            output_dir = stdout_path.substr(0, last_slash);
            fmt::print("[DRAMSim3] Detected stdout redirection to: {}, using output_dir: {}\n", stdout_path, output_dir);
          }
        }
      }

      // 환경 변수가 설정되어 있으면 해당 디렉토리 사용 (우선순위 높음)
      const char* result_dir = std::getenv("RESULT_DIR");
      if (result_dir != nullptr) {
        output_dir = result_dir;
        fmt::print("[DRAMSim3] Using RESULT_DIR environment variable: {}\n", output_dir);
      }

      shared_dramsim3_instance = new DRAMSim3_DRAM(freq_scale, config_path, output_dir);
      fmt::print("[DRAMSim3] Shared instance initialized successfully with freq_scale: {}, output_dir: {}\n", freq_scale, output_dir);
      dramsim3_initialized = true;
    } catch (const std::exception& e) {
      fmt::print("[ERROR] DRAMSim3 initialization failed: {}\n", e.what());
      shared_dramsim3_instance = nullptr;
    } catch (...) {
      fmt::print("[ERROR] Unknown exception during DRAMSim3 initialization\n");
      shared_dramsim3_instance = nullptr;
    }
  }

  dramsim3_instance = shared_dramsim3_instance;
  fmt::print("[DEBUG] DRAMSim3_DRAM enabled mode - init complete\n");

#endif

  // ✅ 전역 포인터 설정 (DRAMSim3 콜백에서 사용)
  g_memory_controller = this;
}

MEMORY_CONTROLLER::~MEMORY_CONTROLLER()
{
  // ✅ 전역 포인터 정리
  if (g_memory_controller == this) {
    g_memory_controller = nullptr;
  }

#ifdef SWITCH_DRAMSIM_MODE
  // DRAMSim3 instance는 static shared instance이므로 여기서 삭제하지 않음
  // 프로그램 종료시 자동으로 정리됨
  dramsim3_instance = nullptr;
  fmt::print("[DEBUG] MEMORY_CONTROLLER destroyed (DRAMSim3 instance preserved)\n");

#else
  fmt::print("[DEBUG] MEMORY_CONTROLLER destroyed (ChampSim default mode)\n");
#endif
}

long MEMORY_CONTROLLER::operate()
{
  long progress{0};

#ifdef SWITCH_DRAMSIM_MODE
  // ✅ 매 사이클마다 DRAMSim3 클럭 진행 (콜백 실행을 위해 필수)
  static double dramsim3_cycle_accum = 0.0;
  const double freq_scale_for_dramsim3 = HOST_FREQ_GHZ / DRAMSIM_FREQ_GHZ;

  dramsim3_cycle_accum += 1.0;
  if (dramsim3_instance != nullptr) {
    if (dramsim3_cycle_accum >= freq_scale_for_dramsim3) {
      dramsim3_instance->operate();
      dramsim3_cycle_accum -= freq_scale_for_dramsim3;
    }
  }

#endif

//여기 동작 자체가 switch
  initiate_requests();
//아래 RQ 돌면서 channel 도는것부터가 dram gfd임.

  // while (!cache_miss_eviction_queue.empty()) {

  //   EvictionMessage evicted_entry = cache_miss_eviction_queue.front();
  //   cache_miss_eviction_queue.pop();

  //   uint64_t evicted_p_addr = evicted_entry.evicted_p_address;
  //   uint64_t evicted_v_addr = evicted_entry.evicted_v_address;
  //   uint64_t evicted_cpu_mask = evicted_entry.cpu_bitmask;
  //   uint64_t evicted_tag = evicted_p_addr / 64; // ✅ Tag 계산

  //   // ✅ Eviction이 DRAM으로 전달되는지 확인하는 디버그 로그
  //   fmt::print("[DRAM_EVICTION] Received eviction | p_addr: {:#x} | v_addr: {:#x} | CPU Num: {} | Queue Size: {} | Cycle: {}\n", evicted_p_addr,
  //    evicted_v_addr, evicted_cpu_mask, cache_miss_eviction_queue.size(), current_cycle);

  //   // ✅ DRAM 채널 테이블에서 tag lookup 수행
  //   uint32_t channel_id = dram_get_channel(evicted_p_addr);
  //   auto& table = channel_tables[channel_id];

  //   auto it = std::find_if(table.begin(), table.end(), [&](uint64_t e) { return (e >> 10) == evicted_tag; });

  //   if (it != table.end()) {
  //     // ✅ 기존 CPU 마스크에서 요청한 CPU 비트 지우기
  //     uint64_t current_mask = (*it & 0xFFULL); // 하위 8비트만 추출 (CPU Mask)
  //     uint64_t clear_mask = 1ULL << evicted_cpu_mask; // 현재 요청한 CPU의 비트 생성
  //     current_mask &= ~clear_mask;  // 해당 CPU 비트만 클리어
  //     // current_mask &= ~evicted_cpu_mask;       // 요청한 CPU 비트 제거

  //     // if (std::bitset<8>(current_mask).count() >= 2) { // 1의 개수가 2개 이상인지 확인

  //     // fmt::print("[DRAM_EVICTION_HIT] Channel: {} | Evicted Address: {:#x} | Evicted Tag: {:#x} | Found in Table | CPU Mask: {:08b} | Table Size: {}/{} |
  //     "
  //     //   "Request CPU: {}\n",
  //     //   channel_id, evicted_p_addr, evicted_tag, current_mask, table.size(), TABLE_ENTRY_COUNT, evicted_cpu_mask);
  //     // }

  //     if (current_mask == 0) {
  //       // ✅ HIT 발생 시 디버그 프린트
  //       // fmt::print("[DRAM_EVICTION_HIT] Channel: {} | Evicted Address: {:#x} | Evicted Tag: {:#x} | Found in Table | CPU Mask: {:08b} | Table Size: {}/{}
  //       | "
  //       // "Request CPU: {}\n",
  //       // channel_id, evicted_p_addr, evicted_tag, current_mask, table.size(), TABLE_ENTRY_COUNT, evicted_cpu_mask);

  //       // uint64_t accessed_entry = *it;
  //       table.erase(it); // 기존 위치에서 제거
  //     }
  //   } else {
  //     // ✅ MISS 발생 시 디버그 프린트
  //     // fmt::print("[DRAM_EVICTION_MISS] Channel: {} | Evicted Tag: {:#x} | Not Found in Table | CPU Mask: {:08b} | Table Size: {}/{}\n", channel_id,
  //     // evicted_tag, evicted_cpu_mask, table.size(), TABLE_ENTRY_COUNT);
  //   }
  // }


  // GFD Ingress
  for (auto& channel : channels) {
    if (warmup) {

      for (auto& entry : channel.RQ) {
        if (entry.has_value()) {

          uint32_t channel_id = dram_get_channel(entry->address);
          channels[channel_id].sim_stats.warmup_read_count += 1;
          if (entry->type == access_type::LOAD)
            channels[channel_id].sim_stats.warmup_rq_rd_count += 1;
          else if (entry->type == access_type::RFO)
            channels[channel_id].sim_stats.warmup_rq_wr_count += 1;

          // if (channel_id > 0) {
          if (channel_id < DRAM_CHANNELS) {
            // fmt::print("dram_channel {}", DRAM_CHANNELS);
            // tag (cacheline 64 B >> 64 -> /64)
            uint64_t entry_address = entry->address;
            // fmt::print("[Warmup] Read address: {:#x}\n",entry->address);

            //   fmt::print("[Warmup] Read address: {:#x} Instruction_count: {} Current_cycle: {} Type: {}\n",
            //     entry->address,
            //     global_num_retired,
            //     current_cycle,
            //     access_type_names.at(champsim::to_underlying(entry->type))
            // );

            uint64_t tag = entry->address / 64;
            uint64_t state = (entry->type == access_type::RFO) ? MESI_M : MESI_S;
            uint32_t request_cpu = entry->cpu; // 요청한 CPU 번호 저장
            uint32_t access_bits = 0;

            // CPU 마스크 비트 설정 (초기값 00000000)
            uint64_t cpu_mask = 0;
            cpu_mask |= (1ULL << request_cpu); // 현재 CPU 번호 반영
            uint32_t valid_bit = 1;

            // uint64_t entry = (tag << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;
            uint64_t packed_entry = (tag << 14) | (access_bits << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;

            auto& table = channel_tables[channel_id];
            // table lookup. tag matching
            // [REFACTORING] DirectoryEntry lambda 사용
            auto it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });
            access_type request_type = entry->type;

            access_count[channel_id]++; // ✅ 해당 채널의 요청 수 증가

#ifdef SWITCH_MODE
            // SWITCH_MODE: 통합 디렉토리 테이블 접근 로직 (Warmup)
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++; // 통합 테이블 접근 수 증가

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              // LRU 업데이트
              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              // 통합 디렉토리가 가득 찬 경우 LRU eviction
              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              // 새로운 entry 추가
              uint64_t new_entry = packed_entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

#ifdef SWITCH_DRAMSIM_MODE
            // SWITCH_MODE: 통합 디렉토리 테이블 접근 로직 (Warmup)
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++; // 통합 테이블 접근 수 증가

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              // LRU 업데이트
              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              // 통합 디렉토리가 가득 찬 경우 LRU eviction
              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              // 새로운 entry 추가
              uint64_t new_entry = packed_entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

            // ========== [REFACTORING] Warmup RQ Directory Hit/Miss ==========
            if (it != table.end()) {
              // [기존 방식 - 주석처리] Bit manipulation
              // uint64_t old_entry = *it;
              // uint64_t access_bits = (old_entry >> 11) & 0x7;
              // access_bits = std::min(access_bits + 1, 7UL);
              // uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              // new_entry |= cpu_mask;
              // table.erase(it);
              // table.push_back(new_entry);

              // [새로운 방식] DirectoryEntry 메서드 사용
              uint64_t old_cpu_mask = it->cpu_mask();
              uint8_t old_state = it->state();
#ifdef SCENARIO_PROFILE
              if (request_type == access_type::RFO && old_state == MESI_S) {
                uint64_t old_sharer_count = static_cast<uint64_t>(__builtin_popcountll(old_cpu_mask));
                warmup_scenario_b_event_count++;
                warmup_scenario_b_cumulative_sharers += old_sharer_count;
              }
#endif
              it->increment_access();
              if (old_state == MESI_M) {
#ifdef SCENARIO_PROFILE
                warmup_scenario_c_event_count++;
#endif
                // Warmup RQ: clear old sharers and keep only requester in cpu mask.
                it->clear_cpu_bit(old_cpu_mask);
                it->add_cpu_mask(cpu_mask);

                if (request_type == access_type::RFO) {
                  // RFO + M: keep Modified ownership with requester-only sharer.
                  it->set_state(MESI_M);
                } else {
                  // LOAD + M: downgrade to Shared.
                  it->set_state(MESI_S);
                }
              } else {
                it->add_cpu_mask(cpu_mask);
              }

              if (request_type == access_type::RFO && old_state != MESI_M) {
                // RFO in warmup RD path takes ownership: requester-only sharer + M state.
                it->set_cpu_mask(cpu_mask);
                it->set_state(MESI_M);
              }
              DirectoryEntry updated_entry = *it;
              table.erase(it);
              table.push_back(updated_entry);
            } else {
              // Miss 발생
              miss_count[channel_id]++;

              // Warmup 중에도 directory가 꽉 차면 eviction 수행
              if (table.size() >= TABLE_ENTRY_COUNT) {
#ifdef SCENARIO_PROFILE
                warmup_scenario_d_event_count++;
#endif
                auto victim_it = std::find_if(table.begin(), table.end(), [](const DirectoryEntry& e) { return e.valid(); });
                if (victim_it != table.end()) {
#ifdef SCENARIO_PROFILE
                  warmup_scenario_d_cumulative_sharers += static_cast<uint64_t>(__builtin_popcountll(victim_it->cpu_mask()));
#endif
                  table.erase(victim_it); // Victim 제거
                }
              }

              // [새로운 방식] DirectoryEntry 객체 생성 후 push
              uint8_t warmup_state = (request_type == access_type::RFO) ? MESI_M : MESI_S;
              DirectoryEntry warmup_entry(tag, warmup_state, cpu_mask);
              warmup_entry.set_access_bits(0);
              warmup_entry.set_warmup(true); // ✅ Warmup phase entry 표시
              table.push_back(warmup_entry);
            }
            // ===============================================================
            // ✅ 일정 주기마다 채널별 상태 출력

            // fmt::print("retired instructions: {} \n",global_num_retired);
          }

          response_type response{entry->address, entry->v_address, entry->data, entry->pf_metadata, entry->instr_depend_on_me};
          for (auto ret : entry.value().to_return)
            ret->push_back(response);

          ++progress;
          entry.reset();
        }
      }

      for (auto& entry : channel.WQ) {
        if (entry.has_value()) {

          uint32_t channel_id = dram_get_channel(entry->address);
          channels[channel_id].sim_stats.warmup_write_count += 1;

          // if (channel_id > 0) {
          if (channel_id < DRAM_CHANNELS) {
            uint64_t entry_address = entry->address;
            // fmt::print("[Warmup] Write address: {:#x}\n",entry->address);
            //   fmt::print("[Warmup] Write address: {:#x} Instruction_count: {} Current_cycle: {} Type: {}\n",
            //     entry->address,
            //     global_num_retired,
            //     current_cycle,
            //     access_type_names.at(champsim::to_underlying(entry->type))
            // );

            // fmt::print("dram_channel {}", DRAM_CHANNELS);
            uint64_t tag = entry->address / 64;
            uint64_t state = 0;
            uint32_t request_cpu = entry->cpu; // 요청한 CPU 번호 저장

            // CPU 마스크 비트 설정 (초기값 00000000)
            uint64_t cpu_mask = 0;
            cpu_mask |= (1ULL << request_cpu); // 현재 CPU 번호 반영
            uint32_t valid_bit = 1;
            uint32_t access_bits = 0;

            // uint64_t entry = (tag << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;
            uint64_t entry = (tag << 14) | (access_bits << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;

            auto& table = channel_tables[channel_id];
            // table lookup. tag matching
            // [REFACTORING] DirectoryEntry lambda 사용
            auto it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });

            access_count[channel_id]++; // ✅ 해당 채널의 요청 수 증가

#ifdef SWITCH_MODE
            // SWITCH_MODE: 통합 디렉토리 테이블 접근 로직 (Warmup Write)
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++; // 통합 테이블 접근 수 증가

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              // LRU 업데이트
              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              // 통합 디렉토리가 가득 찬 경우 LRU eviction
              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              // 새로운 entry 추가
              uint64_t new_entry = entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

#ifdef SWITCH_DRAMSIM_MODE
            // SWITCH_MODE: 통합 디렉토리 테이블 접근 로직 (Warmup Write)
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++; // 통합 테이블 접근 수 증가

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              // LRU 업데이트
              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              // 통합 디렉토리가 가득 찬 경우 LRU eviction
              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              // 새로운 entry 추가
              uint64_t new_entry = entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

            // ========== [REFACTORING] Warmup WQ Directory Hit/Miss ==========
            // ⚠️ WQ는 writeback을 처리하므로 directory 업데이트 불필요
            // Main phase와 동일하게 WRITE 요청은 directory를 스킵함

            // [주석 처리] WQ는 directory 업데이트 하지 않음
            // if (it != table.end()) {
            //   // [새로운 방식] DirectoryEntry 메서드 사용
            //   it->increment_access();
            //   it->add_cpu_mask(cpu_mask);
            //   DirectoryEntry updated_entry = *it;
            //   table.erase(it);
            //   table.push_back(updated_entry);
            // } else {
            //   // Miss 발생
            //   miss_count[channel_id]++;
            //
            //   DirectoryEntry warmup_entry(tag, state, cpu_mask);
            //   warmup_entry.set_access_bits(0);
            //   table.push_back(warmup_entry);
            // }
            // ================================================================
            // ✅ 일정 주기마다 채널별 상태 출력

            // fmt::print("retired instructions: {} \n",global_num_retired);
          }

          ++progress;
        }
        entry.reset();
      }

      static uint64_t last_debug_cycle = 0;

      if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
        last_debug_cycle = global_sim_cycle;

        // 예시
        for (std::size_t i = 0; i < g_cpu_instr_count.size(); ++i) {
          double cumulative_ipc = (global_sim_cycle > 0) ? (static_cast<double>(g_cpu_instr_count[i]) / static_cast<double>(global_sim_cycle)) : 0.0;
          fmt::print("CPU {} instructions: {} cycles: {} cumulative IPC: {:.4f}\n", i, g_cpu_instr_count[i], global_sim_cycle, cumulative_ipc);
        }

#ifdef SCENARIO_PROFILE
        uint64_t scenario_b_num_stall = warmup_scenario_b_event_count * ROUND_TRIP_PENALTY;
        uint64_t scenario_dram_total_access = 0;
        for (uint32_t i = 0; i < DRAM_CHANNELS; i++)
          scenario_dram_total_access += access_count[i];
        uint64_t scenario_b_effective_access =
            (scenario_dram_total_access >= warmup_scenario_b_event_count) ? (scenario_dram_total_access - warmup_scenario_b_event_count) : 0;
        long double throughput_effective_event =
            (scenario_dram_total_access > 0) ? (static_cast<long double>(scenario_b_effective_access) / static_cast<long double>(scenario_dram_total_access)) * 100.0L
                                          : 0.0L;
        long double effective_memop_per_cycle =
            (global_sim_cycle > 0) ? (static_cast<long double>(scenario_b_effective_access) / static_cast<long double>(global_sim_cycle)) : 0.0L;
        long double scenario_b_avg_sharer =
            (warmup_scenario_b_event_count > 0)
                ? (static_cast<long double>(warmup_scenario_b_cumulative_sharers) / static_cast<long double>(warmup_scenario_b_event_count))
                : 0.0L;
        long double scenario_d_avg_sharer =
          (warmup_scenario_d_event_count > 0)
            ? (static_cast<long double>(warmup_scenario_d_cumulative_sharers) / static_cast<long double>(warmup_scenario_d_event_count))
            : 0.0L;

        fmt::print("======================================================================\n");
        fmt::print("[SCENARIO_B_WARMUP_SUM]\n");
        fmt::print("[SCENARIO_B]global_sim_cycle={}\n", global_sim_cycle);
        fmt::print("[SCENARIO_B]scenario_dram_total_access={}\n", scenario_dram_total_access);
        fmt::print("[SCENARIO_B]warmup_scenario_b_event_count={}\n", warmup_scenario_b_event_count);
        fmt::print("[SCENARIO_B]warmup_scenario_b_cumulative_sharers={}\n", warmup_scenario_b_cumulative_sharers);
        fmt::print("[SCENARIO_B]scenario_b_avg_sharer={:.6Lf}\n", scenario_b_avg_sharer);
        fmt::print("[SCENARIO_B]throughput_effective_event={:.6Lf}\n", throughput_effective_event);
        fmt::print("[SCENARIO_B]effective_memop_per_cycle={:.6Lf}\n", effective_memop_per_cycle);
        fmt::print("[SCENARIO_B]1. Throughput={:.6Lf}\n",
               (global_sim_cycle > 0 && global_sim_cycle >= warmup_scenario_b_event_count)
                 ? (static_cast<long double>(global_sim_cycle - warmup_scenario_b_event_count) / static_cast<long double>(global_sim_cycle))*100
                 : 0.0L);
        fmt::print("[SCENARIO_B]2. #num_stall={}\n", scenario_b_num_stall);

        long double scenario_b_ccmsg = static_cast<long double>(warmup_scenario_b_event_count) * static_cast<long double>(warmup_scenario_b_cumulative_sharers);
        fmt::print("[SCENARIO_B]3. #ccmsg={:.0Lf}\n", scenario_b_ccmsg);

        fmt::print("======================================================================\n");

        fmt::print("[SCENARIO_C_WARMUP] warmup_scenario_c_event_count={}\n", warmup_scenario_c_event_count);
        fmt::print("[SCENARIO_C_WARMUP] global_sim_cycle={}\n", global_sim_cycle);
        fmt::print("[SCENARIO_C_WARMUP] scenario_dram_total_access={}\n", scenario_dram_total_access);

        fmt::print("======================================================================\n");

        fmt::print("[SCENARIO_d_WARMUP] warmup_scenario_d_event_count={}\n", warmup_scenario_d_event_count);
        fmt::print("[SCENARIO_d_WARMUP] warmup_scenario_d_cumulative_sharers={}\n", warmup_scenario_d_cumulative_sharers);
        fmt::print("[SCENARIO_d_WARMUP] scenario_d_avg_sharer={:.6Lf}\n", scenario_d_avg_sharer);
        fmt::print("[SCENARIO_d_WARMUP] global_sim_cycle={}\n", global_sim_cycle);
        fmt::print("[SCENARIO_d_WARMUP] scenario_dram_total_access={}\n", scenario_dram_total_access);

        fmt::print("======================================================================\n");


#endif

        fmt::print("\n=====[WARMUP_Total] DEBUG: CHANNEL STATUS (Instructions: {}, Global_sim_Cycle {}, Current_cycle {}) =====\n",
                   static_cast<unsigned long long>(global_num_retired), global_sim_cycle, current_cycle);

#ifdef SWITCH_MODE
        // SWITCH_MODE 통합 디렉토리 통계 출력
        double switch_miss_rate = (switch_access_count > 0) ? (100.0 * switch_miss_count / switch_access_count) : 0.0;
        double switch_occupancy_rate = (100.0 * unified_switch_table.size() / SWITCH_DIRECTORY_SIZE);

        fmt::print("SWITCH Unified Directory | Access: {} | Miss: {} | Miss Rate: {:.2f}% | Occupancy: {:.2f}% | Size: {}/{}\n", switch_access_count,
                   switch_miss_count, switch_miss_rate, switch_occupancy_rate, unified_switch_table.size(), SWITCH_DIRECTORY_SIZE);
#endif

#ifdef SWITCH_DRAMSIM_MODE
        // SWITCH_DRAMSIM_MODE 통합 디렉토리 통계 출력
        double switch_miss_rate = (switch_access_count > 0) ? (100.0 * switch_miss_count / switch_access_count) : 0.0;
        double switch_occupancy_rate = (100.0 * unified_switch_table.size() / SWITCH_DIRECTORY_SIZE);

        fmt::print("SWITCH_DRAMSIM Unified Directory | Access: {} | Miss: {} | Miss Rate: {:.2f}% | Occupancy: {:.2f}% | Size: {}/{}\n", switch_access_count,
                   switch_miss_count, switch_miss_rate, switch_occupancy_rate, unified_switch_table.size(), SWITCH_DIRECTORY_SIZE);
#endif

        for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
          uint64_t dbus_congested = channels[i].sim_stats.dbus_cycle_congested;
          uint64_t warmup_rq_rd = channels[i].sim_stats.warmup_rq_rd_count;
          uint64_t warmup_rq_wr = channels[i].sim_stats.warmup_rq_wr_count;
          uint64_t warmup_wq = channels[i].sim_stats.warmup_write_count;

          // if (i == 0) {
          // Channel 0: Local Access 출력
          // fmt::print("Channel {} | Local Access                            | Row Buffer: RQ_RD_HIT={} RQ_WR_HIT={} WQ_HIT={} | RQ_RD_MISS={} RQ_WR_MISS={}
          // WQ_MISS={} |\n", i,
          //            rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss);
          // } else {
          // Channel 1 이상: Miss Rate, Occupancy 등 기존 형식 출력
          double miss_rate = (access_count[i] > 0) ? (100.0 * miss_count[i] / access_count[i]) : 0.0;
          double occupancy_rate = (100.0 * channel_tables[i].size() / TABLE_ENTRY_COUNT);
          occupancy_vec[i] = occupancy_rate; // 메인함수 warmup 조건을 위한 벡터

          fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | WarmupReq: RQ_RD={} RQ_WR={} WQ={} | Skip Row Buff. Warmup\n", i,
                     miss_rate, occupancy_rate, warmup_rq_rd, warmup_rq_wr, warmup_wq);
          // }
        }
        fmt::print("=============================================\n");
      }
    }

    channel.check_collision();

#ifdef SWITCH_DRAMSIM_MODE
    // Finish request - DRAMSim3 mode
    if (channel.active_request != std::end(channel.bank_request) && channel.active_request->dramsim_finished) {
      if (channel.active_request->event_cycle <= current_cycle) {

        // ✅ Response 완료 출력 (전송 시점과 현재 시점 비교)
        // fmt::print("[DRAMSIM_RESPONSE] Address: {:#x} | sent_global_sim_cycle: {} | sent_current_cycle: {} | current_global_sim_cycle: {} | current_cycle: {}
        // | event_cycle: {}\n",
        //            channel.active_request->pkt->value().address,
        //            channel.active_request->pkt->value().sent_global_sim_cycle,
        //            channel.active_request->pkt->value().sent_current_cycle,
        //            global_sim_cycle,
        //            current_cycle,
        //            channel.active_request->event_cycle);

        response_type response{channel.active_request->pkt->value().address, channel.active_request->pkt->value().v_address,
                               channel.active_request->pkt->value().data, channel.active_request->pkt->value().pf_metadata,
                               channel.active_request->pkt->value().instr_depend_on_me};

        for (auto ret : channel.active_request->pkt->value().to_return)
          ret->push_back(response);

        channel.active_request->valid = false;
        channel.active_request->pkt->reset();
        channel.active_request = std::end(channel.bank_request);
        ++progress;
      }
    }
#endif
#ifndef SWITCH_DRAMSIM_MODE

    // Finish request
    if (channel.active_request != std::end(channel.bank_request) && channel.active_request->event_cycle <= current_cycle) {

      response_type response{channel.active_request->pkt->value().address, channel.active_request->pkt->value().v_address,
                             channel.active_request->pkt->value().data, channel.active_request->pkt->value().pf_metadata,
                             channel.active_request->pkt->value().instr_depend_on_me};

      for (auto ret : channel.active_request->pkt->value().to_return)
        ret->push_back(response);

      channel.active_request->valid = false;
      channel.active_request->pkt->reset();
      channel.active_request = std::end(channel.bank_request);
      ++progress;
    }
#endif

    // Check queue occupancy
    auto wq_occu = static_cast<std::size_t>(std::count_if(std::begin(channel.WQ), std::end(channel.WQ), [](const auto& x) { return x.has_value(); }));
    auto rq_occu = static_cast<std::size_t>(std::count_if(std::begin(channel.RQ), std::end(channel.RQ), [](const auto& x) { return x.has_value(); }));

    // Change modes if the queues are unbalanced
    if ((!channel.write_mode && (wq_occu >= DRAM_WRITE_HIGH_WM || (rq_occu == 0 && wq_occu > 0)))
        || (channel.write_mode && (wq_occu == 0 || (rq_occu > 0 && wq_occu < DRAM_WRITE_LOW_WM)))) {
      // Reset scheduled requests
      for (auto it = std::begin(channel.bank_request); it != std::end(channel.bank_request); ++it) {
        // Leave active request on the data bus
        if (it != channel.active_request && it->valid) {
          // Leave rows charged
          if (it->event_cycle < (current_cycle + tCAS))
            it->open_row = UINT32_MAX;

          // This bank is ready for another DRAM request
          it->valid = false;
          it->pkt->value().scheduled = false;
          it->pkt->value().event_cycle = current_cycle;
        }
      }

      // Add data bus turn-around time
      if (channel.active_request != std::end(channel.bank_request))
        channel.dbus_cycle_available = channel.active_request->event_cycle + DRAM_DBUS_TURN_AROUND_TIME; // After ongoing finish
      else
        channel.dbus_cycle_available = current_cycle + DRAM_DBUS_TURN_AROUND_TIME;

      // Invert the mode
      channel.write_mode = !channel.write_mode;
    }

    // Look for requests to put on the bus
    auto iter_next_process = std::min_element(std::begin(channel.bank_request), std::end(channel.bank_request),
                                              [](const auto& lhs, const auto& rhs) { return !rhs.valid || (lhs.valid && lhs.event_cycle < rhs.event_cycle); });

    if (iter_next_process->valid && iter_next_process->event_cycle <= current_cycle) {

      /// debug: 결론: iter_next_process event cycle 끝날떄까지 안바뀌고 계속 유지됨. 그니까 latency penalty 밑에서 줘도 됨.
      //   uint32_t channel_id = dram_get_channel(iter_next_process->pkt->value().address);
      // if (channel_id == 1) {
      //     // fmt::print("[BUS_ALLOCATION_DEBUG] Channel: {} | iter_next_process Address: {:#x} | Event_cycle: {} | active_request Address: {:#x} |
      //     Event_cycle: {} | Current_cycle: {} | Global_cycle: {}\n",
      //     //            channel_id,
      //     //            iter_next_process->pkt->value().address,
      //     //            iter_next_process->event_cycle,
      //     //            channel.active_request->pkt->value().address,
      //     //            channel.active_request->event_cycle,
      //     //            current_cycle, global_sim_cycle);

      //     fmt::print("[BUS_ALLOCATION_DEBUG] Channel: {} | iter_next_process Address: {:#x} | Event_cycle: {} |  Current_cycle: {} | Global_cycle: {}\n",
      //                channel_id,
      //                iter_next_process->pkt->value().address,
      //                iter_next_process->event_cycle,
      //                current_cycle, global_sim_cycle);

      //   }
      //// debug

      if (channel.active_request == std::end(channel.bank_request) && channel.dbus_cycle_available <= current_cycle) {
        // Bus is available
        // Put this request on the data bus
        channel.active_request = iter_next_process;
        channel.active_request->event_cycle = current_cycle + DRAM_DBUS_RETURN_TIME;

        // ✅ 원래 설정된 original_event_cycle이 0이면, 최초 할당된 값으로 저장
        if (channel.active_request->pkt->value().original_event_cycle == 0) {
          channel.active_request->pkt->value().original_event_cycle = current_cycle + DRAM_DBUS_RETURN_TIME;
        }

        uint32_t channel_id = dram_get_channel(iter_next_process->pkt->value().address);
        auto& table = channel_tables[channel_id];

#ifdef OPERATION_INTENSITY_PROFILING_MODE
        if (channel_id == 0) {
          ch0_dir_stats.msg_S_to_D++;
        }
#endif

        // Channel 1만 디버그 출력 - iter_next_process와 active_request 정보

        // ✅ 디버그 출력: 채널 조건 확인
        // fmt::print("[DEBUG_CHANNEL_CHECK] Address: {:#x} | channel_id: {} | DRAM_CHANNELS: {} | condition_met: {}\n",
        //            iter_next_process->pkt->value().address, channel_id, DRAM_CHANNELS, (channel_id < DRAM_CHANNELS));

        // if (channel_id > 0) {
        if (channel_id < DRAM_CHANNELS) {
          // fmt::print("dram_channel {}", DRAM_CHANNELS);
          uint64_t tag = iter_next_process->pkt->value().address / 64;
          uint32_t request_cpu = iter_next_process->pkt->value().cpu; // 요청한 CPU 번호 저장

          // #ifdef NOISY_WITHOUT_PENALTY
          //   // ========== [STEP 3] Process invalidation_queue every cycle ==========
          //   // [타이밍 이슈 해결] cache.cc에서 보낸 메시지는 최소 1 cycle 후에 처리
          //   // - LLC eviction과 Directory WRITE 처리가 같은 cycle에 발생할 수 있음
          //   // - Directory entry가 아직 생성되지 않은 상태에서 invalidation이 먼저 처리되는 것을 방지
          //   for (uint32_t ch = 0; ch < DRAM_CHANNELS; ++ch) {
          //     while (!invalidation_queue[ch].empty()) {
          //       EvictionMessage inv_msg = invalidation_queue[ch].front();

          //       // ⚠️ 메시지 발송 cycle보다 최소 1 cycle 이후에만 처리
          //       if (global_sim_cycle < inv_msg.request_cycle + 1000) {
          //         break; // 아직 처리할 시간이 안 됨 → queue에서 꺼내지 않고 대기
          //       }

          //       invalidation_queue[ch].pop(); // 처리 가능한 메시지만 pop

          //       uint64_t addr = inv_msg.evicted_p_address;
          //       uint64_t tag = addr / 64;
          //       uint32_t cpu_num = __builtin_ctzll(inv_msg.cpu_bitmask); // CPU mask에서 CPU 번호 추출

          //       auto& table = channel_tables[ch];
          //       auto it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) {
          //         return e.tag() == tag;
          //       });

          //       if (it != table.end()) {
          //         uint8_t old_mask = it->cpu_mask();
          //         uint8_t clear_bit = 1 << cpu_num;
          //         uint8_t new_mask = old_mask & ~clear_bit;

          //         fmt::print("[STEP3_DIRECTORY_CLEAR] Addr:{:#x} Tag:{:#x} CPU:{} Ch:{} OldMask:{:08b} NewMask:{:08b} SendCycle:{} ProcessCycle:{}\n",
          //                    addr, tag, cpu_num, ch, old_mask, new_mask, inv_msg.request_cycle, global_sim_cycle);

          //         DirectoryEntry updated_entry(it->tag(), it->state(), new_mask);
          //         updated_entry.set_access_bits(it->access_bits());
          //         *it = updated_entry;

          //         if (new_mask == 0) {
          //           table.erase(it);
          //           fmt::print("[STEP3_DIRECTORY_DELETE] Addr:{:#x} Tag:{:#x} Ch:{} SendCycle:{} ProcessCycle:{} - Entry deleted (cpu_mask == 0)\n",
          //                      addr, tag, ch, inv_msg.request_cycle, global_sim_cycle);
          //         }
          //       } else {
          //         fmt::print("[STEP3_DIRECTORY_MISS] Addr:{:#x} Tag:{:#x} CPU:{} Ch:{} SendCycle:{} ProcessCycle:{} - No directory entry found\n",
          //                    addr, tag, cpu_num, ch, inv_msg.request_cycle, global_sim_cycle);
          //       }
          //     }
          //   }
          //   // ======================================================================
          // #endif

          // ========== [REFACTORING] Entry 생성 방식 변경 ==========
          // [기존 방식 - 주석처리] Bit manipulation으로 entry 생성
          // uint32_t valid_bit = 1;
          // uint32_t redirected_bit = 0;
          // uint32_t access_bits = 0;
          // uint64_t cpu_mask = 0;
          // cpu_mask |= (1ULL << request_cpu);
          // uint64_t entry = (tag << 14) | (access_bits << 11) | (redirected_bit << 10) | (state << 9) | (valid_bit << 8) | cpu_mask;

          // [새로운 방식] DirectoryEntry 클래스 사용
          // - tag: 58bit 물리 주소 태그
          // - state: MESI_M (Modified) for WRITE/RFO, MESI_S (Shared) for LOAD
          // - cpu_mask: NUM_CPUS bit (현재 CPU 번호만 설정)
          // - valid: 생성자에서 자동으로 true 설정
          // - access_bits: 초기값 0 (LRU/access counter)
          uint64_t cpu_mask = (1ULL << request_cpu);

          // ========== [MESI Write 처리] Request Type에 따른 초기 State 설정 ==========
          // RFO 요청: Modified state (exclusive + dirty) - CPU write miss로 인한 ownership 요청
          // LOAD 요청: Shared state (clean, possibly multiple readers) - CPU read miss
          // WRITE 요청: LLC writeback이므로 directory 미사용 (아래에서 필터링됨)
          //
          // ⚠️ 주의: WRITE는 directory를 사용하지 않지만, 여기서는 일단 생성함
          // → Directory Miss 블록(line 1600+)에서 WRITE 필터링으로 실제 사용은 안 됨
          // → 최적화 가능: WRITE일 때는 생성 안 해도 되지만, 코드 단순화를 위해 유지
          access_type request_type = iter_next_process->pkt->value().type;

#ifdef MIX_TRACE_CLASSIFY_DEBUG
          if (!warmup) {
            const uint64_t req_addr = iter_next_process->pkt->value().address;
            const bool is_noncoh_n = (req_addr >= MIX_TRACE_NONCOH_ADDR_START && req_addr <= MIX_TRACE_NONCOH_ADDR_END);
            // this assumes directory is full.
            channel.active_request->event_cycle += is_noncoh_n ? MIX_TRACE_N_DRAM_PENALTY : MIX_TRACE_C_DRAM_PENALTY;
          }
#endif

// #ifdef MIX_TRACE_CLASSIFY_DEBUG
//           if (!warmup && request_cpu == 0) {
//             const uint64_t req_addr = iter_next_process->pkt->value().address;
//             const char* cn_class =
//                 (req_addr >= MIX_TRACE_NONCOH_ADDR_START && req_addr <= MIX_TRACE_NONCOH_ADDR_END) ? "N" : "C";
//             fmt::print("[MIXDBG] cyc={} cpu={} cls={} typ={} a={:#x} ch={}\n", global_sim_cycle, request_cpu, cn_class,
//                        access_type_names.at(champsim::to_underlying(request_type)), req_addr, channel_id);
//           }
// #endif

          // WRITE 요청 디버그
          // fmt::print("[MESI_WRITE_REQUEST] Tag:{:#x} CPU_mask:{:08b} ReqCPU:{} Type:WRITE\n",
          //            tag, cpu_mask, request_cpu);
          uint8_t initial_state = (request_type == access_type::RFO) ? MESI_M : MESI_S;
          DirectoryEntry class_entry(tag, initial_state, cpu_mask);

          // ========== [WARMUP BIT] Set warmup flag if in warmup phase ==========
          if (warmup) {
            class_entry.set_warmup(true);
          }
          // =====================================================================

          // 디버그: DirectoryEntry 생성 시 request type과 초기 state 출력
          // RFO → MESI_M (Modified), LOAD → MESI_S (Shared)
          // fmt::print("[DIRECTORY_ENTRY_CREATE] Type:{} State:{}({}) Tag:{:#x} CPU:{} Addr:{:#x} Cycle:{}\n",
          //            (request_type == access_type::RFO) ? "RFO" : (request_type == access_type::LOAD) ? "LOAD" : "WRITE",
          //            mesi_state_to_string(initial_state), initial_state, tag, request_cpu,
          //            iter_next_process->pkt->value().address, global_sim_cycle);
          // ===========================================================================

          // ========== [MESI State 디버그] ==========
          // Directory Miss 시 Write/RFO 요청 디버그
          // if (request_type == access_type::WRITE || request_type == access_type::RFO) {
          //   const char* type_str = (request_type == access_type::WRITE) ? "WRITE" : "RFO";
          //   fmt::print("[MESI_MISS_WRITE] Tag:{:#x} State:{}({}) CPU_mask:{:08b} ReqCPU:{} Type:{}\n",
          //              class_entry.tag(), mesi_state_to_string(class_entry.state()), class_entry.state(),
          //              class_entry.cpu_mask(), request_cpu, type_str);
          // }

          // //WRITE만 출력 (RFO 제외)
          // if (request_type == access_type::WRITE) {
          //   fmt::print("[MESI_MISS_WRITE_ONLY] Tag:{:#x} State:{}({}) CPU_mask:{:08b} ReqCPU:{}\n",
          //              class_entry.tag(), mesi_state_to_string(class_entry.state()), class_entry.state(),
          //              class_entry.cpu_mask(), request_cpu);
          // }

          // mesi debug , cpu가 2개 이상일때만.
          // if (__builtin_popcount(class_entry.cpu_mask()) >= 2) {
          //   fmt::print("[MESI] Tag:{:#x} State:{}({}) Valid:{} Access:{} CPU_mask:{:08b} ReqCPU:{}\n", class_entry.tag(),
          //              mesi_state_to_string(class_entry.state()), class_entry.state(), class_entry.valid(), class_entry.access_bits(),
          //              class_entry.cpu_mask(), request_cpu);
          // }

          // // 상태 변경 예제
          // class_entry.set_state(MESI_M);  // Shared → Modified
          // fmt::print("[MESI] Tag:{:#x} State:{}({}) Valid:{} Access:{} CPU_mask:{:08b} ReqCPU:{}\n",
          //            class_entry.tag(), mesi_state_to_string(class_entry.state()), class_entry.state(),
          //            class_entry.valid(), class_entry.access_bits(), class_entry.cpu_mask(), request_cpu);

          // class_entry.set_state(MESI_E);  // Modified → Exclusive

          //           fmt::print("[MESI] Tag:{:#x} State:{}({}) Valid:{} Access:{} CPU_mask:{:08b} ReqCPU:{}\n",
          //            class_entry.tag(), mesi_state_to_string(class_entry.state()), class_entry.state(),
          //            class_entry.valid(), class_entry.access_bits(), class_entry.cpu_mask(), request_cpu);
          // =========================================

          // [임시] 아직 table이 vector<uint64_t>이므로 기존 방식도 병행 유지
          // uint64_t entry = (tag << 14) | (0 << 11) | (0 << 10) | (MESI_S << 9) | (1 << 8) | cpu_mask;
          // ========================================================

          // ========== [REFACTORING] Directory Table 접근 방식 변경 ==========
          // [기존 방식 - 주석처리] uint64_t vector에서 bit shift로 tag 비교
          // auto& table = channel_tables[channel_id];
          // auto it = std::find_if(table.begin(), table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

          // [새로운 방식] DirectoryEntry vector에서 tag() 메서드로 비교
          auto& table = channel_tables[channel_id];

#ifdef SWITCH_CACHE_CONFIG
          DirectoryEntry switch_cached_entry;
          bool switch_cache_hit = switch_cache_lookup(channel_id, tag, switch_cached_entry);
#endif

          auto it = table.end();
#ifndef SWITCH_CACHE_CONFIG
          it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });
#else
          if (!switch_cache_hit) {
            it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });
          }
#endif
          // ==================================================================

          // fmt::print("[DIRECTORY_ACCESS] Channel: {} | Address: {:#x} | Tag: {:#x} | CPU: {} | Cycle: {} | Global Cycle: {}\n",
          //   channel_id, iter_next_process->pkt->value().address, tag, request_cpu, current_cycle, global_sim_cycle);

          access_count[channel_id]++; // ✅ 해당 채널의 요청 수 증가

#ifdef SDM

          // Read 일떄만 penalty 부여
          //  if (access_type_names.at(champsim::to_underlying(iter_next_process->pkt->value().type)) == "LOAD") {
          //  uint64_t old_event_cycle = iter_next_process->event_cycle;  // 기존 event_cycle 저장
          iter_next_process->event_cycle += ROUND_TRIP_PENALTY;

          // 디버깅 출력
          // fmt::print("[DEBUG] SDM Mode - READ Request\n");
          // fmt::print("[DEBUG] CPU: {} | Address: {:#x} | Old event_cycle: {} | New event_cycle: {} | Cycle: {}\n",
          //            iter_next_process->pkt->value().cpu,  // CPU ID
          //            iter_next_process->pkt->value().address,  // 물리 주소 (PA)
          //            old_event_cycle,  // 기존 event_cycle 값
          //            iter_next_process->event_cycle,  // 갱신된 event_cycle 값
          //            current_cycle);  // 현재 사이클 값
// }
#endif

#ifdef SWITCH_MODE
          // 통합 디렉토리 테이블 접근 로직
          auto& switch_table = unified_switch_table; // 통합 테이블 사용
          auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

          switch_access_count++; // 통합 테이블 접근 수 증가

          // Directory Hit
          if (switch_it != switch_table.end()) {
            // 기존 entry에서 access_bit 추출
            uint64_t old_entry = *switch_it;
            uint64_t access_bits = (old_entry >> 11) & 0x7; // 3비트 추출
            access_bits = std::min(access_bits + 1, 7UL);   // 최대 7까지만

            // tag/state/valid/cpu_mask 그대로 유지하고 access_bits만 업데이트
            uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11); // access_bits update
            new_entry |= cpu_mask;                                                    // cpu_mask 업데이트

            // LRU 업데이트
            switch_table.erase(switch_it);
            switch_table.push_back(new_entry);

            // fmt::print("[SWITCH_HIT] Unified Table Hit | Tag: {:#x} | Access_bits: {} | Size: {}/{}\n",
            //            tag, access_bits, switch_table.size(), SWITCH_DIRECTORY_SIZE);
          } else {
            // Directory Miss 발생
            switch_miss_count++; // 통합 테이블 Miss Count 증가

            // 통합 디렉토리가 가득 찬 경우 LRU eviction
            if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
              // LRU victim 찾기 (valid한 entry 중 가장 앞에 있는 것)
              auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                return ((e >> 8) & 0x1); // valid_bit == 1
              });

              if (victim_it != switch_table.end()) {
                uint64_t evicted_entry = *victim_it;
                uint64_t evicted_tag = evicted_entry >> 14;

                // 즉시 제거 (SWITCH 모드에서는 간단하게)
                switch_table.erase(victim_it);

                // Switch mode penalty 적용 (전역 테이블 miss penalty)
                iter_next_process->event_cycle += SWITCH_MODE_ROUND_TRIP_PENALTY;

                // fmt::print("[SWITCH_EVICT] Evicted Tag: {:#x} | New Tag: {:#x} | Size: {}/{}\n",
                //            evicted_tag, tag, switch_table.size(), SWITCH_DIRECTORY_SIZE);
              }
            }

            // 새로운 entry 추가
            uint64_t new_entry = entry & ~(0x7ULL << 11); // access_bits 영역 초기화
            new_entry |= (1ULL << 11);                    // access_bits = 001
            switch_table.push_back(new_entry);

            // fmt::print("[SWITCH_MISS] Unified Table Miss | Tag: {:#x} | Size: {}/{}\n",
            //            tag, switch_table.size(), SWITCH_DIRECTORY_SIZE);
          }

          // SWITCH_MODE 전용 디버그 출력
          static uint64_t last_debug_cycle_switch = 0;
          if (global_sim_cycle >= last_debug_cycle_switch + DEBUG_PRINT_INTERVAL) {
            last_debug_cycle_switch = global_sim_cycle;

            for (std::size_t i = 0; i < g_cpu_instr_count.size(); ++i) {
              double cumulative_ipc = (global_sim_cycle > 0) ? (static_cast<double>(g_cpu_instr_count[i]) / static_cast<double>(global_sim_cycle)) : 0.0;
              fmt::print("CPU {} instructions: {} cycles: {} cumulative IPC: {:.4f}\n", i, g_cpu_instr_count[i], global_sim_cycle, cumulative_ipc);
            }

            fmt::print("\n===== [SWITCH_MODE] DEBUG: UNIFIED DIRECTORY STATUS (Instructions: {}, Global_sim_Cycle {}, Current_cycle {}) =====\n",
                       static_cast<unsigned long long>(global_num_retired), global_sim_cycle, current_cycle);

            double switch_miss_rate = (switch_access_count > 0) ? (100.0 * switch_miss_count / switch_access_count) : 0.0;
            double switch_occupancy_rate = (100.0 * unified_switch_table.size() / SWITCH_DIRECTORY_SIZE);

            fmt::print("SWITCH Unified Directory | Access: {} | Miss: {} | Miss Rate: {:.2f}% | Occupancy: {:.2f}% | Size: {}/{}\n", switch_access_count,
                       switch_miss_count, switch_miss_rate, switch_occupancy_rate, unified_switch_table.size(), SWITCH_DIRECTORY_SIZE);

            // 채널별 Row Buffer 통계도 출력
            for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
              uint64_t rq_rd_hit = channels[i].sim_stats.RQ_RD_ROW_BUFFER_HIT;
              uint64_t rq_wr_hit = channels[i].sim_stats.RQ_WR_ROW_BUFFER_HIT;
              uint64_t wq_hit = channels[i].sim_stats.WQ_ROW_BUFFER_HIT;
              uint64_t rq_rd_miss = channels[i].sim_stats.RQ_RD_ROW_BUFFER_MISS;
              uint64_t rq_wr_miss = channels[i].sim_stats.RQ_WR_ROW_BUFFER_MISS;
              uint64_t wq_miss = channels[i].sim_stats.WQ_ROW_BUFFER_MISS;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
              uint64_t rq_full = channels[i].sim_stats.RQ_FULL;
#endif

              fmt::print("Channel {} | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{}\n", i, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss,
                         rq_wr_miss, wq_miss);
            }
            fmt::print("=============================================\n");
          }
#endif

#ifdef SWITCH_DRAMSIM_MODE
          // 통합 디렉토리 테이블 접근 로직 (DRAMSim3 통합)
          auto& switch_table = unified_switch_table; // 통합 테이블 사용
          auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

          switch_access_count++; // 통합 테이블 접근 수 증가

          // Directory Hit
          if (switch_it != switch_table.end()) {
            // 기존 entry에서 access_bit 추출
            uint64_t old_entry = *switch_it;
            uint64_t access_bits = (old_entry >> 11) & 0x7; // 3비트 추출
            access_bits = std::min(access_bits + 1, 7UL);   // 최대 7까지만

            // tag/state/valid/cpu_mask 그대로 유지하고 access_bits만 업데이트
            uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11); // access_bits update
            new_entry |= cpu_mask;                                                    // cpu_mask 업데이트

            // LRU 업데이트
            switch_table.erase(switch_it);
            switch_table.push_back(new_entry);

            // ✅ Directory Hit일 때는 DRAMSim3 불필요하므로 즉시 완료 처리
            iter_next_process->dramsim_finished = true;

            // fmt::print("[SWITCH_DRAMSIM_HIT] Unified Table Hit | Tag: {:#x} | Access_bits: {} | Size: {}/{}\n",
            //  tag, access_bits, switch_table.size(), SWITCH_DIRECTORY_SIZE);
          } else {
            // Directory Miss 발생
            switch_miss_count++; // 통합 테이블 Miss Count 증가

            // ✅ Directory Miss 발생 - DRAMSim3 요청
            // fmt::print("[DRAMSIM_MISS] Address: {:#x} | sent_global_sim_cycle: {} | sent_current_cycle: {}\n",
            //  iter_next_process->pkt->value().address, global_sim_cycle, current_cycle);

            // ✅ Directory Miss 발생 - DRAMSim3 대기 상태로 설정

            if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {

              // for fast simulation  (valor) dramsim 안타고 그냥 하드코딩모드. 헷갈리지 않기. 평소엔 주석처리

              // // ✅ 기본 latency + 용량 penalty 적용
              // iter_next_process->event_cycle += 324 + 340 + switch_capacity_penalty; // write dramsim latency + read latency + capacity penalty
              // iter_next_process->dramsim_finished = true;

              //

              // static uint64_t switch_dramsim_debug_counter = 0; // ✅ 추가된 카운터 변수
              // switch_dramsim_debug_counter++;
              // fmt::print("[switch_dramsim_full_counter] {}\n", switch_dramsim_debug_counter);

              // ✅ DRAM_CAPACITY_MISS_MISSRATE 기반 정확한 penalty 적용 (100번 중 32번 보장)
              static uint64_t penalty_counter = 0;
              penalty_counter++;

              uint64_t cycle_in_100 = penalty_counter % 100; // 0~99 범위
              bool apply_penalty = false;

              // 32% miss rate → 100번 중 32번 penalty 적용

              // fmt::print("  [PENALTY_APPLIED] Counter: {} | Cycle in 100: {} | Applied: {}/{}\n",
              //                penalty_counter, cycle_in_100, DRAM_CAPACITY_MISS_MISSRATE, 100);
              if (cycle_in_100 < DRAM_CAPACITY_MISS_MISSRATE) {
                apply_penalty = true;
                iter_next_process->event_cycle += SWITCH_ROUND_TRIP_PENALTY;
                // fmt::print("  [PENALTY_APPLIED] Counter: {} | Cycle in 100: {} | Applied: {}/{}\n",
                //  penalty_counter, cycle_in_100, DRAM_CAPACITY_MISS_MISSRATE, 100);
                // fmt::print("[PENALTY_APPLIED] address: {:#x} | before cycle {} | after cycle {} \n",
                // iter_next_process->pkt->value().address, iter_next_process->event_cycle - SWITCH_ROUND_TRIP_PENALTY, iter_next_process->event_cycle);
              }

              if (dramsim3_instance != nullptr) {
                iter_next_process->pkt->value().sent_global_sim_cycle = global_sim_cycle;
                iter_next_process->pkt->value().sent_current_cycle = current_cycle;
                uint64_t addr = iter_next_process->pkt->value().address;
                if (addr == 0) {
                } else {
                  try {

                    // true 면 write false 면 read
                    bool success_write_through_and_read_fill_sram = dramsim3_instance->add_request(addr, true);
                    // fmt::print("[DRAMSIM3_WRITEThrough] Address: {:#x} | sent_global_sim_cycle: {} | sent_current_cycle: {}\n", addr, global_sim_cycle,
                    //            current_cycle);

                    // 둘 다 같이 보내면 에러나니까 write에다가 static하게 더하자.
                    // bool success_read_and_fill = dramsim3_instance->add_request(addr, false);
                    // fmt::print("[DRAMSIM3_READ_AND_FILL_SRAM] Address: {:#x} | sent_global_sim_cycle: {} | sent_current_cycle: {}\n", addr, global_sim_cycle,
                    //            current_cycle);

                    // if (!success_write_through) {
                    //   fmt::print("[DEBUG] DRAMSim3 queue full, write_through will retry later\n");
                    // }

                    // if (!success_read_and_fill) {
                    //   fmt::print("[DEBUG] DRAMSim3 queue full, write_through will retry later\n");
                    // }

                  } catch (const std::exception& e) {
                    fmt::print("[ERROR] DRAMSim3 exception: {}\n", e.what());
                  } catch (...) {
                    fmt::print("[ERROR] Unknown DRAMSim3 exception occurred\n");
                  }
                }
              }

              // LRU victim 찾기 (valid한 entry 중 가장 앞에 있는 것)
              auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                return ((e >> 8) & 0x1); // valid_bit == 1
              });

              if (victim_it != switch_table.end()) {
                uint64_t evicted_entry = *victim_it;
                uint64_t evicted_tag = evicted_entry >> 14;

                // 즉시 제거 (SWITCH 모드에서는 간단하게)
                switch_table.erase(victim_it);

                // Switch mode penalty 적용 (전역 테이블 miss penalty)
                // iter_next_process->event_cycle += SWITCH_MODE_ROUND_TRIP_PENALTY;

                // fmt::print("[SWITCH_DRAMSIM_EVICT] Evicted Tag: {:#x} | New Tag: {:#x} | Size: {}/{}\n",
                //            evicted_tag, tag, switch_table.size(), SWITCH_DIRECTORY_SIZE);
              }
            } else {
              // 꽉 찬게 아니라면 sram에 caching 해놓고 리퀘스트 진행.
              iter_next_process->dramsim_finished = true;
            }

            //         // DRAMSim3로 Directory Miss 처리
            // if (dramsim3_instance != nullptr) {
            //   // ✅ 전송 시점의 cycle 정보 저장
            //   iter_next_process->pkt->value().sent_global_sim_cycle = global_sim_cycle;
            //   iter_next_process->pkt->value().sent_current_cycle = current_cycle;

            //   // 안전성 검사: 주소가 유효한지 확인
            //   uint64_t addr = iter_next_process->pkt->value().address;
            //   if (addr == 0) {
            //     fmt::print("[WARNING] Invalid address (0x0) for DRAMSim3, skipping\n");
            //   } else {
            //     try {
            //       //false면 read, true면 write
            //       bool success = dramsim3_instance->add_request(addr, false);
            //       // bool success = dramsim3_instance->add_request(addr, true);
            //       if (!success) {
            //         fmt::print("[DEBUG] DRAMSim3 queue full, will retry later\n");
            //       }
            //     } catch (const std::exception& e) {
            //       fmt::print("[ERROR] DRAMSim3 exception: {}\n", e.what());
            //     } catch (...) {
            //       fmt::print("[ERROR] Unknown DRAMSim3 exception occurred\n");
            //     }
            //   }
            // } else {
            //   fmt::print("[ERROR] DRAMSim3 instance is null!\n");
            // }

            // 새로운 entry 추가
            uint64_t new_entry = entry & ~(0x7ULL << 11); // access_bits 영역 초기화
            new_entry |= (1ULL << 11);                    // access_bits = 001
            switch_table.push_back(new_entry);

            // fmt::print("[SWITCH_DRAMSIM_MISS] Unified Table Miss | Tag: {:#x} | Size: {}/{}\n",
            //            tag, switch_table.size(), SWITCH_DIRECTORY_SIZE);
          }

          // SWITCH_DRAMSIM_MODE 전용 디버그 출력
          static uint64_t last_debug_cycle_switch_dramsim = 0;
          if (global_sim_cycle >= last_debug_cycle_switch_dramsim + DEBUG_PRINT_INTERVAL) {
            last_debug_cycle_switch_dramsim = global_sim_cycle;

            for (std::size_t i = 0; i < g_cpu_instr_count.size(); ++i) {
              double cumulative_ipc = (global_sim_cycle > 0) ? (static_cast<double>(g_cpu_instr_count[i]) / static_cast<double>(global_sim_cycle)) : 0.0;
              fmt::print("CPU {} instructions: {} cycles: {} cumulative IPC: {:.4f}\n", i, g_cpu_instr_count[i], global_sim_cycle, cumulative_ipc);
            }

            fmt::print("\n===== [SWITCH_DRAMSIM_MODE] DEBUG: UNIFIED DIRECTORY STATUS (Instructions: {}, Global_sim_Cycle {}, Current_cycle {}) =====\n",
                       static_cast<unsigned long long>(global_num_retired), global_sim_cycle, current_cycle);

            double switch_miss_rate = (switch_access_count > 0) ? (100.0 * switch_miss_count / switch_access_count) : 0.0;
            double switch_occupancy_rate = (100.0 * unified_switch_table.size() / SWITCH_DIRECTORY_SIZE);

            fmt::print("SWITCH_DRAMSIM Unified Directory | Access: {} | Miss: {} | Miss Rate: {:.2f}% | Occupancy: {:.2f}% | Size: {}/{}\n",
                       switch_access_count, switch_miss_count, switch_miss_rate, switch_occupancy_rate, unified_switch_table.size(), SWITCH_DIRECTORY_SIZE);

            // 채널별 Row Buffer 통계도 출력
            for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
              uint64_t rq_rd_hit = channels[i].sim_stats.RQ_RD_ROW_BUFFER_HIT;
              uint64_t rq_wr_hit = channels[i].sim_stats.RQ_WR_ROW_BUFFER_HIT;
              uint64_t wq_hit = channels[i].sim_stats.WQ_ROW_BUFFER_HIT;
              uint64_t rq_rd_miss = channels[i].sim_stats.RQ_RD_ROW_BUFFER_MISS;
              uint64_t rq_wr_miss = channels[i].sim_stats.RQ_WR_ROW_BUFFER_MISS;
              uint64_t wq_miss = channels[i].sim_stats.WQ_ROW_BUFFER_MISS;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
              uint64_t rq_full = channels[i].sim_stats.RQ_FULL;
#endif

              fmt::print("Channel {} | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{}\n", i, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss,
                         rq_wr_miss, wq_miss);
            }
            fmt::print("=============================================\n");
          }
#endif

          // ========== [WRITE Filtering] WRITE(writeback)는 directory 업데이트 없음 ==========
          // WRITE: LLC에서 DRAM으로의 writeback → directory 업데이트 불필요
          // RFO/LOAD: Demand request → directory 업데이트 필요
          if (request_type == access_type::WRITE) {
            // WRITE는 DRAM에만 write하고 directory는 건드리지 않음
            // (이미 LLC에서 evict된 상태이므로 coherence 정보 불필요)

#ifdef SWITCH_CACHE_CONFIG
            if (switch_cache_hit) {
              // Writeback on cached Modified line: transition to Shared and keep entry.
              if (switch_cached_entry.state() == MESI_M) {
                switch_cached_entry.set_state(MESI_S);
                switch_cache_upsert(channel_id, switch_cached_entry);
              }
            }
            else
#endif

            // ========== [MESI Writeback State Update] LLC Writeback 시 M→S 전환 ==========
            // LLC에서 dirty line을 writeback할 때:
            // - Directory에 해당 tag가 존재하고 state가 Modified(M)이면 Shared(S)로 전환
            // - 이유: LLC에서 evict되어 DRAM으로 write되었으므로,
            //         더 이상 Modified 상태가 아님 (데이터가 메모리와 동기화됨)
            if (it != table.end() && it->state() == MESI_M) {
              it->set_state(MESI_S);
#ifdef SWITCH_CACHE_CONFIG
              switch_cache_upsert(channel_id, *it);
#endif
              // fmt::print("[WRITE_M_TO_S] Tag:{:#x} State:Modified→Shared CPU_mask:{:08b} (LLC writeback)\n",
              //            it->tag(), it->cpu_mask());
            }
            // =============================================================================

            // 디버그: WRITE 요청이 directory를 스킵하는 것 확인
            // fmt::print("[WRITE_SKIP_DIRECTORY] Channel:{} Tag:{:#x} CPU:{} Cycle:{} - Directory update skipped\n",
            //  channel_id, tag, request_cpu, global_sim_cycle);
          } else {

            // RFO 또는 LOAD일 때만 directory Hit/Miss 처리
            // ========== [REFACTORING] Directory Hit 처리 ==========
            // Directory Hit
#ifdef SWITCH_CACHE_CONFIG
            if (switch_cache_hit) {
              uint64_t old_cpu_mask = switch_cached_entry.cpu_mask();
              uint8_t old_state = switch_cached_entry.state();

              // Defaults: keep current metadata unless state rules below override.
              uint8_t new_state = old_state;
              uint64_t new_cpu_mask = old_cpu_mask | cpu_mask;

              if (request_type == access_type::LOAD) {
                if (old_state == MESI_S) {
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // R_hit_S(a): Mpriority mode keeps no extra penalty on switch hit.
#else
                    // R_hit_S(a): apply half penalty on switch cache hit.
#endif
                  baseline_8case_stats[channel_id].read_hit_s++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved):
                  // iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
                    // iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    // switch_case_a_half_penalty_count++;
#else
                    iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_a_half_penalty_count++;
#endif
                } else if (old_state == MESI_M) {
                  // R_hit_M(c): apply half penalty on switch cache hit.
                  baseline_8case_stats[channel_id].read_hit_m++;
                  iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_c_half_penalty_count++;
#ifdef SCENARIO_PROFILE
                  main_m_state_access_count++;
#endif
                  // c: modified read-hit transitions to Shared and keeps entry.
                  new_state = MESI_S;
                  new_cpu_mask = old_cpu_mask | cpu_mask;
                }
              } else if (request_type == access_type::RFO) {
                if (old_state == MESI_S) {
                  // W_hit_S(b): apply half penalty and transition to Modified.
                  baseline_8case_stats[channel_id].write_hit_s++;
                  baseline_8case_stats[channel_id].write_hit_s_ccmsg += static_cast<uint64_t>(__builtin_popcountll(old_cpu_mask));
                  iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_b_half_penalty_count++;
                  new_state = MESI_M;
                  new_cpu_mask = cpu_mask;
                } else if (old_state == MESI_M) {
                  // W_hit_M(c*): apply half penalty, keep entry in Modified.
                  baseline_8case_stats[channel_id].write_hit_m++;
                  iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_cstar_half_penalty_count++;
                  new_state = MESI_M;
                  new_cpu_mask = cpu_mask;
                }
              }

              DirectoryEntry updated_cache_entry(tag, new_state, new_cpu_mask);
              updated_cache_entry.set_access_bits(1);
              switch_cache_upsert(channel_id, updated_cache_entry);

#ifdef OPERATION_INTENSITY_PROFILING_MODE
              if (channel_id == 0) {
                ch0_dir_stats.lookup_count++;
                ch0_dir_stats.hit_count++;
              }
#endif
            } else if (it != table.end()) {
#else
            if (it != table.end()) {
#endif
              // [기존 방식 - 주석처리] Bit manipulation으로 access_bits 업데이트
              // uint64_t old_entry = *it;
              // uint64_t access_bits = (old_entry >> 11) & 0x7;        // 3비트 추출
              // access_bits = std::min(access_bits + 1, 7UL);          // 최대 7까지만
              // uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);  // access_bits update
              // new_entry |= cpu_mask;                                 // cpu_mask 업데이트
              // table.erase(it);
              // table.push_back(new_entry);

              // [새로운 방식] DirectoryEntry 클래스 메서드 사용
              // - increment_access(): access_bits를 1 증가 (최대 7)
              // - add_cpu_mask(): cpu_mask OR 연산으로 업데이트
              // - LRU 업데이트: erase 후 push_back (MRU position으로 이동)

              // ========== [DEBUG] Directory Hit - CPU mask tracking ==========
              uint64_t old_cpu_mask = it->cpu_mask();
              uint8_t old_state = it->state();
              // ================================================================

              // 8-case hit classification per channel: read/write x S/M hit.
              if (request_type == access_type::LOAD) {
                if (old_state == MESI_S) {
                  baseline_8case_stats[channel_id].read_hit_s++;
                } else if (old_state == MESI_M) {
                  // R_hit_M(c): read hit on Modified line
                  baseline_8case_stats[channel_id].read_hit_m++;
                  // 요청하신 케이스이므로 round-trip penalty 부여
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                }
              } else if (request_type == access_type::RFO) {
                if (old_state == MESI_S) {
                  // W_hit_S(b): write hit on Shared line
                  baseline_8case_stats[channel_id].write_hit_s++;
                  baseline_8case_stats[channel_id].write_hit_s_ccmsg += static_cast<uint64_t>(__builtin_popcountll(old_cpu_mask));
                  // 요청하신 케이스이므로 round-trip penalty 부여
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                } else if (old_state == MESI_M) {
                  // W_hit_M(c*): write hit on Modified line
                  baseline_8case_stats[channel_id].write_hit_m++;
                  // 요청하신 케이스이므로 round-trip penalty 부여
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                }
              }

              it->increment_access();
              bool m_access_downgraded = false;
              if (old_state == MESI_M) {
#ifdef SCENARIO_PROFILE
                main_m_state_access_count++;
#endif
                // On access to a Modified line, clear previous M-owner sharer bits,
                // keep requester as sharer, and downgrade state to Shared.
                it->clear_cpu_bit(old_cpu_mask);
                it->add_cpu_mask(cpu_mask);
                it->set_state(MESI_S);
                m_access_downgraded = true;
              } else {
                it->add_cpu_mask(cpu_mask);
              }

              // ========== [DEBUG] Check if new CPU access detected ==========
              if (old_cpu_mask != it->cpu_mask()) {
                // fmt::print("[DIR_HIT_NEW_CPU] Tag:{:#x} OldCPU:{:08b} NewCPU:{:08b} ReqCPU:{} State:{} Cycle:{}\n",
                //            it->tag(), old_cpu_mask, it->cpu_mask(), request_cpu,
                //            mesi_state_to_string(it->state()), global_sim_cycle);
              }
              // ================================================================

              // ========== [MESI Multi-CPU Sharing] Directory Hit에서 M→S 전환 ==========
              // CPU mask 업데이트 후, 2개 이상의 CPU가 접근하는 경우:
              // - Modified(M) 상태이면 Shared(S)로 전환
              // - 이유: 여러 CPU가 접근 → 독점 소유권 해제 → 공유 상태로 전환
              //

              // ⚠️ 주의: 실제로는 M 상태에서 directory hit이 발생하면  // 이거는 원래 round trip 있어야함.
              //          inter-chip round trip overhead를 부여해야 하지만,
              //          편의상 현재 구현에서는 생략함 (latency penalty 미적용)
              if (__builtin_popcountll(it->cpu_mask()) >= 2) {
                if (it->state() == MESI_M) {
                  it->set_state(MESI_S);
                  // fmt::print("[MESI_M_TO_S] Tag:{:#x} State:Modified→Shared CPU_mask:{:08b} (Multi-CPU access detected)\n",
                  //            it->tag(), it->cpu_mask()); //출력 꽤 되네
                }
              }
              // =====================================================================

              // ========== [MESI Write 처리] Directory Hit 시 State Transition ==========
              // RFO 요청: S/E → M (Modified) 상태로 전환 (write ownership 획득)
              // LOAD 요청: 현재 상태 유지
              if (request_type == access_type::RFO && !m_access_downgraded) {
                uint8_t old_state = it->state();
                it->set_state(MESI_M);

                // fmt::print("[MESI_HIT_RFO] Tag:{:#x} State:{}→{} CPU_mask:{:08b} ReqCPU:{}\n",
                //            it->tag(), mesi_state_to_string(old_state), mesi_state_to_string(it->state()),
                //            it->cpu_mask(), request_cpu);
              }
              // ==========================================================================

              // ========== [MESI State 디버그 - Directory Hit] ==========
              // CPU mask에 2개 이상의 비트가 설정된 경우에만 출력 (멀티플 CPU 공유 상태)
              // if (__builtin_popcount(it->cpu_mask()) >= 3) {
              //   fmt::print("[MESI_HIT] Tag:{:#x} State:{}({}) Valid:{} Access:{} CPU_mask:{:08b} ReqCPU:{}\n",
              //              it->tag(), mesi_state_to_string(it->state()), it->state(),
              //              it->valid(), it->access_bits(), it->cpu_mask(), request_cpu);
              // }
              // =========================================================

              // LRU 업데이트: MRU position으로 이동
              DirectoryEntry updated_entry = *it;
              table.erase(it);
              table.push_back(updated_entry);
#ifdef SWITCH_CACHE_CONFIG
              switch_cache_upsert(channel_id, updated_entry);
#endif

// ========== [OPERATION_INTENSITY_PROFILING] STEP 2: Hit-case lookup ==========
#ifdef OPERATION_INTENSITY_PROFILING_MODE
              if (channel_id == 0) {
                ch0_dir_stats.lookup_count++;
                ch0_dir_stats.hit_count++;
                // STEP 3: Cycle costs - Hit: lookup(5) + update(2) = 7
                ch0_dir_stats.cumulative_lookup_cycles += 5;
                ch0_dir_stats.cumulative_hit_cycles += 2;
                ch0_dir_stats.cumulative_total_cycles += 7;
              }
#endif
              // ===========================================================================
              // ======================================================
              // fmt::print("[TABLE_HIT] Channel: {} | Tag: {:#x} | Request CPU: {} | Updated CPU Mask: {:08b} | Capacity: {}/{}\n",
              //            channel_id, tag, request_cpu, accessed_entry & 0xFF, table.size(), TABLE_ENTRY_COUNT);
              // if (std::bitset<8>(accessed_entry & 0xFF).count() >= 2) {
              //   fmt::print("[TABLE_HIT] Channel: {} | Tag: {:#x} | Request CPU: {} | Updated CPU Mask: {:08b} | Capacity: {}/{}\n",
              //              channel_id, tag, request_cpu, accessed_entry & 0xFF, table.size(), TABLE_ENTRY_COUNT);}
            } else {
              // ✅ Directory Miss 발생 → Miss Count 증가
              miss_count[channel_id]++;

#ifdef SWITCH_CACHE_CONFIG
              // Miss path: allocate/update switch cache entry immediately.
              switch_cache_upsert(channel_id, class_entry);
#endif

// ========== [OPERATION_INTENSITY_PROFILING] STEP 2: Miss-case lookup ==========
#ifdef OPERATION_INTENSITY_PROFILING_MODE
              if (channel_id == 0) {
                ch0_dir_stats.lookup_count++;
                ch0_dir_stats.miss_count++;
              }
#endif
              // ===========================================================================

#ifdef BASELINE_INVALIDATION_MODE

#if defined(FSCALE_DIRECTORY_EVALUATION)
#if defined(SWITCH_MULTI_TENANT_PROFILE)
        const bool skip_dir_insert_non_coherent_addr =
          (iter_next_process->pkt->value().address >= MIX_TRACE_NONCOH_ADDR_START
           && iter_next_process->pkt->value().address <= MIX_TRACE_NONCOH_ADDR_END);
#else
        const bool skip_dir_insert_non_coherent_addr = false;
#endif
#else
        const bool skip_dir_insert_non_coherent_addr = false;
#endif

        if (!skip_dir_insert_non_coherent_addr && directory_logically_full(channel_id)) {

                bool redirection_handled = false;

#if defined(REDIRECTION_WITH_BASELINE)
                uint64_t addr = iter_next_process->pkt->value().address;
                uint64_t segment_id_tag = addr / SEGMENT_SIZE;
                auto& this_record_table = record_table[channel_id];
                auto record_it = this_record_table.find(segment_id_tag);

                auto make_redirected_entry = [&]() {
                  DirectoryEntry redirected_entry = class_entry;
                  redirected_entry.set_redirected(true);
                  redirected_entry.set_access_bits(1);
                  return redirected_entry;
                };

                if (record_it != this_record_table.end()) {
                  redir_base_stats.record_hits++;
                  record_it->second.access_count++;

                  uint32_t redirected_gfd = record_it->second.target_gfd;
                  auto& redirected_table = channel_tables[redirected_gfd];

                  auto redirected_hit = std::find_if(redirected_table.begin(), redirected_table.end(), [&](const DirectoryEntry& e) {
                    return e.tag() == tag;
                  });

                  if (redirected_hit != redirected_table.end()) {
                    redirected_hit->set_access_bits(std::min<uint8_t>(static_cast<uint8_t>(redirected_hit->access_bits() + 1), 7));
                    redirected_hit->add_cpu_mask(cpu_mask);
                    tracking_table[redirected_gfd].access_count++;
                    iter_next_process->event_cycle += REDIRECTION_LATENCY;
                    redirection_handled = true;
                    redir_base_stats.redirect_hits++;
                  } else {
                    bool target_available = record_it->second.target_gfd_valid && tracking_table[redirected_gfd].target_gfd_valid
                                            && directory_logical_size(redirected_gfd) < TABLE_ENTRY_COUNT;

                    if (target_available) {
                      redirected_table.push_back(make_redirected_entry());
                      tracking_table[redirected_gfd].access_count++;
                      iter_next_process->event_cycle += REDIRECTION_LATENCY;
                      redirection_handled = true;
                      redir_base_stats.redirect_inserts++;
                    } else {
                      if (directory_logically_full(redirected_gfd)) {
                        tracking_table[redirected_gfd].target_gfd_valid = false;
                        record_it->second.target_gfd_valid = false;
                        redir_base_stats.target_full_events++;
                      }

                      iter_next_process->event_cycle += REDIRECTION_LATENCY;
#ifndef REDIRECTION_IDEAL_MODE
                      iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                      global_remote_penalty_count += 1;
                      record_it->second.segment_remote_penalty_count++;
                      redir_base_stats.remote_penalties++;

                      uint32_t failed_gfd = redirected_gfd;
                      if (!flush_done[failed_gfd]) {
                        auto& failed_table = channel_tables[failed_gfd];
                        std::vector<std::pair<uint64_t, uint64_t>> penalty_list;

                        for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
                          for (const auto& kv : record_table[ch]) {
                            if (kv.second.target_gfd == failed_gfd) {
                              penalty_list.emplace_back(kv.first, kv.second.segment_remote_penalty_count);
                            }
                          }
                        }

                        std::sort(penalty_list.begin(), penalty_list.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

                        size_t total = penalty_list.size();
                        size_t num_to_evict = std::ceil((EVICTION_PERCENT / 100.0) * total);
                        uint64_t flushed_entries = 0;

                        for (size_t i = 0; i < num_to_evict; ++i) {
                          uint64_t evict_segment_id_tag = penalty_list[i].first;

                          for (auto t_it = failed_table.begin(); t_it != failed_table.end();) {
                            uint64_t evicted_tag = t_it->tag();
                            uint64_t entry_segment_tag = evicted_tag * 64 / SEGMENT_SIZE;
                            if (t_it->valid() && t_it->redirected() && entry_segment_tag == evict_segment_id_tag) {
                              eviction_queue[failed_gfd].push(EvictionMessage(evicted_tag, 0, cpu_mask, global_sim_cycle));
                              t_it = failed_table.erase(t_it);
                              flushed_entries++;
                            } else {
                              ++t_it;
                            }
                          }

                          for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
                            auto& rt = record_table[ch];
                            auto rt_it = rt.find(evict_segment_id_tag);
                            if (rt_it != rt.end() && rt_it->second.target_gfd == failed_gfd)
                              rt.erase(rt_it);
                          }
                        }

                        flush_done[failed_gfd] = true;
                        redir_base_stats.flush_events++;
                        redir_base_stats.flush_evictions += flushed_entries;
                      }

                      tracking_table[failed_gfd].target_gfd_valid = false;
                      record_it->second.target_gfd_valid = false;
#endif

                      if (directory_logically_full(redirected_gfd)) {
                        if (!directory_replace_dummy(redirected_gfd)) {
                          auto victim_it = std::find_if(redirected_table.begin(), redirected_table.end(), [](const DirectoryEntry& e) { return e.valid(); });
                          if (victim_it != redirected_table.end()) {
                            redirected_table.erase(victim_it);
                          }
                        }
                      }

                      if (directory_logical_size(redirected_gfd) < TABLE_ENTRY_COUNT) {
                        redirected_table.push_back(make_redirected_entry());
                        tracking_table[redirected_gfd].access_count++;
                        redirection_handled = true;
                        redir_base_stats.redirect_recoveries++;
                      }
                    }
                  }
                } else {
                  redir_base_stats.record_misses++;
                  if (global_valid == 1 && new_record_global_valid == 1) {
                    double min_occupancy_rate = 101.0;
                    int min_access_gfd = -1;

                    for (int i = 0; i < DRAM_CHANNELS; ++i) {
                      if (tracking_table[i].target_gfd_valid) {
                        double occupancy_rate = 100.0 * directory_logical_size(i) / static_cast<double>(TABLE_ENTRY_COUNT);
                        if (occupancy_rate < min_occupancy_rate) {
                          min_occupancy_rate = occupancy_rate;
                          min_access_gfd = i;
                        }
                      }
                    }

                    if (min_access_gfd == -1) {
                      global_valid = false;
                      new_record_global_valid = false;
                      redir_base_stats.global_invalid_skips++;
                    } else {
                      auto& redirected_table = channel_tables[min_access_gfd];
                      if (directory_logically_full(static_cast<uint32_t>(min_access_gfd))) {
                        tracking_table[min_access_gfd].target_gfd_valid = false;
                        redir_base_stats.target_full_events++;
                      } else {
                        redirected_table.push_back(make_redirected_entry());
                        tracking_table[min_access_gfd].access_count++;
                        this_record_table[segment_id_tag] = RedirectRecord{.segment_id_tag = segment_id_tag,
                                                                           .target_gfd = static_cast<uint32_t>(min_access_gfd),
                                                                           .redirect_cycle = global_sim_cycle,
                                                                           .access_bitmap = std::bitset<SUB_SEGMENT_COUNT>{},
                                                                           .target_gfd_valid = true,
                                                                           .access_count = 1,
                                                                           .segment_remote_penalty_count = 0};
                        iter_next_process->event_cycle += REDIRECTION_LATENCY;
                        redirection_handled = true;
                        redir_base_stats.redirect_inserts++;
                      }
                    }
                  } else {
                    redir_base_stats.global_invalid_skips++;
                  }
                }
#endif

                if (!redirection_handled) {
                // 8-case miss classification per channel: directory-full (N/A) miss.
                if (request_type == access_type::LOAD) {
                  // R_miss_NA(d): read miss on N/A(full) directory
                  baseline_8case_stats[channel_id].read_miss_na++;
                  // fallback(local) path penalty
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
#ifdef SWITCH_CACHE_CONFIG
                    switch_case_d_full_penalty_count++;
#endif
                } else if (request_type == access_type::RFO) {
                  // W_miss_NA(d*): write miss on N/A(full) directory
                  baseline_8case_stats[channel_id].write_miss_na++;
                  // fallback(local) path penalty
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
#ifdef SWITCH_CACHE_CONFIG
                    switch_case_dstar_full_penalty_count++;
#endif
                }

                // ========== [REFACTORING] LRU Victim 찾기 ==========
                // [기존 방식 - 주석처리] Bit manipulation으로 valid bit 확인
                // auto victim_it = std::find_if(table.begin(), table.end(), [](uint64_t e) {
                //   return ((e >> 8) & 0x1); // valid_bit == 1
                // });

                // Virtual dummies model a pre-filled directory without storing or
                // linearly scanning placeholder DirectoryEntry objects. Replacing
                // one has the same full-miss latency but no real coherence victim.
                if (directory_replace_dummy(channel_id)) {
                  class_entry.set_access_bits(1);
                  table.push_back(class_entry);
                } else if (const auto victim_it = std::find_if(table.begin(), table.end(),
                                                               [](const DirectoryEntry& e) { return e.valid(); });
                           victim_it != table.end()) {
                  uint64_t victim_sharer_count = static_cast<uint64_t>(__builtin_popcountll(victim_it->cpu_mask()));

                  // ccmsg proxy sum:
                  // (d): read miss on N/A(full) path -> sum victim sharers
                  // (d*): write miss on N/A(full) path -> sum victim sharers
                  if (request_type == access_type::LOAD)
                    baseline_8case_stats[channel_id].read_miss_na_ccmsg += victim_sharer_count;
                  else if (request_type == access_type::RFO)
                    baseline_8case_stats[channel_id].write_miss_na_ccmsg += victim_sharer_count;

// ========== [OPERATION_INTENSITY_PROFILING] STEP 3: Eviction-case cycle costs ==========
#ifdef OPERATION_INTENSITY_PROFILING_MODE
                  if (channel_id == 0) {
                    ch0_dir_stats.eviction_count++;
                    // Eviction: lookup(5) + victim_select(3) + eviction_write(3) + insert(2) = 13
                    ch0_dir_stats.cumulative_lookup_cycles += 5;
                    ch0_dir_stats.cumulative_eviction_cycles += (3 + 3 + 2);
                    ch0_dir_stats.cumulative_total_cycles += 13;

                    ch0_dir_stats.msg_D_to_S++; // Invalidation signal을 보냈을떄 메세지 수 추가.
                    ch0_dir_stats.msg_S_to_H += victim_sharer_count;
                  }
#endif
                  // ==================================================================================

                  // ========== [REFACTORING] Eviction 처리 ==========
                  // [기존 방식 - 주석처리] Bit shift로 tag 추출, bit clear로 invalid 설정
                  // uint64_t evicted_entry = *victim_it;
                  // uint64_t evicted_tag = evicted_entry >> 14;
                  // *victim_it = (*victim_it) & ~(1ULL << 8);

                  // [새로운 방식] DirectoryEntry 메서드 사용
                  uint64_t evicted_tag = victim_it->tag();
                  victim_it->invalidate(); // valid를 false로 설정
#ifdef SWITCH_CACHE_CONFIG
                  switch_cache_invalidate(channel_id, evicted_tag);
#endif
                  // =================================================

                  // ========== [REFACTORING] Delayed Eviction List에 저장 ==========
                  // [기존 방식 - 주석처리] uint64_t entry 저장
                  // delayed_eviction_list[channel_id].push_back({evicted_tag, global_sim_cycle, false, entry});

                  // [새로운 방식] DirectoryEntry class_entry 저장
                  delayed_eviction_list[channel_id].push_back({evicted_tag, global_sim_cycle, false, class_entry});
                  // ================================================================
                  // 꽉 찼을때, 요청 request의 event_cycle에 ROUND_TRIP_PENALTY만큼 latency penalty 부여 이거 동작하는거 확인했음. 원래 여기가 패널티 주는곳인데 260321 시나리오 구체화하면서 여기꺼 주석함.
                  // iter_next_process->event_cycle += ROUND_TRIP_PENALTY;

                  // ///////// SWITCH_DRAMSIM_MODE -> 이거 그냥 MSD_CF에 latency 모델링으로 실험 진행. 급해서.///////

                  // ✅ DRAM 용량별 penalty 계산 (카운터 기반 - BASELINE_INVALIDATION_MODE)
                  uint64_t capacity_penalty = 0;

                  // ✅ 절대값 threshold 기반 penalty 계산 (48, 36, 24, 12, 1)
                  int penalty_count_per_100 = 0;

                  if (total_dram_access > 48) {        // 48 이상
                    penalty_count_per_100 = 17;        // 100번 중 17번
                  } else if (total_dram_access > 36) { // 36 이상
                    penalty_count_per_100 = 18;        // 100번 중 18번
                  } else if (total_dram_access > 24) { // 24 이상
                    penalty_count_per_100 = 19;        // 100번 중 19번
                  } else if (total_dram_access > 12) { // 12 이상
                    penalty_count_per_100 = 21;        // 100번 중 21번
                  } else if (total_dram_access > 1) {  // 1 이상
                    penalty_count_per_100 = 32;        // 100번 중 32번
                  } else {
                    penalty_count_per_100 = 0; // 1 이하면 penalty 없음
                  }

                  // ✅ 누적 penalty 횟수 추적 (total_dram_access 증가에 따라 비례적으로 penalty 적용)
                  if (penalty_count_per_100 > 0) {
                    static uint64_t baseline_total_penalty_applied = 0;

                    // 현재까지 적용되어야 할 총 penalty 횟수 계산
                    uint64_t baseline_expected_total_penalties = (total_dram_access * penalty_count_per_100) / 100;

                    // 아직 적용하지 않은 penalty가 있다면 적용
                    if (baseline_expected_total_penalties > baseline_total_penalty_applied) {
                      capacity_penalty = 324;
                      baseline_total_penalty_applied++;
                      // fmt::print("  [BASELINE CUMULATIVE] PENALTY APPLIED | Applied: {} | Expected: {} | Access: {}\n",
                      //            baseline_total_penalty_applied, baseline_expected_total_penalties, total_dram_access);
                    } else {
                      capacity_penalty = 0;
                    }
                  }

                  // ✅ 총 레이턴시 적용

                  // iter_next_process->event_cycle += 320 + 320 + capacity_penalty;

                  // ///////// SWITCH_DRAMSIM_MODE -> 이거 그냥 MSD_CF에 latency 모델링으로 실험 진행. 급해서.///////

                  // fmt::print("[DEBUG] Adding to request_list - Channel: {}, Address: {:#x}, event_cycle: {}, current_Cycle: {}\n", channel_id,
                  //            iter_next_process->pkt->value().address, iter_next_process->event_cycle, global_sim_cycle);

                  // request_list[channel_id].push_back({iter_next_process->pkt->value().address, iter_next_process->pkt->value().v_address, global_sim_cycle,
                  // 0}); 새로운 request_list 생성 request_list.push_back 지금 요청하고 있는 request 의 주소와 global_sim_cycle 이거는 넣어놓고, response
                  // 처리하는 if 문에서 reqeust_list 다시 참고해서 ROUND_TRIP_PENALTY cycle 지났으면 table entry 추가하고 response 보내는 코드 추가할 것임.

                  for (auto it = delayed_eviction_list[channel_id].begin(); it != delayed_eviction_list[channel_id].end();) {
                    uint64_t evict_cycle = it->eviction_cycle;

                    if (!it->eviction_sent && global_sim_cycle >= evict_cycle + (ROUND_TRIP_PENALTY / 2)) {
                      // eviction_queue에 push. 근데 여기 evict될 애를 넣어야함. request 를 넣지 않고.
                      eviction_queue[channel_id].push(EvictionMessage(evicted_tag, // or track the original address
                                                                      0, cpu_mask, global_sim_cycle));
                      it->eviction_sent = true;
                    }

                    // ROUND_TRIP_PENALTY 3.6GHz 180ns
                    if (global_sim_cycle >= evict_cycle + ROUND_TRIP_PENALTY) {

                      // ========== [REFACTORING] Delayed Eviction - victim 찾기 ==========
                      // [기존 방식 - 주석처리] Bit shift로 tag 추출
                      // auto victim_real_it = std::find_if(table.begin(), table.end(), [&](uint64_t entry) {
                      //   uint64_t entry_tag = entry >> 14;
                      //   return entry_tag == it->entry;
                      // });

                      // [새로운 방식] DirectoryEntry의 tag() 메서드 사용
                      auto victim_real_it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == it->entry; });
                      // ================================================================

                      // 원래 eviction되기로 한 entry가 table에 아직 남아있다면 찾고 table, 즉 디렉토리에서 제거
                      if (victim_real_it != table.end()) {
                        // fmt::print("[DEBUG] Removing entry from table - Channel: {}, Tag: {:#x}, Entry: {:#x}\n", channel_id, it->entry, *victim_real_it);
                        table.erase(victim_real_it);

                        // ========== [REFACTORING] Delayed Eviction 후 새 entry 추가 ==========
                        // [기존 방식 - 주석처리] request_entry(uint64_t)에서 파싱 후 재생성
                        // uint64_t req_entry = it->request_entry;
                        // uint64_t req_tag = req_entry >> 14;
                        // uint8_t req_state = (req_entry >> 9) & 0x3;
                        // uint8_t req_cpu_mask = req_entry & 0xFF;
                        // DirectoryEntry reconstructed_entry(req_tag, req_state, req_cpu_mask);
                        // reconstructed_entry.set_access_bits(1);
                        // table.push_back(reconstructed_entry);

                        // [새로운 방식] request_entry가 이미 DirectoryEntry이므로 바로 사용
                        DirectoryEntry new_entry = it->request_entry; // DirectoryEntry 복사
                        new_entry.set_access_bits(1);                 // access_bits = 1 설정
                        table.push_back(new_entry);
                        // =================================================================
                      } else {
                        // fmt::print("[DEBUG] Entry not found in table - Channel: {}, Tag: {:#x}\n", channel_id, it->evicted_tag);
                      }

                      it = delayed_eviction_list[channel_id].erase(it); // 리스트에서도 삭제
                    } else {
                      ++it;
                    }
                  }

                  // fmt::print("[DELAYED_EVICT] Channel {} | Tag: {:#x} | Scheduled at cycle {} | Entry: {:#x}\n",
                  //  channel_id, evicted_tag >> 11, global_sim_cycle, evicted_tag);
                }
                }
              } else if (!skip_dir_insert_non_coherent_addr) {
// ========== [REFACTORING] Directory Miss - 테이블에 여유 공간 있을 때 ==========
// 테이블이 가득 차지 않았다면 새로운 entry 추가

                // 8-case miss classification per channel: directory-not-full (Avail) miss.
#if defined(FSCALE_DIRECTORY_EVALUATION)
                if (request_type == access_type::LOAD) {
#else
                if (request_type == access_type::LOAD)
#endif
                  baseline_8case_stats[channel_id].read_miss_avail++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved): a* half penalty.
                  // iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                } else if (request_type == access_type::RFO) {
#else
                else if (request_type == access_type::RFO)
#endif
                  baseline_8case_stats[channel_id].write_miss_avail++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved): a* half penalty.
                  // iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                }
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)

#ifdef SWITCH_CACHE_CONFIG
                // Miss-not-full (a*): apply half penalty in switch cache mode.
                // iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                // switch_case_astar_half_penalty_count++;
#endif
#else

#ifdef SWITCH_CACHE_CONFIG
                // Miss-not-full (a*): apply half penalty in switch cache mode.
                iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                switch_case_astar_half_penalty_count++;
#endif
#endif

// ========== [OPERATION_INTENSITY_PROFILING] STEP 3: Miss not-full cycle costs ==========
#ifdef OPERATION_INTENSITY_PROFILING_MODE
                if (channel_id == 0) {
                  // Miss not-full: lookup(5) + insert(2) = 7
                  ch0_dir_stats.cumulative_lookup_cycles += 5;
                  ch0_dir_stats.cumulative_miss_insert_cycles += 2;
                  ch0_dir_stats.cumulative_total_cycles += 7;
                }
#endif
                // ==================================================================================

                // [기존 방식 - 주석처리] Bit manipulation으로 access_bits = 001 설정 후 push
                // uint64_t new_entry = entry & ~(0x7ULL << 11);  // access_bits 영역 초기화
                // new_entry |= (1ULL << 11);                     // access_bits = 001
                // table.push_back(new_entry);

                // [새로운 방식] DirectoryEntry 클래스 사용
                // - 생성자에서 이미 access_bits = 0, valid = true로 설정됨
                // - set_access_bits(1)로 access_bits를 1로 설정
                class_entry.set_access_bits(1);
                table.push_back(class_entry);

                // fmt::print("[DIR_INSERT_NO_EVICT] Channel:{} Tag:{:#x} Addr:{:#x} CPU:{} Occupancy:{}/{} Cycle:{} - Entry inserted (directory not full)\n",
                //            channel_id, tag, iter_next_process->pkt->value().address, request_cpu,
                //            table.size(), TABLE_ENTRY_COUNT, global_sim_cycle);
                // ==================================================================
              }

// ========== [OPERATION_INTENSITY_PROFILING] STEP 4: Occupancy Tracking ==========
#ifdef OPERATION_INTENSITY_PROFILING_MODE
              if (channel_id == 0) {
                double occupancy_percent = (double)table.size() / TABLE_ENTRY_COUNT * 100.0;
                ch0_dir_stats.current_occupancy = occupancy_percent;
                ch0_dir_stats.max_occupancy_seen = std::max(ch0_dir_stats.max_occupancy_seen, occupancy_percent);

                // STEP 5: Detect 100% occupancy transition
                if (!ch0_dir_stats.occupancy_full_flag && occupancy_percent >= 100.0) {
                  ch0_dir_stats.occupancy_full_flag = true;
                  ch0_dir_stats.occupancy_full_cycle = global_sim_cycle;
                  fmt::print("[OI-PROFILING] ⚠️  OCCUPANCY 100%% REACHED at cycle {}\n", global_sim_cycle);
                }
              }
#endif
              // ==================================================================================

// table.push_back(entry);
#endif

#if defined(REDIRECTION_MODE) && !defined(REDIRECTION_WITH_BASELINE)

              // Directory Miss && Directory Full
              if (table.size() >= TABLE_ENTRY_COUNT) {
                uint64_t addr = iter_next_process->pkt->value().address;
                constexpr uint64_t SUB_SEGMENT_SIZE = SEGMENT_SIZE / SUB_SEGMENT_COUNT;
                uint64_t segment_id_tag = addr / SEGMENT_SIZE;
                uint64_t offset_in_segment = addr % SEGMENT_SIZE;
                uint32_t sub_index = offset_in_segment / SUB_SEGMENT_SIZE; //

                auto& this_record_table = record_table[channel_id];
                auto record_it = this_record_table.find(segment_id_tag);

                // Tag Hit (Record Table)
                if (record_it != this_record_table.end()) {
                  // Tag Hit, redirected, Access Count ++
                  record_it->second.access_count++;

                  // Tag Hit, target_gfd_valid=1 ( Tag Hit일때는 Global Valid bit 고려 x)
                  if (record_it->second.target_gfd_valid == 1) {
                    // Tag Hit, Target_gfd_valid=1, Bloom Filter hit -> Redirection and update target Dir.

                    uint32_t redirected_gfd = record_it->second.target_gfd;
                    auto& redirected_table = channel_tables[redirected_gfd];

                    // ✅ tracking table update
                    tracking_table[redirected_gfd].access_count++;

                    // ✅ 디버그 출력

                    if (redirected_table.size() >= TABLE_ENTRY_COUNT) {
                      // 만약 꽉 찼다면 invalid로 바꿈
                      tracking_table[redirected_gfd].target_gfd_valid = false;
                      record_it->second.target_gfd_valid = false; // ⬅️ 이 줄 추가 여기 segmentation fault 날 가능성 있음.
                    } else {

                      bool entry_found = false;
                      for (auto& e : redirected_table) {
                        if (e.tag() == tag) {
                          entry_found = true;

                          // ✅ access_bits +1 (최대 7) 및 cpu_mask 갱신
                          e.set_access_bits(std::min<uint8_t>(static_cast<uint8_t>(e.access_bits() + 1), 7));
                          e.add_cpu_mask(cpu_mask);

                          break;
                        }
                      }

                      if (!entry_found) {
                        DirectoryEntry redirected_entry = class_entry;

                        // redirected bit set 1 왜냐하면 eviction 할떄 이거 셋팅된애들만 eviction을 시키려고
                        redirected_entry.set_redirected(true);
                        redirected_entry.set_access_bits(1);

                        redirected_table.push_back(redirected_entry);
                        // fmt::print("[RECORD_TABLE_BLOOM_FILTER_HIT-REDIRECT] Addr: {:#x} | Segment ID TAG: {} | sub_index: {} | Original GFD: {} → Redirect
                        // GFD:
                        // "
                        //            "{} | Cycle: {}\n",
                        //            addr, segment_id_tag, sub_index, channel_id, redirected_gfd, global_sim_cycle);
                      }
                    }

                    // ✅ Redirection penalty: REDIRECTION_LATENCY cycles
                    iter_next_process->event_cycle += REDIRECTION_LATENCY;

                    // Tag hit, Valid bit hit, Bloom Filter miss -> Redirection and update Bloom Filter
                    // ✅ Bloom Filter miss면 업데이트
                    if (!record_it->second.access_bitmap.test(sub_index)) {
                      record_it->second.access_bitmap.set(sub_index); // bloom filter 갱신
                    }

                  }
                  // Tag Hit, Valid = 0
                  else {

                    // Bloom filter hit
                    // Bloom filter hit → 여전히 해당 sub_index에서 redirection하려는 요청임
                    if (record_it->second.access_bitmap.test(sub_index)) {
                      uint32_t redirected_gfd = record_it->second.target_gfd;
                      auto& redirected_table = channel_tables[redirected_gfd];

                      // // 이 entry가 실제로 디렉토리 내에 존재하는지 확인
                      // bool entry_found = std::any_of(redirected_table.begin(), redirected_table.end(), [&](uint64_t e) { return (e >> 14) == (addr >> 14);
                      // });

                      bool entry_found = false;

                      for (auto& e : redirected_table) {
                        if (e.tag() == tag) {
                          entry_found = true;

                          // ✅ access_bits +1 (최대 7) 및 cpu_mask 갱신
                          e.set_access_bits(std::min<uint8_t>(static_cast<uint8_t>(e.access_bits() + 1), 7));
                          e.add_cpu_mask(cpu_mask);

                          break;
                        }
                      }

                      if (entry_found) {
                        // ✅ Hit → redirection 가능 (재활성화 가능)
                        // fmt::print("[RE-REDIRECT_HIT] Addr: {:#x} | Reuse target GFD: {} | Cycle: {}\n", addr, redirected_gfd, global_sim_cycle);
                        iter_next_process->event_cycle += REDIRECTION_LATENCY; // redirection penalty
                        tracking_table[redirected_gfd].access_count++;         // access count 증가
                      } else {
                        // ❌ Miss → remote penalty 부여
                        // fmt::print("[RE-REDIRECT_MISS] Addr: {:#x} | target GFD: {} has no entry | Remote Penalty\n", addr, redirected_gfd);
                        iter_next_process->event_cycle += REDIRECTION_LATENCY; // redirection penalty
#ifndef REDIRECTION_IDEAL_MODE
                        iter_next_process->event_cycle += ROUND_TRIP_PENALTY; // remote miss penalty
                        global_remote_penalty_count += 1;
                        // Tag Hit, redirected, segment_remote_penalty_count
                        record_it->second.segment_remote_penalty_count++;

                        // 0604
                        uint32_t failed_gfd = record_it->second.target_gfd;
                        if (!flush_done[failed_gfd]) {
                          // === [REDIRECTION_FLUSH_ON_REMOTE_PENALTY with EVICTION_PERCENT] ===
                          auto& failed_table = channel_tables[failed_gfd];

                          // 1. segment_id_tag 추출 for all entries in record_table[*] targeting failed_gfd
                          std::vector<std::pair<uint64_t, uint64_t>> penalty_list; // <segment_id_tag, penalty_count>

                          for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
                            for (const auto& kv : record_table[ch]) {
                              if (kv.second.target_gfd == failed_gfd) {
                                penalty_list.emplace_back(kv.first, kv.second.segment_remote_penalty_count);
                              }
                            }
                          }

                          // 2. 내림차순 정렬
                          std::sort(penalty_list.begin(), penalty_list.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

                          // 3. 상위 EVICTION_PERCENT만 대상 선정
                          size_t total = penalty_list.size();
                          size_t num_to_evict = std::ceil((EVICTION_PERCENT / 100.0) * total);

                          for (size_t i = 0; i < num_to_evict; ++i) {
                            uint64_t segment_id_tag = penalty_list[i].first;

                            // failed_table에서 해당 segment에 해당하는 entry만 제거
                            for (auto t_it = failed_table.begin(); t_it != failed_table.end();) {
                              uint64_t evicted_tag = t_it->tag();
                              uint64_t entry_segment_tag = evicted_tag * 64 / SEGMENT_SIZE;
                              bool valid = t_it->valid();
                              bool redirected = t_it->redirected();

                              if (valid && redirected && entry_segment_tag == segment_id_tag) {
                                eviction_queue[failed_gfd].push(EvictionMessage(evicted_tag, 0, cpu_mask, global_sim_cycle));
                                t_it = failed_table.erase(t_it);
                              } else {
                                ++t_it;
                              }
                            }

                            // record_table에서도 제거
                            for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
                              auto& rt = record_table[ch];
                              auto it = rt.find(segment_id_tag);
                              if (it != rt.end() && it->second.target_gfd == failed_gfd)
                                rt.erase(it);
                            }
                          }

                          fmt::print("[@@@REDIRECTION_BLOCKED] GFD {} is flushed and blocked from redirection due to top {}% remote penalties | Cycle: {}\n",
                                     failed_gfd, EVICTION_PERCENT, global_sim_cycle);

                          // 처음 한 번만 flush 진행. 그 다음부터는 eviction을 진행.
                          flush_done[failed_gfd] = true;
                        }

                        tracking_table[failed_gfd].target_gfd_valid = false;

#endif
                        auto victim_it = std::find_if(redirected_table.begin(), redirected_table.end(), [](const DirectoryEntry& e) {
                          return e.valid();
                        });

                        if (victim_it != redirected_table.end()) {
                          uint64_t evicted_tag = victim_it->tag();
                          victim_it->invalidate();
#ifdef SWITCH_CACHE_CONFIG
                          switch_cache_invalidate(redirected_gfd, evicted_tag);
#endif

                          // fmt::print("[RE-REDIRECT_LRU_EVICT] GFD {} | Evicted Tag: {:#x} | Cycle: {}\n", redirected_gfd, evicted_tag, global_sim_cycle);

                          // evicted entry 삭제
                          redirected_table.erase(victim_it);
                        }

                        // 새 entry 삽입
                        DirectoryEntry redirected_entry = class_entry;
                        // redirected bit set 1 왜냐하면 eviction 할떄 이거 셋팅된애들만 eviction을 시키려고
                        redirected_entry.set_redirected(true);
                        redirected_entry.set_access_bits(1);
                        redirected_table.push_back(redirected_entry);
                        tracking_table[redirected_gfd].access_count++;

                        // fmt::print("[RE-REDIRECT_INSERT] Addr: {:#x} → Inserted to Redirected GFD {} | Cycle: {}\n", addr, redirected_gfd, global_sim_cycle);
                      }
                    }

                    // Tag Hit, Valid =1 Bloom Filter miss
                    else {

                      // Redirection 못 함 → Local Directory로 처리
                      // Local LRU eviction (channel_id 기준)
                      auto& local_table = channel_tables[channel_id];

                      if (local_table.size() >= TABLE_ENTRY_COUNT) {
                        auto victim_it = std::find_if(local_table.begin(), local_table.end(), [](const DirectoryEntry& e) {
                          return e.valid();
                        });

                        if (victim_it != local_table.end()) {
                          uint64_t evicted_tag = victim_it->tag();
                          victim_it->invalidate();
#ifdef SWITCH_CACHE_CONFIG
                          switch_cache_invalidate(channel_id, evicted_tag);
#endif

                          // fmt::print("[LOCAL_LRU_EVICT_AFTER_BLOOM_MISS] Addr: {:#x} | Evict Tag: {:#x} | Local GFD: {} | Cycle: {}\n", addr, evicted_tag,
                          //            channel_id, global_sim_cycle);
                          local_table.erase(victim_it); // 👉 바로 erase
                          DirectoryEntry local_entry = class_entry;
                          local_entry.set_access_bits(1);
                          local_table.push_back(local_entry);
                        }
                      }

                      iter_next_process->event_cycle += ROUND_TRIP_PENALTY; // Local miss penalty
                      // fmt::print("[BLOOM_MISS_LOCAL_INSERT] Addr: {:#x} | Segment ID TAG: {} | sub_index: {} | Local GFD: {} | Cycle: {}\n", addr,
                      // segment_id_tag,
                      //            sub_index, channel_id, global_sim_cycle);
                    }
                  }

                }
                // Tag Miss (Record Table)
                else {
                  // Tag Miss, Global Valid = 1
                  if (global_valid == 1) {
                    if (new_record_global_valid == 1) {

                      // 1. Valid GFD 중 최소 접근 GFD 탐색 in tracking table switch
                      // int min_access_gfd = -1;
                      // // uint64_t min_access_count = UINT64_MAX;

                      // // for (int i = 0; i < DRAM_CHANNELS; ++i) {
                      // //   if (tracking_table[i].target_gfd_valid && tracking_table[i].access_count < min_access_count) {
                      // //     min_access_gfd = i;
                      // //     min_access_count = tracking_table[i].access_count;
                      // //   }
                      // // }

                      // 1. 원래 위와같이 tracking table의 count로 해야하는데 따져보면 occupancy를 계속 알 수 있기 때문에 더 정확하게 이것으로.
                      double min_occupancy_rate = 101.0; // 100%보다 큰 초기값
                      int min_access_gfd = -1;

                      for (int i = 0; i < DRAM_CHANNELS; ++i) {
                        if (tracking_table[i].target_gfd_valid) {
                          double occupancy_rate = 100.0 * channel_tables[i].size() / static_cast<double>(TABLE_ENTRY_COUNT);

                          if (occupancy_rate < min_occupancy_rate) {
                            min_occupancy_rate = occupancy_rate;
                            min_access_gfd = i;
                          }
                        }
                      }

                      // Redirection 할 GFD들이 모두 tracking table 상으로 invalid -> 그러면 global valid bit을 0으로 만듦
                      if (min_access_gfd == -1) {

                        // ✅ 모든 GFD가 target_gfd_valid == false → redirection 불가
                        global_valid = false;
                        new_record_global_valid = false;

                      }
                      // Tag Miss, Global Valid = 1,  Redirection할 target gfd 존재한다는 뜻.
                      else {
                        // redirected GFD에 entry 삽입 시도
                        auto& redirected_table = channel_tables[min_access_gfd];

                        // 만약 target dir.이 꽉 찼다면, 어쩔 수 없는 Miss Penalty. 근데 이거는 한 번만 호출됨. 왜냐하면 이러면 global valid bit 0 될것이기
                        // 때문임.
                        if (redirected_table.size() >= TABLE_ENTRY_COUNT) {

                          // 아래 코드 잘 안일어날 뿐더러, (ROUND_TRIP_PENALTY / 2) cycle 지나고 이 조건문을 안 들어옴. 따라서 그냥 주석처리했음. 왜냐하면
                          // global valid =1 인데, 가장 적게 access 된 gfd가 directory가 없다는 경우는 한번 불리기 때문임.
                          // //////////// 여기에 LRU eviction 적용해야하고, remote penalty 적용해야함.//////////////////////

                          // LRU eviction: valid == 1인 entry 중 앞에서부터 찾음
                          auto victim_it = std::find_if(redirected_table.begin(), redirected_table.end(), [](const DirectoryEntry& e) {
                            return e.valid();
                          });

                          if (victim_it != redirected_table.end()) {
                            uint64_t evicted_tag = victim_it->tag();

                            // Eviction debug
                            // fmt::print("[REDIRECTION_REMOTE_LRU_EVICT] GFD {} | Evicted Tag: {:#x} | Cycle: {}\n", min_access_gfd, evicted_tag,
                            // global_sim_cycle);

                            // 삭제
                            redirected_table.erase(victim_it);
#ifdef SWITCH_CACHE_CONFIG
                            switch_cache_invalidate(static_cast<uint32_t>(min_access_gfd), evicted_tag);
#endif

                            // 새로운 entry 삽입
                            DirectoryEntry redirected_entry = class_entry;
                            // redirected bit set 1 왜냐하면 eviction 할떄 이거 셋팅된애들만 eviction을 시키려고
                            redirected_entry.set_redirected(true);
                            redirected_entry.set_access_bits(1);
                            redirected_table.push_back(redirected_entry);

                            // tracking update
                            tracking_table[min_access_gfd].access_count++;

                            // record_table update: target valid = false (즉시 eviction이면 target dir 상태 바꿔줘야 함)
                            this_record_table[segment_id_tag] = RedirectRecord{.segment_id_tag = segment_id_tag,
                                                                               .target_gfd = static_cast<uint32_t>(min_access_gfd),
                                                                               .redirect_cycle = global_sim_cycle,
                                                                               .access_bitmap = std::bitset<SUB_SEGMENT_COUNT>().set(sub_index),
                                                                               .target_gfd_valid = false};

                            // Penalty 적용
                            // iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                          }

                          ///////////////////////////////////////////////////////////////////////////////////////////

                          // Tracking table에 와서 target_gfd_valid를 invalid로 바꿔줌
                          tracking_table[min_access_gfd].target_gfd_valid = false;
                          // fmt::print("[REDIRECTED_TARGET_FULL] GFD {} full → Marked invalid\n", min_access_gfd);
                        }
                        // Tag miss, Global valid=1, bloom filter miss, 자리가 있을때는 redirection and update record table
                        else {
                          // Entry 삽입 및 count 증가
                          DirectoryEntry redirected_entry = class_entry;
                          // redirected bit set 1 왜냐하면 eviction 할떄 이거 셋팅된애들만 eviction을 시키려고
                          redirected_entry.set_redirected(true);
                          redirected_entry.set_access_bits(1);
                          redirected_table.push_back(redirected_entry);
                          tracking_table[min_access_gfd].access_count++;

                          // 3. Record table 업데이트, global valid 여기서 true로 바꿔도 되는건가?
                          this_record_table[segment_id_tag] = RedirectRecord{.segment_id_tag = segment_id_tag,
                                                                             .target_gfd = static_cast<uint32_t>(min_access_gfd),
                                                                             .redirect_cycle = global_sim_cycle,
                                                                             .access_bitmap = std::bitset<SUB_SEGMENT_COUNT>().set(sub_index),
                                                                             .target_gfd_valid = true};
                          //  .global_valid = true};

                          // fmt::print("[REDIRECTION_SUCCESS] Addr: {:#x} | Segment ID TAG: {} | sub_index: {} | Original GFD: {} → Redirected GFD: {}\n",
                          // addr,
                          //            segment_id_tag, sub_index, channel_id, min_access_gfd);
                          // TODO: Update Redirection Penalty. REDIRECTION_LATENCY cycle, 3.6GHz 100ns (port 당 10ns -40ns, retimer 5ns 50ns -> 10ns -40ns
                          // 따라서 180ns -80ns = 100ns) Redirection penalty. redirection success and 이득을 가짐.
                          iter_next_process->event_cycle += REDIRECTION_LATENCY;
                        }
                      }
                    }
                  }

                  // Global valid == 0 → redirection 못함 and bloom filter hit이 날 수가 없음. tag에 해당하는 entry가 없기 때문에
                  else {

                    /////////////////////// Local LRU /////////////////////////////////
                    // ✅ 수정된 코드 (valid한 entry 중 가장 앞에 있는 것)
                    auto victim_it = std::find_if(table.begin(), table.end(), [](const DirectoryEntry& e) {
                      return e.valid();
                    });

                    if (victim_it != table.end()) {
                      uint64_t evicted_tag = victim_it->tag();

                      // valid 비트를 0으로 설정
                      victim_it->invalidate();
#ifdef SWITCH_CACHE_CONFIG
                      switch_cache_invalidate(channel_id, evicted_tag);
#endif

                      // eviction 리스트에 push
                      delayed_eviction_list[channel_id].push_back(DelayedEvictionEntry{evicted_tag, global_sim_cycle, false, class_entry});
                      // 꽉 찼을때, 요청 request의 event_cycle에 ROUND_TRIP_PENALTY만큼 latency penalty 부여 이거 동작하는거 확인했음.
                      iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                      // fmt::print("[DEBUG] Adding to request_list - Channel: {}, Address: {:#x}, event_cycle: {}, current_Cycle: {}\n", channel_id,
                      //            iter_next_process->pkt->value().address, iter_next_process->event_cycle, global_sim_cycle);

                      // request_list[channel_id].push_back({iter_next_process->pkt->value().address, iter_next_process->pkt->value().v_address,
                      // global_sim_cycle, 0}); 새로운 request_list 생성 request_list.push_back 지금 요청하고 있는 request 의 주소와 global_sim_cycle 이거는
                      // 넣어놓고, response 처리하는 if 문에서 reqeust_list 다시 참고해서 ROUND_TRIP_PENALTY cycle 지났으면 table entry 추가하고 response 보내는
                      // 코드 추가할 것임.

                      for (auto it = delayed_eviction_list[channel_id].begin(); it != delayed_eviction_list[channel_id].end();) {
                        uint64_t evict_cycle = it->eviction_cycle;

                        if (!it->eviction_sent && global_sim_cycle >= evict_cycle + (ROUND_TRIP_PENALTY / 2)) {
                          // eviction_queue에 push. 근데 여기 evict될 애를 넣어야함. request 를 넣지 않고.
                          eviction_queue[channel_id].push(EvictionMessage(evicted_tag, // or track the original address
                                                                          0, cpu_mask, global_sim_cycle));
                          it->eviction_sent = true;
                        }

                        // ROUND_TRIP_PENALTY 3.6GHz 180ns
                        if (global_sim_cycle >= evict_cycle + ROUND_TRIP_PENALTY) {

                          auto victim_real_it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& current_entry) {
                            return current_entry.tag() == it->entry;
                          });

                          // 원래 eviction되기로 한 entry가 table에 아직 남아있다면 찾고 table, 즉 디렉토리에서 제거
                          if (victim_real_it != table.end()) {
                            // fmt::print("[DEBUG] Removing entry from table - Channel: {}, Tag: {:#x}, Entry: {:#x}\n", channel_id, it->entry,
                            // *victim_real_it);
                            table.erase(victim_real_it);

                            // ✅ 새로 삽입할 entry에 access_bits = 001 설정
                            DirectoryEntry new_entry = it->request_entry;
                            new_entry.set_access_bits(1);
                            table.push_back(new_entry);

                          } else {
                            // fmt::print("[DEBUG] Entry not found in table - Channel: {}, Tag: {:#x}\n", channel_id, it->evicted_tag);
                          }

                          it = delayed_eviction_list[channel_id].erase(it); // 리스트에서도 삭제
                        } else {
                          ++it;
                        }
                      }

                      // Local Penalty!
                      // fmt::print("[DELAYED_EVICT_LOCAL_PENALTY] Channel {} | Tag: {:#x} | Scheduled at cycle {} | Entry: {:#x}\n",
                      //  channel_id, evicted_tag >> 11, global_sim_cycle, evicted_tag);
                    }

                    /////////////////////// Local LRU //////////////////////////////////////////////////////// Local LRU /////////////////////////////////
                  }
                }

              }
              // Dir 꽉 안 찼을때
              else {
                // Directory에 여유 공간 있음 → 그냥 삽입
                class_entry.set_access_bits(1);
                table.push_back(class_entry);
              }

#endif
              // ← RFO/LOAD일 때만 directory 처리하는 else 블록 종료
            } // ← WRITE 필터링 if-else 종료
            // =================================================================================
          }
          // ✅ 일정 주기마다 채널별 상태 출력

          // fmt::print("retired instructions: {} \n",global_num_retired);

          static uint64_t last_debug_cycle = 0;
          static uint64_t debug_print_counter = 0; // ✅ 5번마다 detailed analysis

          if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
            last_debug_cycle = global_sim_cycle;
            debug_print_counter++;

            // 예시
            for (std::size_t i = 0; i < g_cpu_instr_count.size(); ++i) {
              double cumulative_ipc = (global_sim_cycle > 0) ? (static_cast<double>(g_cpu_instr_count[i]) / static_cast<double>(global_sim_cycle)) : 0.0;
              fmt::print("CPU {} instructions: {} cycles: {} cumulative IPC: {:.4f}\n", i, g_cpu_instr_count[i], global_sim_cycle, cumulative_ipc);
            }

            fmt::print("\n===== [Main Phase, No Warmup] DEBUG: CHANNEL STATUS (Instructions: {}, Global_sim_Cycle {}, Current_cycle {}) =====\n",
                       static_cast<unsigned long long>(global_num_retired), global_sim_cycle, current_cycle);

#ifdef SCENARIO_PROFILE
            fmt::print("[M_ACCESS_SUM] total={}\n", main_m_state_access_count);
#endif

#ifdef OPERATION_INTENSITY_PROFILING_MODE
            if (ch0_dir_stats.lookup_count > 0) {
              double avg_cycles_per_op = (double)ch0_dir_stats.cumulative_total_cycles / ch0_dir_stats.lookup_count;
              uint64_t stall_cycle = ch0_dir_stats.msg_D_to_S * ROUND_TRIP_PENALTY;
              fmt::print("[OI_CYCLE_PROFILING CH0] Cycle {}: Lookups={} | Avg Cy/Op={:.2f} | Occupancy={:.1f}% | #msg_H_to_S: {} | #msg_S_to_D: {} | "
                         "#msg_D_to_S: {} | #msg_S_to_H: {} | stall_cycle: {}\n",
                         global_sim_cycle, ch0_dir_stats.lookup_count, avg_cycles_per_op, ch0_dir_stats.current_occupancy, ch0_dir_stats.msg_H_to_S,
                         ch0_dir_stats.msg_S_to_D, ch0_dir_stats.msg_D_to_S, ch0_dir_stats.msg_S_to_H, stall_cycle);
            }
#endif

#ifdef REDIRECTION_WITH_BASELINE
            fmt::print("[RWB] rec_hit={} rec_miss={} redir_hit={} redir_insert={} redir_recover={} remote_penalty={} flush={} flush_evicted={} target_full={} gvalid_skip={}\n",
                       redir_base_stats.record_hits, redir_base_stats.record_misses, redir_base_stats.redirect_hits,
                       redir_base_stats.redirect_inserts, redir_base_stats.redirect_recoveries, redir_base_stats.remote_penalties,
                       redir_base_stats.flush_events, redir_base_stats.flush_evictions, redir_base_stats.target_full_events,
                       redir_base_stats.global_invalid_skips);
#endif

#ifdef FSCALE_DIRECTORY_SCALING
            {
              uint64_t dummy_remaining = 0;
              for (auto count : global_directory_dummy_entries)
                dummy_remaining += count;
              fmt::print("[VIRTUAL_FULL_DIRECTORY] remaining={} local_replaced={} buffer_evicted={} periodic_evicted={}\n", dummy_remaining,
                         global_dummy_local_replacements, global_dummy_buffer_evictions, global_dummy_periodic_evictions);
            }
#endif

#ifdef SWITCH_CACHE_CONFIG
            {
              const uint64_t switch_cache_lookup_total = switch_dir_cache_hit + switch_dir_cache_miss;
              const double switch_cache_hit_rate =
                  (switch_cache_lookup_total > 0) ? (100.0 * static_cast<double>(switch_dir_cache_hit) / static_cast<double>(switch_cache_lookup_total)) : 0.0;
              fmt::print("[SWITCH_CACHE] size={} lookup={} hit={} miss={} hit_rate={:.2f}%\n", SWITCH_CACHE_SIZE,
                         switch_cache_lookup_total, switch_dir_cache_hit, switch_dir_cache_miss, switch_cache_hit_rate);
#if defined(FSCALE_DIRECTORY_EVALUATION)
              fmt::print("[SWITCH_CACHE_CASE] b_half={} c_half={} cstar_half={} d_full={} dstar_full={}\n",
                         switch_case_b_half_penalty_count, switch_case_c_half_penalty_count, switch_case_cstar_half_penalty_count, switch_case_d_full_penalty_count,
#else
              fmt::print("[SWITCH_CACHE_CASE] a_half={} astar_half={} b_half={} c_half={} cstar_half={} d_full={} dstar_full={}\n",
                         switch_case_a_half_penalty_count, switch_case_astar_half_penalty_count, switch_case_b_half_penalty_count,
                         switch_case_c_half_penalty_count, switch_case_cstar_half_penalty_count, switch_case_d_full_penalty_count,
#endif
                         switch_case_dstar_full_penalty_count);
            }
#endif

            bool all_channels_full = true;
            uint64_t total_read_hit_s = 0;
            uint64_t total_read_hit_m = 0;
            uint64_t total_read_miss_avail = 0;
            uint64_t total_read_miss_na = 0;
            uint64_t total_write_hit_s = 0;
            uint64_t total_write_hit_m = 0;
            uint64_t total_write_miss_avail = 0;
            uint64_t total_write_miss_na = 0;
            uint64_t total_read_miss_na_ccmsg = 0;
            uint64_t total_write_hit_s_ccmsg = 0;
            uint64_t total_write_miss_na_ccmsg = 0;
            double total_acc_occupancy = 0.0;

            for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
              uint64_t dbus_congested = channels[i].sim_stats.dbus_cycle_congested;
              uint64_t rq_rd_hit = channels[i].sim_stats.RQ_RD_ROW_BUFFER_HIT;
              uint64_t rq_wr_hit = channels[i].sim_stats.RQ_WR_ROW_BUFFER_HIT;
              uint64_t wq_hit = channels[i].sim_stats.WQ_ROW_BUFFER_HIT;
              uint64_t rq_rd_miss = channels[i].sim_stats.RQ_RD_ROW_BUFFER_MISS;
              uint64_t rq_wr_miss = channels[i].sim_stats.RQ_WR_ROW_BUFFER_MISS;
              uint64_t wq_miss = channels[i].sim_stats.WQ_ROW_BUFFER_MISS;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
              uint64_t rq_full = channels[i].sim_stats.RQ_FULL;
#endif

              double miss_rate = (access_count[i] > 0) ? (100.0 * miss_count[i] / access_count[i]) : 0.0;
              double occupancy_rate = (100.0 * directory_logical_size(i) / TABLE_ENTRY_COUNT);
              occupancy_vec[i] = occupancy_rate;

              if (occupancy_rate < 100.0)
                all_channels_full = false;

              const auto& b8 = baseline_8case_stats[i];
              total_read_hit_s += b8.read_hit_s;
              total_read_hit_m += b8.read_hit_m;
              total_read_miss_avail += b8.read_miss_avail;
              total_read_miss_na += b8.read_miss_na;
              total_write_hit_s += b8.write_hit_s;
              total_write_hit_m += b8.write_hit_m;
              total_write_miss_avail += b8.write_miss_avail;
              total_write_miss_na += b8.write_miss_na;
              total_read_miss_na_ccmsg += b8.read_miss_na_ccmsg;
              total_write_hit_s_ccmsg += b8.write_hit_s_ccmsg;
              total_write_miss_na_ccmsg += b8.write_miss_na_ccmsg;
              total_acc_occupancy += occupancy_rate;

              // ========== [OPERATION_INTENSITY_PROFILING] Channel 0 with profiling data ==========
              if (i == 0) {
#ifdef OPERATION_INTENSITY_PROFILING_MODE
                fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{} | "
#if defined(FSCALE_DIRECTORY_EVALUATION)
                           "[OI] Occupancy: {:.1f}% | EvictionCount: {}\n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss, ch0_dir_stats.current_occupancy,
                           ch0_dir_stats.eviction_count);
#else
                           "RQ_FULL:{} | [OI] Occupancy: {:.1f}% | EvictionCount: {}\n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss, rq_full,
                           ch0_dir_stats.current_occupancy, ch0_dir_stats.eviction_count);
#endif
#else
#if defined(FSCALE_DIRECTORY_EVALUATION)
                fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{}\n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss);
#else
                fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{} | RQ_FULL:{}\n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss, rq_full);
#endif
#endif
              } else {
                fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | RQ_HIT(RD:{} WR:{}) WQ_HIT:{} | RQ_MISS(RD:{} WR:{}) WQ_MISS:{} | "
#if defined(FSCALE_DIRECTORY_EVALUATION)
                           "\n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss);
#else
                           "RQ_FULL:{} | \n",
                           i, miss_rate, occupancy_rate, rq_rd_hit, rq_wr_hit, wq_hit, rq_rd_miss, rq_wr_miss, wq_miss, rq_full);
#endif
              }
            }

#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
            // Human-readable aligned table for terminal view.
            fmt::print("[8CASE] {:>7} {:>12} {:>14} {:>12} {:>12} {:>15} {:>12} {:>13} {:>12} {:>13} {:>12} {:>15} {:>12} {:>8}\n",
                       "ch", "acc_occ(%)", "gcycle", "R_hit_S(a)", "R_hit_M(c)", "R_miss_Avail(a*)", "R_miss_NA(d)", "(d)_ccmsg",
                       "W_hit_S(b)", "(b)_ccmsg", "W_hit_M(c*)", "W_miss_Avail(a*)", "W_miss_NA(d*)", "(d*)_ccmsg");
            for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
              const auto& b8 = baseline_8case_stats[i];
              fmt::print("[8CASE] {:>7} {:>12.2f} {:>14} {:>12} {:>12} {:>15} {:>12} {:>13} {:>12} {:>13} {:>12} {:>15} {:>12} {:>14}\n", i,
                         occupancy_vec[i], global_sim_cycle, b8.read_hit_s, b8.read_hit_m, b8.read_miss_avail, b8.read_miss_na,
                         b8.read_miss_na_ccmsg, b8.write_hit_s, b8.write_hit_s_ccmsg, b8.write_hit_m, b8.write_miss_avail, b8.write_miss_na,
                         b8.write_miss_na_ccmsg);
            }
#else
            // Human-readable [8CASE] table is intentionally disabled to reduce debug log volume.
#endif
            double avg_acc_occupancy = (DRAM_CHANNELS > 0) ? (total_acc_occupancy / DRAM_CHANNELS) : 0.0;
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
            fmt::print("[8CASE] {:>7} {:>12.2f} {:>14} {:>12} {:>12} {:>15} {:>12} {:>13} {:>12} {:>13} {:>12} {:>15} {:>12} {:>14}\n", "TOTAL",
                       avg_acc_occupancy, global_sim_cycle, total_read_hit_s, total_read_hit_m, total_read_miss_avail, total_read_miss_na,
                       total_read_miss_na_ccmsg, total_write_hit_s, total_write_hit_s_ccmsg, total_write_hit_m, total_write_miss_avail,
                       total_write_miss_na, total_write_miss_na_ccmsg);
#else
            (void)avg_acc_occupancy;
#endif

            // 8-case summary in TSV for easy parsing with grep/cut and spreadsheet paste.
            // Column order: channel, acc_occupancy, global_sim_cycle, read(S/M/A/N), write(S/M/A/N)
            // fmt::print("8CASE_TSV\tch\tacc_occ.\tgcycle\tR_hit_S(a)\tR_hit_M(c)\tR_miss_Avail(a*)\tR_miss_NA(d)\t(d)_ccmsg\tW_hit_S(b)\t(b)_ccmsg\tW_hit_M(c*)\tW_miss_Avail(a*)\tW_miss_NA(d*)\t(d*)_ccmsg\n");
            // for (uint32_t i = 0; i < DRAM_CHANNELS; i++) {
            //   const auto& b8 = baseline_8case_stats[i];
            //   fmt::print("8CASE_TSV\t{}\t{:.2f}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n", i, occupancy_vec[i], global_sim_cycle,
            //              b8.read_hit_s, b8.read_hit_m, b8.read_miss_avail, b8.read_miss_na, b8.read_miss_na_ccmsg, b8.write_hit_s,
            //              b8.write_hit_s_ccmsg, b8.write_hit_m, b8.write_miss_avail, b8.write_miss_na, b8.write_miss_na_ccmsg);
            // }
            // fmt::print("8CASE_TSV\tTOTAL\t{:.2f}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n", avg_acc_occupancy, global_sim_cycle,
            //            total_read_hit_s, total_read_hit_m, total_read_miss_avail, total_read_miss_na, total_read_miss_na_ccmsg,
            //            total_write_hit_s, total_write_hit_s_ccmsg, total_write_hit_m, total_write_miss_avail, total_write_miss_na,
            //            total_write_miss_na_ccmsg);

            // ========== [FALSE SHARING ANALYSIS] Every 5th interval ==========
#ifdef FALSE_SHARING_DEBUG
            if (debug_print_counter % 5 == 0) {
              fmt::print("\n===== [FALSE_SHARING_DETAILED] Analysis (Interval #{}) =====\n", debug_print_counter);

              for (uint32_t ch = 0; ch < DRAM_CHANNELS; ch++) {
                auto& table = channel_tables[ch];
                uint64_t total_entries = table.size();
                uint64_t entries_in_llc = 0;
                uint64_t entries_not_in_llc = 0;
                uint64_t warmup_entries = 0;
                uint64_t warmup_not_in_llc = 0;
                uint64_t main_not_in_llc = 0;

                // Check each directory entry
                for (const auto& entry : table) {
                  if (!entry.valid())
                    continue;

                  bool in_llc = check_entry_in_llc(entry.tag(), NUM_CPUS);
                  bool is_warmup = entry.warmup();

                  if (in_llc) {
                    entries_in_llc++;
                  } else {
                    entries_not_in_llc++;
                    if (is_warmup) {
                      warmup_not_in_llc++;
                    } else {
                      main_not_in_llc++;
                    }
                  }

                  if (is_warmup) {
                    warmup_entries++;
                  }
                }

                // Calculate percentages (occupied entries as denominator)
                uint64_t occupied = entries_in_llc + entries_not_in_llc;
                double false_share_pct = (occupied > 0) ? (100.0 * entries_not_in_llc / occupied) : 0.0;
                double warmup_incl_pct = (occupied > 0) ? (100.0 * warmup_not_in_llc / occupied) : 0.0;
                double main_only_pct = (occupied > 0) ? (100.0 * main_not_in_llc / occupied) : 0.0;
                double dir_occupancy_pct = (TABLE_ENTRY_COUNT > 0) ? (100.0 * occupied / TABLE_ENTRY_COUNT) : 0.0;

                fmt::print("[FALSE_SHARING] Ch:{} | FalseShare:{}/{}({:.2f}%) | Warmup_incl:{}/{}({:.2f}%) | Only_main:{}/{}({:.2f}%) | TotalDir:{} | "
                           "Occupied:{} | InLLC:{} | NotInLLC:{} | WarmupEntries:{} | Global_Sim_Cycle:{} | Dir_occupancy:{}/{}({:.2f}%)\n",
                           ch, entries_not_in_llc, occupied, false_share_pct, warmup_not_in_llc, occupied, warmup_incl_pct, main_not_in_llc, occupied,
                           main_only_pct, TABLE_ENTRY_COUNT, occupied, entries_in_llc, entries_not_in_llc, warmup_entries, global_sim_cycle, occupied,
                           TABLE_ENTRY_COUNT, dir_occupancy_pct);
              }
            }
#endif
            // ================================================================

            fmt::print("=============================================\n");
          }

          // // 0610

          // static bool eviction_on = false;
          // static uint64_t last_eviction_cycle = 0;

          // // [1] redirection 중단 상태 감지
          // if (global_valid == 0)
          //   eviction_on = true; // 계속 유지됨

          // // [2] eviction_on 상태에서 주기적으로 eviction 수행
          // if (eviction_on && (global_sim_cycle >= last_eviction_cycle + EVICTION_INTERVAL)) {
          //   bool any_evicted = false;

          //   // === Eviction Loop: select low-occupancy GFDs and evict until 80% occupancy ===

          //   // 1) Build a vector of (occupancy_rate, channel_id)
          //   std::vector<std::pair<double, int>> occ;
          //   occ.reserve(DRAM_CHANNELS);
          //   for (int i = 0; i < DRAM_CHANNELS; ++i) {
          //     double occupancy_rate = 100.0 * channel_tables[i].size() / TABLE_ENTRY_COUNT;
          //     occ.emplace_back(occupancy_rate, i);
          //   }

          //   // 2) Sort ascending by occupancy
          //   std::sort(occ.begin(), occ.end(), [](auto& a, auto& b) { return a.first < b.first; });

          //   // 3) Take the lower half of GFDs
          //   int half = DRAM_CHANNELS / 2;
          //   for (int idx = 0; idx < half; ++idx) {
          //     int gfd = occ[idx].second;
          //     auto& table = channel_tables[gfd];

          //     // Compute target size for 80% occupancy
          //     size_t target_size = static_cast<size_t>(TABLE_ENTRY_COUNT * REDIRECTION_EVICTION_PERCENT);
          //     fmt::print("[EVICTION] GFD {} start eviction (occupancy: {:.2f}%, target: {:.2f}%) at cycle {}\n", gfd, occ[idx].first, 80.0,
          //     global_sim_cycle);

          //     bool did_eviction = false;

          //     // 4) redirected 건 local entry건 LRU 순서대로 eviction.
          //     while (table.size() > target_size) {
          //       // Evict purely in LRU order: take the very first entry
          //       uint64_t entry = table.front();
          //       bool valid = (entry >> 8) & 0x1;
          //       if (!valid) {
          //         // 만약 invalid entry가 있을 경우 그냥 스킵
          //         table.erase(table.begin());
          //         continue;
          //       }
          //       // Extract tag and enqueue eviction
          //       uint64_t evicted_tag = entry >> 14;
          //       eviction_queue[gfd].push(EvictionMessage(evicted_tag, 0, /*cpu_mask=*/0, global_sim_cycle));
          //       // fmt::print("[EVICTION] GFD {} evicted LRU tag {:#x} at cycle {}\n", gfd, evicted_tag, global_sim_cycle);

          //       // Remove the LRU entry
          //       table.erase(table.begin());
          //       did_eviction = true;
          //     }

          //     // 5) If we evicted anything on this GFD, re-enable its redirection
          //     if (did_eviction) {
          //       tracking_table[gfd].target_gfd_valid = true;
          //       // fmt::print("[EVICTION] GFD {} redirection re-enabled after eviction\n", gfd);
          //       any_evicted = true;
          //     } else {
          //       // fmt::print("[EVICTION] GFD {} had no eviction candidates\n", gfd);
          //     }
          //   }

          //   // Summary print
          //   if (any_evicted) {
          //     // fmt::print("[EVICTION] Completed at cycle {} with evictions performed, global_valid will be restored\n", global_sim_cycle);
          //     global_valid = true;
          //     new_record_global_valid = true;
          //   } else {
          //     // fmt::print("[EVICTION] Completed at cycle {} without any evictions\n", global_sim_cycle);
          //   }

          //   last_eviction_cycle = global_sim_cycle;
          // }
          // /////// 0610 evictino policy end

          // 0613 easy hardware eviction

#if defined(REDIRECTION_MODE) || defined(REDIRECTION_WITH_BASELINE)

          static bool eviction_on = false;
          static uint64_t last_eviction_cycle = 0;

          if (global_valid == 0) {
            eviction_on = true; // eviction 키려면 이거 주석해제
            // eviction_on = false; // only redirection. no eviction
          }
          // [2] eviction_on 상태에서 주기적으로 eviction 수행
          if (eviction_on && (global_sim_cycle >= last_eviction_cycle + EVICTION_INTERVAL)) {
            bool any_evicted = false;

            // === Eviction Loop: select low-occupancy GFDs and evict until 80% occupancy ===

            // 1) Build a vector of (occupancy_rate, channel_id)
            std::vector<std::pair<double, int>> occ;
            occ.reserve(DRAM_CHANNELS);
            for (int i = 0; i < DRAM_CHANNELS; ++i) {
              double occupancy_rate = 100.0 * directory_logical_size(i) / TABLE_ENTRY_COUNT;
              occ.emplace_back(occupancy_rate, i);
            }

            // 2) Sort ascending by occupancy
            std::sort(occ.begin(), occ.end(), [](auto& a, auto& b) { return a.first < b.first; });

            // 3) Take the lower half of GFDs
            int half = DRAM_CHANNELS / 2;
            for (int idx = 0; idx < half; ++idx) {
              int gfd = occ[idx].second;
              auto& table = channel_tables[gfd];

              // Compute target size for 80% occupancy
              size_t target_size = static_cast<size_t>(TABLE_ENTRY_COUNT * REDIRECTION_EVICTION_PERCENT);
              fmt::print("[EVICTION] GFD {} start eviction (occupancy: {:.2f}%, target: {:.2f}%) at cycle {}\n", gfd, occ[idx].first, 80.0, global_sim_cycle);

              bool did_eviction = false;

#ifdef FSCALE_DIRECTORY_SCALING
              while (global_directory_dummy_entries[gfd] > 0 && directory_logical_size(gfd) > target_size) {
                --global_directory_dummy_entries[gfd];
                ++global_dummy_periodic_evictions;
                did_eviction = true;
              }
#endif

              // [NEW] Try eviction in increasing order of access_bits
              for (int access_threshold = 0; access_threshold <= 7 && directory_logical_size(gfd) > target_size; ++access_threshold) {
                auto it = table.begin();
                while (it != table.end() && directory_logical_size(gfd) > target_size) {
                  // ========== [REFACTORING] Eviction loop - DirectoryEntry ==========
                  // [기존 방식 - 주석처리] Bit manipulation
                  // uint64_t entry = *it;
                  // bool valid = (entry >> 8) & 0x1;
                  // uint64_t access_bits = (entry >> 11) & 0x7;

                  // [새로운 방식] DirectoryEntry 메서드 사용
                  const DirectoryEntry& entry = *it;
                  bool valid = entry.valid();
                  uint64_t access_bits = entry.access_bits();
                  // ==================================================================

                  if (!valid) {
                    ++it; // Skip invalid entry
                    continue;
                  }

                  if (access_bits == access_threshold) {
                    uint64_t evicted_tag = entry.tag();
                    eviction_queue[gfd].push(EvictionMessage(evicted_tag, 0, /*cpu_mask=*/0, global_sim_cycle));
                    // fmt::print("[EVICTION] GFD {} evicted tag {:#x} (access_bits: {}) at cycle {}\n",
                    //  gfd, evicted_tag, access_bits, global_sim_cycle);
                    it = table.erase(it);
                    did_eviction = true;
                  } else {
                    ++it;
                  }
                }
              }

              // 5) If we evicted anything on this GFD, re-enable its redirection
              if (did_eviction) {
                tracking_table[gfd].target_gfd_valid = true;
                any_evicted = true;
              }
            }
            // Summary print
            if (any_evicted) {
              // fmt::print("[EVICTION] Completed at cycle {} with evictions performed, global_valid will be restored\n", global_sim_cycle);
              global_valid = true;
              new_record_global_valid = true;
            } else {
              // fmt::print("[EVICTION] Completed at cycle {} without any evictions\n", global_sim_cycle);
            }

            last_eviction_cycle = global_sim_cycle;
            // ========== [REFACTORING] Access bits 초기화 - DirectoryEntry ==========
            for (int i = 0; i < DRAM_CHANNELS; ++i) {
              for (auto& entry : channel_tables[i]) {
                // [기존 방식 - 주석처리] Bit manipulation
                // bool valid = (entry >> 8) & 0x1;
                // if (!valid) continue;
                // entry &= ~(0x7ULL << 11);

                // [새로운 방식] DirectoryEntry 메서드 사용
                if (!entry.valid())
                  continue;

                // access bits만 000으로 초기화
                entry.set_access_bits(0);
                // ====================================================================
                // if(access_bits > 2){
                // fmt::print("[ACCESS_RESET] GFD {} | Tag: {:#x} | Access bits: {} → 0 at cycle {}\n", i, entry>>14, access_bits, global_sim_cycle);
                // }
              }
            }
          }

          // 0613 hardware eviction
#endif
        }

        if (iter_next_process->row_buffer_hit) {
          if (channel.write_mode) {
            ++channel.sim_stats.WQ_ROW_BUFFER_HIT;
          } else {
            auto req_type = iter_next_process->pkt->value().type;
            ++channel.sim_stats.RQ_ROW_BUFFER_HIT;
            if (req_type == access_type::LOAD)
              ++channel.sim_stats.RQ_RD_ROW_BUFFER_HIT;
            else if (req_type == access_type::RFO)
              ++channel.sim_stats.RQ_WR_ROW_BUFFER_HIT;
          }
        } else if (channel.write_mode) {
          ++channel.sim_stats.WQ_ROW_BUFFER_MISS;
        } else {
          auto req_type = iter_next_process->pkt->value().type;
          ++channel.sim_stats.RQ_ROW_BUFFER_MISS;
          if (req_type == access_type::LOAD)
            ++channel.sim_stats.RQ_RD_ROW_BUFFER_MISS;
          else if (req_type == access_type::RFO)
            ++channel.sim_stats.RQ_WR_ROW_BUFFER_MISS;
        }

        ++progress;
      } else {
        // Bus is congested
        if (channel.active_request != std::end(channel.bank_request))
          channel.sim_stats.dbus_cycle_congested += (channel.active_request->event_cycle - current_cycle);
        else
          channel.sim_stats.dbus_cycle_congested += (channel.dbus_cycle_available - current_cycle);
        ++channel.sim_stats.dbus_count_congested;
      }
    }

    // Look for queued packets that have not been scheduled
    auto next_schedule = [](const auto& lhs, const auto& rhs) {
      return !(rhs.has_value() && !rhs.value().scheduled) || ((lhs.has_value() && !lhs.value().scheduled) && lhs.value().event_cycle < rhs.value().event_cycle);
    };
    DRAM_CHANNEL::queue_type::iterator iter_next_schedule;
    if (channel.write_mode)
      iter_next_schedule = std::min_element(std::begin(channel.WQ), std::end(channel.WQ), next_schedule);
    else
      iter_next_schedule = std::min_element(std::begin(channel.RQ), std::end(channel.RQ), next_schedule);

    if (iter_next_schedule->has_value() && iter_next_schedule->value().event_cycle <= current_cycle) {

      // fmt::print("[DEBUG] DRAM Request Scheduled | Address: {:#x} | event_cycle: {}, Cycle: {}\n",
      // iter_next_schedule->value().address, iter_next_schedule->value().event_cycle, current_cycle);

      auto op_rank = dram_get_rank(iter_next_schedule->value().address);
      auto op_bank = dram_get_bank(iter_next_schedule->value().address);
      auto op_row = dram_get_row(iter_next_schedule->value().address);

      auto op_idx = op_rank * DRAM_BANKS + op_bank;

      // fmt::print(
      //     "[DEBUG] Scheduling DRAM Request | Address: {:#x} | Rank: {} | Bank: {} | Row: {} | Bank Index: {} | Valid: {}  | event_cycle: {}, Cycle: {}\n",
      //     iter_next_schedule->value().address, op_rank, op_bank, op_row, op_idx, channel.bank_request[op_idx].valid,
      //     iter_next_schedule->value().event_cycle, current_cycle);

      if (!channel.bank_request[op_idx].valid) {
        bool row_buffer_hit = (channel.bank_request[op_idx].open_row == op_row);

        // fmt::print("[DEBUG] Assigning Request to Bank | PA: {:#x} | Rank: {} | Bank: {} | Row: {} | Bank Index: {} | Row Buffer Hit: {} | Event Cycle: {} |
        // "
        //            "Current Cycle: {}\n",
        //            iter_next_schedule->value().address,                      // 요청된 물리 주소
        //            op_rank,                                                  // DRAM Rank
        //            op_bank,                                                  // DRAM Bank
        //            op_row,                                                   // DRAM Row
        //            op_idx,                                                   // Bank Index
        //            row_buffer_hit,                                           // Row buffer hit 여부
        //            current_cycle + tCAS + (row_buffer_hit ? 0 : tRP + tRCD), // 완료 예상 사이클
        //            current_cycle                                             // 현재 시뮬레이션 사이클
        // );

        channel.bank_request[op_idx] = {true, row_buffer_hit, false, op_row, current_cycle + tCAS + (row_buffer_hit ? 0 : tRP + tRCD), iter_next_schedule};

        iter_next_schedule->value().scheduled = true;
        iter_next_schedule->value().event_cycle = std::numeric_limits<uint64_t>::max();

        ++progress;
      }
    }
    // else{
    //   fmt::print("[WARNING] No DRAM request scheduled | Cycle: {} | iter_next_schedule Event Cycle: {}\n",
    //     current_cycle, iter_next_schedule->value().event_cycle);
    // }
  }

  return progress;
}

void MEMORY_CONTROLLER::initialize()
{
  long long int dram_size = DRAM_CHANNELS * DRAM_RANKS * DRAM_BANKS * DRAM_ROWS * DRAM_COLUMNS * BLOCK_SIZE / 1024 / 1024; // in MiB
  fmt::print("Off-chip DRAM Size: ");
  if (dram_size > 1024)
    fmt::print("{} GiB", dram_size / 1024);
  else
    fmt::print("{} MiB", dram_size);
  fmt::print(" Channels: {} Width: {}-bit Data Race: {} MT/s\n", DRAM_CHANNELS, 8 * DRAM_CHANNEL_WIDTH, DRAM_IO_FREQ);
}

void MEMORY_CONTROLLER::begin_phase()
{
  std::size_t chan_idx = 0;

  for (auto& chan : channels) {

    DRAM_CHANNEL::stats_type new_stats;
    new_stats.name = "Channel " + std::to_string(chan_idx++);
    chan.sim_stats = new_stats;
  }

  for (auto ul : queues) {
    channel_type::stats_type ul_new_roi_stats, ul_new_sim_stats;
    ul->roi_stats = ul_new_roi_stats;
    ul->sim_stats = ul_new_sim_stats;
  }
}

void MEMORY_CONTROLLER::end_phase(unsigned)
{
  for (auto& chan : channels) {
    chan.roi_stats = chan.sim_stats;
  }

#ifdef REDIRECTION_WITH_BASELINE
  uint64_t redir_total = redir_base_stats.redirect_hits + redir_base_stats.redirect_inserts + redir_base_stats.redirect_recoveries;
  fmt::print("[RWB_FINAL] rec_hit={} rec_miss={} redir_total={} (hit:{} insert:{} recover:{}) remote_penalty={} flush={} flush_evicted={} target_full={} gvalid_skip={}\n",
             redir_base_stats.record_hits, redir_base_stats.record_misses, redir_total, redir_base_stats.redirect_hits,
             redir_base_stats.redirect_inserts, redir_base_stats.redirect_recoveries, redir_base_stats.remote_penalties,
             redir_base_stats.flush_events, redir_base_stats.flush_evictions, redir_base_stats.target_full_events,
             redir_base_stats.global_invalid_skips);
#endif
}

void DRAM_CHANNEL::check_collision()
{
  for (auto wq_it = std::begin(WQ); wq_it != std::end(WQ); ++wq_it) {
    if (wq_it->has_value() && !wq_it->value().forward_checked) {
      auto checker = [addr = wq_it->value().address, offset = LOG2_BLOCK_SIZE](const auto& pkt) {
        return pkt.has_value() && (pkt->address >> offset) == (addr >> offset);
      };
      if (auto found = std::find_if(std::begin(WQ), wq_it, checker); found != wq_it) { // Forward check
        wq_it->reset();
      } else if (found = std::find_if(std::next(wq_it), std::end(WQ), checker); found != std::end(WQ)) { // Backward check
        wq_it->reset();
      } else {
        wq_it->value().forward_checked = true;
      }
    }
  }

  for (auto rq_it = std::begin(RQ); rq_it != std::end(RQ); ++rq_it) {
    if (rq_it->has_value() && !rq_it->value().forward_checked) {
      auto checker = [addr = rq_it->value().address, offset = LOG2_BLOCK_SIZE](const auto& pkt) {
        return pkt.has_value() && (pkt->address >> offset) == (addr >> offset);
      };
      if (auto wq_it = std::find_if(std::begin(WQ), std::end(WQ), checker); wq_it != std::end(WQ)) {
        response_type response{rq_it->value().address, rq_it->value().v_address, rq_it->value().data, rq_it->value().pf_metadata,
                               rq_it->value().instr_depend_on_me};
        response.data = wq_it->value().data;
        for (auto ret : rq_it->value().to_return)
          ret->push_back(response);

        rq_it->reset();
      } else if (auto found = std::find_if(std::begin(RQ), rq_it, checker); found != rq_it) {
        auto instr_copy = std::move(found->value().instr_depend_on_me);
        auto ret_copy = std::move(found->value().to_return);

        std::set_union(std::begin(instr_copy), std::end(instr_copy), std::begin(rq_it->value().instr_depend_on_me), std::end(rq_it->value().instr_depend_on_me),
                       std::back_inserter(found->value().instr_depend_on_me), ooo_model_instr::program_order);
        std::set_union(std::begin(ret_copy), std::end(ret_copy), std::begin(rq_it->value().to_return), std::end(rq_it->value().to_return),
                       std::back_inserter(found->value().to_return));

        rq_it->reset();
      } else if (found = std::find_if(std::next(rq_it), std::end(RQ), checker); found != std::end(RQ)) {
        auto instr_copy = std::move(found->value().instr_depend_on_me);
        auto ret_copy = std::move(found->value().to_return);

        std::set_union(std::begin(instr_copy), std::end(instr_copy), std::begin(rq_it->value().instr_depend_on_me), std::end(rq_it->value().instr_depend_on_me),
                       std::back_inserter(found->value().instr_depend_on_me), ooo_model_instr::program_order);
        std::set_union(std::begin(ret_copy), std::end(ret_copy), std::begin(rq_it->value().to_return), std::end(rq_it->value().to_return),
                       std::back_inserter(found->value().to_return));

        rq_it->reset();
      } else {
        rq_it->value().forward_checked = true;
      }
    }
  }
}

DRAM_CHANNEL::request_type::request_type(typename champsim::channel::request_type req)
    : pf_metadata(req.pf_metadata), address(req.address), v_address(req.address), data(req.data), instr_depend_on_me(req.instr_depend_on_me),
      virtual_address(req.v_address), cpu(req.cpu), type(req.type)
{
  asid[0] = req.asid[0];
  asid[1] = req.asid[1];
}

/*
 * | row address | rank index | column address | bank index | channel | block
 * offset |
 */

// uint32_t MEMORY_CONTROLLER::dram_get_channel(uint64_t address)
// {

//   // int shift = LOG2_BLOCK_SIZE; // 64 byte interleave
//   int shift = 12; // 4KB interleave. CXL spec
//   // int shift = 10; // 1KB interleave. CXL spec
//   // // fmt::print("channel : {}, lg2(dram_channel) : {}, DRAM_CHANNEL: {}\n",(address >> shift) &
//   // champsim::bitmask(champsim::lg2(DRAM_CHANNELS)),champsim::lg2(DRAM_CHANNELS), DRAM_CHANNELS );
//   // //5로 설정해도 4개로 인식이 됨.
//   return (address >> shift) & champsim::bitmask(champsim::lg2(DRAM_CHANNELS));
//       // return (address >> shift) % DRAM_CHANNELS;  // ✅ MOD 연산을 사용하여 2의 거듭제곱이 아닌 경우도 지원

//   // int shift = 12;
//   // uint64_t shifted = (address >> shift);
//   // int intlv = shifted & 0x3;
//   // return intlv;
// }

// baseline 250421
//  uint32_t MEMORY_CONTROLLER::dram_get_channel(uint64_t address)
//  {
//    // 설정값
//    constexpr uint64_t SEGMENT_SIZE = 64ULL * (1ULL << 30); // 64GB (오버플로우 방지)
//    constexpr int FAST_DEPTH = 256;                         // FAST 엔트리 개수
//    // constexpr int GRANULARITY = 4 * (1 << 10);              // 4KB
//    //constexpr int GRANULARITY = 14; // 16KB
//    constexpr int GRANULARITY = 12; // 4KB
//    // constexpr int GRANULARITY = 8;              // 128B
//    // constexpr int INTLV = champsim::lg2(DRAM_CHANNELS);                                // 4-way interleaving (1:0) → log2(4) = 2
//    // constexpr int INTLV = 2; // 4-way interleaving (1:0) → log2(4) = 2
//    constexpr int INTLV = 4; // 16-way interleaving (1:0) → log2(4) = 2

//   // Y, X 계산
//   constexpr int Y = static_cast<int>(std::log2(SEGMENT_SIZE));
//   constexpr int X = Y + static_cast<int>(std::log2(FAST_DEPTH)) - 1;

//   // FAST 인덱스 계산 (HPA[43:36])
//   uint32_t IX1 = (address >> Y) & ((1 << (X - Y + 1)) - 1);

//   // Interleaving Mask 설정
//   uint32_t intlv_mask = (1 << INTLV) - 1;

//   // Interleaving Way 계산
//   uint32_t way = (address >> (GRANULARITY)) & intlv_mask;

//   // int temp_interleave = (IX1 + way) % DRAM_CHANNELS;
//   int temp_interleave = way;

//   // 결과 출력
//   // fmt::print("FAST Address: {:#x}: HPA[{}:{}], FAST Entry Index (IX1): {}, Interleaving Way: {}, temp_interleave: {} \n",address, X, Y, IX1, way ,
//   // temp_interleave);

//   return temp_interleave; // 필요에 따라 return 값 변경 가능
//   // return address & ((1 << 4) - 1);
// }

// // for dram_channel 이거 interleave 너무 잘 됨.
// uint32_t MEMORY_CONTROLLER::dram_get_channel(uint64_t address)
// {
//   // constexpr int GRANULARITY = 4 * (1 << 10);              // 4KB
//   constexpr int GRANULARITY = 12; // 4KB
//   // constexpr int GRANULARITY = 8;              // 128B
//   uint32_t channel = (address >> GRANULARITY) % DRAM_CHANNELS;

//   return channel;

// }

uint32_t MEMORY_CONTROLLER::dram_get_bank(uint64_t address)
{
  int shift = champsim::lg2(DRAM_CHANNELS) + LOG2_BLOCK_SIZE;
  return (address >> shift) & champsim::bitmask(champsim::lg2(DRAM_BANKS));
}

uint32_t MEMORY_CONTROLLER::dram_get_column(uint64_t address)
{
  int shift = champsim::lg2(DRAM_BANKS) + champsim::lg2(DRAM_CHANNELS) + LOG2_BLOCK_SIZE;
  return (address >> shift) & champsim::bitmask(champsim::lg2(DRAM_COLUMNS));
}

uint32_t MEMORY_CONTROLLER::dram_get_rank(uint64_t address)
{
  int shift = champsim::lg2(DRAM_BANKS) + champsim::lg2(DRAM_COLUMNS) + champsim::lg2(DRAM_CHANNELS) + LOG2_BLOCK_SIZE;
  return (address >> shift) & champsim::bitmask(champsim::lg2(DRAM_RANKS));
}

uint32_t MEMORY_CONTROLLER::dram_get_row(uint64_t address)
{
  int shift = champsim::lg2(DRAM_RANKS) + champsim::lg2(DRAM_BANKS) + champsim::lg2(DRAM_COLUMNS) + champsim::lg2(DRAM_CHANNELS) + LOG2_BLOCK_SIZE;
  return (address >> shift) & champsim::bitmask(champsim::lg2(DRAM_ROWS));
}

std::size_t MEMORY_CONTROLLER::size() const { return DRAM_CHANNELS * DRAM_RANKS * DRAM_BANKS * DRAM_ROWS * DRAM_COLUMNS * BLOCK_SIZE; }

// LCOV_EXCL_START Exclude the following function from LCOV
void MEMORY_CONTROLLER::print_deadlock()
{
  int j = 0;
  for (auto& chan : channels) {
    fmt::print("DRAM Channel {} is deadlock!\n", j++);
    chan.print_deadlock();
  }
}

// void DRAM_CHANNEL::print_deadlock()
// {
//   std::string_view q_writer{"instr_id: {} address: {:#x} v_addr: {:#x} type: {} translated: {}"};
//   auto q_entry_pack = [](const auto& entry) {
//     return std::tuple{entry->address, entry->v_address};
//   };

//   champsim::range_print_deadlock(RQ, "RQ", q_writer, q_entry_pack);
//   champsim::range_print_deadlock(WQ, "WQ", q_writer, q_entry_pack);
// }

void DRAM_CHANNEL::print_deadlock()
{
  std::string_view q_writer{"address: {:#x} v_addr: {:#x} "};
  auto q_entry_pack = [](const auto& entry) {
    return std::tuple{entry->address, entry->v_address};
  };

  champsim::range_print_deadlock(RQ, "RQ", q_writer, q_entry_pack);
  champsim::range_print_deadlock(WQ, "WQ", q_writer, q_entry_pack);
}

// LCOV_EXCL_STOP

// ========== [FALSE SHARING ANALYSIS] LLC Entry Check Implementation ==========
#include "cache.h"

// Global storage for LLC pointers (initialized in champsim.cc or environment setup)
std::vector<CACHE*> g_llc_caches;

#ifdef MSHR_PRESSURE_DEBUG
// Global storage for L1I/L1D/L2C pointers (for MSHR pressure debugging)
std::vector<CACHE*> g_l1i_caches;
std::vector<CACHE*> g_l1d_caches;
std::vector<CACHE*> g_l2c_caches;
#endif

std::vector<CACHE*> get_all_llc_caches() { return g_llc_caches; }

// Check if a directory tag exists in any LLC
bool check_entry_in_llc(uint64_t tag, uint32_t num_cpus)
{
  // Calculate number of LLCs based on NUM_CPUS
  // Typically: NUM_CPUS/2 LLCs (e.g., 6 CPUs -> 3 LLCs, 8 CPUs -> 4 LLCs)
  uint32_t num_llcs = (num_cpus + 1) / 2;

  // Get LLC caches
  auto llc_caches = get_all_llc_caches();

  if (llc_caches.empty()) {
    // LLC not initialized yet, return false
    return false;
  }

  // Convert directory tag to full address (tag is already divided by 64)
  uint64_t address = tag * 64;

  // Check each LLC
  for (uint32_t llc_idx = 0; llc_idx < num_llcs && llc_idx < llc_caches.size(); ++llc_idx) {
    CACHE* llc = llc_caches[llc_idx];
    if (!llc)
      continue;

    // Use the public has_entry() method
    if (llc->has_entry(address)) {
      return true;
    }
  }

  // Not found in any LLC
  return false;
}
// =============================================================================
