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

#include "champsim.h"
#include "champsim_constants.h"
#include "channel.h"
#include "deadlock.h"
#include "instruction.h"
#include "ooo_cpu.h"
#include "switch.h"
#include "util/span.h"
#include <fmt/core.h>
#ifdef SWITCH_DRAMSIM_MODE
#include "dramsim3_wrapper.hpp"
#endif

// GLOBAL DIRECTORY: Definition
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

std::string extract_benchmark_name()
{
  extern char** argv_global;
  extern int argc_global;

  if (argc_global > 1) {
    std::string trace_path = argv_global[1];
    size_t last_slash = trace_path.find_last_of("/\\");
    std::string filename = (last_slash != std::string::npos) ? trace_path.substr(last_slash + 1) : trace_path;

    size_t underscore_pos = filename.find("_thread_pa_included");
    if (underscore_pos != std::string::npos) {
      return filename.substr(0, underscore_pos);
    }

    size_t dot_pos = filename.find_last_of(".");
    if (dot_pos != std::string::npos) {
      return filename.substr(0, dot_pos);
    }

    return filename;
  }

  return "unknown";
}

#include <tuple>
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

extern std::vector<uint64_t> g_cpu_instr_count;
extern uint64_t global_sim_cycle;
extern uint64_t switch_access_count;
extern uint64_t global_num_retired;
extern uint64_t global_remote_penalty_count;
extern uint64_t total_dram_access;

static bool global_valid = true;
static bool new_record_global_valid = true;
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

uint64_t cycles(double time, int io_freq)
{
  std::fesetround(FE_UPWARD);
  auto result = std::lrint(time * io_freq);
  return result < 0 ? 0 : static_cast<uint64_t>(result);
}

// The DRAMSim3 callback uses the active memory controller.
static MEMORY_CONTROLLER* g_memory_controller = nullptr;

constexpr double DRAMSIM_FREQ_GHZ = 2.4;
constexpr double HOST_FREQ_GHZ = 3.6;
constexpr double BASE_FREQ_GHZ = 2.4;
constexpr uint64_t BASE_READ_LATENCY = 340;

void set_dramsim_finished_for_address(uint64_t address)
{
  if (g_memory_controller == nullptr) {
    fmt::print("[WARNING] Memory controller not available for address: 0x{:x}\n", address);
    return;
  }

  for (auto& channel : g_memory_controller->channels) {
    for (auto& bank_req : channel.bank_request) {
      if (bank_req.valid && bank_req.pkt->has_value() && bank_req.pkt->value().address == address && !bank_req.dramsim_finished) {
        bank_req.dramsim_finished = true;

        uint64_t dramsim3_latency = global_sim_cycle - bank_req.pkt->value().sent_global_sim_cycle;

        // Scale the reference read latency to the configured clock frequency.
        uint64_t read_latency = static_cast<uint64_t>(BASE_READ_LATENCY * (DRAMSIM_FREQ_GHZ / BASE_FREQ_GHZ));

        uint64_t capacity_penalty = 0;

        // Apply enough capacity penalties to match the configured fraction of accesses.

        uint64_t total_latency = dramsim3_latency + read_latency + capacity_penalty;
        bank_req.event_cycle += total_latency;

        // | current_cycle: {}\n",
        //  g_memory_controller->current_cycle);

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
  // Initialize the shared DRAMSim3 instance once.
  static bool dramsim3_initialized = false;
  static DRAMSim3_DRAM* shared_dramsim3_instance = nullptr;

  if (!dramsim3_initialized) {
    try {
      std::string benchmark_name = "default";
      if (const char* env_name = std::getenv("BENCHMARK_NAME")) {
        benchmark_name = env_name;
      } else {
        std::ifstream cmdline("/proc/self/cmdline");
        std::string args;
        if (cmdline.is_open()) {
          std::getline(cmdline, args, '\0');
          std::getline(cmdline, args, '\0');
          if (!args.empty()) {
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

      std::string config_path = "dramsim3_ini/DDR5_128GB_16ch_4800222.ini";

      std::ifstream config_test(config_path);
      if (!config_test.good()) {
        fmt::print("[WARNING] Config file {} not found, using embedded default config\n", config_path);
        // Generate a temporary default configuration when no file is available.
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

      std::string output_dir = ".";

      struct stat stat_buf;
      if (fstat(STDOUT_FILENO, &stat_buf) == 0 && S_ISREG(stat_buf.st_mode)) {
        // Resolve the output file through /proc/self/fd/1 when stdout is redirected.
        char link_path[256];
        ssize_t len = readlink("/proc/self/fd/1", link_path, sizeof(link_path) - 1);
        if (len > 0) {
          link_path[len] = '\0';
          std::string stdout_path(link_path);

          size_t last_slash = stdout_path.find_last_of("/");
          if (last_slash != std::string::npos) {
            output_dir = stdout_path.substr(0, last_slash);
            fmt::print("[DRAMSim3] Detected stdout redirection to: {}, using output_dir: {}\n", stdout_path, output_dir);
          }
        }
      }

      // An explicit output directory takes precedence over the detected path.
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

  g_memory_controller = this;
}

MEMORY_CONTROLLER::~MEMORY_CONTROLLER()
{
  if (g_memory_controller == this) {
    g_memory_controller = nullptr;
  }

#ifdef SWITCH_DRAMSIM_MODE
  // The shared DRAMSim3 instance is destroyed at process exit.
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
  // Advance the DRAMSim3 clock to run completion callbacks.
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

  initiate_requests();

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

          if (channel_id < DRAM_CHANNELS) {
            // tag (cacheline 64 B >> 64 -> /64)
            uint64_t entry_address = entry->address;

            uint64_t tag = entry->address / 64;
            uint64_t state = (entry->type == access_type::RFO) ? MESI_M : MESI_S;
            uint32_t request_cpu = entry->cpu;
            uint32_t access_bits = 0;

            uint64_t cpu_mask = 0;
            cpu_mask |= (1ULL << request_cpu);
            uint32_t valid_bit = 1;

            uint64_t packed_entry = (tag << 14) | (access_bits << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;

            auto& table = channel_tables[channel_id];
            // table lookup. tag matching
            auto it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });
            access_type request_type = entry->type;

            access_count[channel_id]++;

#ifdef SWITCH_MODE
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++;

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              uint64_t new_entry = packed_entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

#ifdef SWITCH_DRAMSIM_MODE
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++;

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              uint64_t new_entry = packed_entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

            // Warmup RQ Directory Hit/Miss
            if (it != table.end()) {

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
              miss_count[channel_id]++;

              // A full directory can evict entries during warmup.
              if (table.size() >= TABLE_ENTRY_COUNT) {
#ifdef SCENARIO_PROFILE
                warmup_scenario_d_event_count++;
#endif
                auto victim_it = std::find_if(table.begin(), table.end(), [](const DirectoryEntry& e) { return e.valid(); });
                if (victim_it != table.end()) {
#ifdef SCENARIO_PROFILE
                  warmup_scenario_d_cumulative_sharers += static_cast<uint64_t>(__builtin_popcountll(victim_it->cpu_mask()));
#endif
                  table.erase(victim_it);
                }
              }

              uint8_t warmup_state = (request_type == access_type::RFO) ? MESI_M : MESI_S;
              DirectoryEntry warmup_entry(tag, warmup_state, cpu_mask);
              warmup_entry.set_access_bits(0);
              warmup_entry.set_warmup(true);
              table.push_back(warmup_entry);
            }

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

          if (channel_id < DRAM_CHANNELS) {
            uint64_t entry_address = entry->address;

            uint64_t tag = entry->address / 64;
            uint64_t state = 0;
            uint32_t request_cpu = entry->cpu;

            uint64_t cpu_mask = 0;
            cpu_mask |= (1ULL << request_cpu);
            uint32_t valid_bit = 1;
            uint32_t access_bits = 0;

            uint64_t entry = (tag << 14) | (access_bits << 11) | (state << 9) | (valid_bit << 8) | cpu_mask;

            auto& table = channel_tables[channel_id];
            // table lookup. tag matching
            auto it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == tag; });

            access_count[channel_id]++;

#ifdef SWITCH_MODE
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++;

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              uint64_t new_entry = entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

#ifdef SWITCH_DRAMSIM_MODE
            auto& switch_table = unified_switch_table;
            auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

            switch_access_count++;

            if (switch_it != switch_table.end()) {
              // Directory Hit
              uint64_t old_entry = *switch_it;
              uint64_t access_bits = (old_entry >> 11) & 0x7;
              access_bits = std::min(access_bits + 1, 7UL);

              uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11);
              new_entry |= cpu_mask;

              switch_table.erase(switch_it);
              switch_table.push_back(new_entry);
            } else {
              // Directory Miss
              switch_miss_count++;

              if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
                auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                  return ((e >> 8) & 0x1); // valid_bit == 1
                });

                if (victim_it != switch_table.end()) {
                  switch_table.erase(victim_it);
                }
              }

              uint64_t new_entry = entry & ~(0x7ULL << 11);
              new_entry |= (1ULL << 11); // access_bits = 001
              switch_table.push_back(new_entry);
            }
#endif

            // Warmup WQ Directory Hit/Miss
            // Warmup writebacks bypass directory allocation.

          }

          ++progress;
        }
        entry.reset();
      }

      static uint64_t last_debug_cycle = 0;

      if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
        last_debug_cycle = global_sim_cycle;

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
        double switch_miss_rate = (switch_access_count > 0) ? (100.0 * switch_miss_count / switch_access_count) : 0.0;
        double switch_occupancy_rate = (100.0 * unified_switch_table.size() / SWITCH_DIRECTORY_SIZE);

        fmt::print("SWITCH Unified Directory | Access: {} | Miss: {} | Miss Rate: {:.2f}% | Occupancy: {:.2f}% | Size: {}/{}\n", switch_access_count,
                   switch_miss_count, switch_miss_rate, switch_occupancy_rate, unified_switch_table.size(), SWITCH_DIRECTORY_SIZE);
#endif

#ifdef SWITCH_DRAMSIM_MODE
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

          double miss_rate = (access_count[i] > 0) ? (100.0 * miss_count[i] / access_count[i]) : 0.0;
          double occupancy_rate = (100.0 * channel_tables[i].size() / TABLE_ENTRY_COUNT);
          occupancy_vec[i] = occupancy_rate;

          fmt::print("Channel {} | Acc_Miss Rate: {:.2f}% | Acc_Occupancy: {:.2f}% | WarmupReq: RQ_RD={} RQ_WR={} WQ={} | Skip Row Buff. Warmup\n", i,
                     miss_rate, occupancy_rate, warmup_rq_rd, warmup_rq_wr, warmup_wq);
        }
        fmt::print("=============================================\n");
      }
    }

    channel.check_collision();

#ifdef SWITCH_DRAMSIM_MODE
    // Finish request - DRAMSim3 mode
    if (channel.active_request != std::end(channel.bank_request) && channel.active_request->dramsim_finished) {
      if (channel.active_request->event_cycle <= current_cycle) {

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

      if (channel.active_request == std::end(channel.bank_request) && channel.dbus_cycle_available <= current_cycle) {
        // Bus is available
        // Put this request on the data bus
        channel.active_request = iter_next_process;
        channel.active_request->event_cycle = current_cycle + DRAM_DBUS_RETURN_TIME;

        // Preserve the request's first scheduled event cycle.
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

        if (channel_id < DRAM_CHANNELS) {
          uint64_t tag = iter_next_process->pkt->value().address / 64;
          uint32_t request_cpu = iter_next_process->pkt->value().cpu;

          // - state: MESI_M (Modified) for WRITE/RFO, MESI_S (Shared) for LOAD
          uint64_t cpu_mask = (1ULL << request_cpu);

          // Start RFO entries in Modified state and load entries in Shared state.
          access_type request_type = iter_next_process->pkt->value().type;

#ifdef MIX_TRACE_CLASSIFY_DEBUG
          if (!warmup) {
            const uint64_t req_addr = iter_next_process->pkt->value().address;
            const bool is_noncoh_n = (req_addr >= MIX_TRACE_NONCOH_ADDR_START && req_addr <= MIX_TRACE_NONCOH_ADDR_END);
            // this assumes directory is full.
            channel.active_request->event_cycle += is_noncoh_n ? MIX_TRACE_N_DRAM_PENALTY : MIX_TRACE_C_DRAM_PENALTY;
          }
#endif

          uint8_t initial_state = (request_type == access_type::RFO) ? MESI_M : MESI_S;
          DirectoryEntry class_entry(tag, initial_state, cpu_mask);

          // WARMUP BIT: Set warmup flag if in warmup phase
          if (warmup) {
            class_entry.set_warmup(true);
          }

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

          //   channel_id, iter_next_process->pkt->value().address, tag, request_cpu, current_cycle, global_sim_cycle);

          access_count[channel_id]++;

#ifdef SDM

          iter_next_process->event_cycle += ROUND_TRIP_PENALTY;

#endif

#ifdef SWITCH_MODE
          auto& switch_table = unified_switch_table;
          auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

          switch_access_count++;

          // Directory Hit
          if (switch_it != switch_table.end()) {
            uint64_t old_entry = *switch_it;
            uint64_t access_bits = (old_entry >> 11) & 0x7;
            access_bits = std::min(access_bits + 1, 7UL);

            uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11); // access_bits update
            new_entry |= cpu_mask;

            switch_table.erase(switch_it);
            switch_table.push_back(new_entry);

          } else {
            switch_miss_count++;

            if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {
              auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                return ((e >> 8) & 0x1); // valid_bit == 1
              });

              if (victim_it != switch_table.end()) {
                uint64_t evicted_entry = *victim_it;
                uint64_t evicted_tag = evicted_entry >> 14;

                switch_table.erase(victim_it);

                iter_next_process->event_cycle += SWITCH_MODE_ROUND_TRIP_PENALTY;

              }
            }

            uint64_t new_entry = entry & ~(0x7ULL << 11);
            new_entry |= (1ULL << 11);                    // access_bits = 001
            switch_table.push_back(new_entry);

          }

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
          auto& switch_table = unified_switch_table;
          auto switch_it = std::find_if(switch_table.begin(), switch_table.end(), [&](uint64_t e) { return (e >> 14) == tag; });

          switch_access_count++;

          // Directory Hit
          if (switch_it != switch_table.end()) {
            uint64_t old_entry = *switch_it;
            uint64_t access_bits = (old_entry >> 11) & 0x7;
            access_bits = std::min(access_bits + 1, 7UL);

            uint64_t new_entry = (old_entry & ~(0x7ULL << 11)) | (access_bits << 11); // access_bits update
            new_entry |= cpu_mask;

            switch_table.erase(switch_it);
            switch_table.push_back(new_entry);

            // A directory hit can complete without a DRAMSim3 request.
            iter_next_process->dramsim_finished = true;

          } else {
            switch_miss_count++;

            // Send directory misses to DRAMSim3.

            if (switch_table.size() >= SWITCH_DIRECTORY_SIZE) {

              static uint64_t penalty_counter = 0;
              penalty_counter++;

              uint64_t cycle_in_100 = penalty_counter % 100;
              bool apply_penalty = false;

              if (cycle_in_100 < DRAM_CAPACITY_MISS_MISSRATE) {
                apply_penalty = true;
                iter_next_process->event_cycle += SWITCH_ROUND_TRIP_PENALTY;
              }

              if (dramsim3_instance != nullptr) {
                iter_next_process->pkt->value().sent_global_sim_cycle = global_sim_cycle;
                iter_next_process->pkt->value().sent_current_cycle = current_cycle;
                uint64_t addr = iter_next_process->pkt->value().address;
                if (addr == 0) {
                } else {
                  try {

                    bool success_write_through_and_read_fill_sram = dramsim3_instance->add_request(addr, true);
                    //            current_cycle);

                  } catch (const std::exception& e) {
                    fmt::print("[ERROR] DRAMSim3 exception: {}\n", e.what());
                  } catch (...) {
                    fmt::print("[ERROR] Unknown DRAMSim3 exception occurred\n");
                  }
                }
              }

              auto victim_it = std::find_if(switch_table.begin(), switch_table.end(), [](uint64_t e) {
                return ((e >> 8) & 0x1); // valid_bit == 1
              });

              if (victim_it != switch_table.end()) {
                uint64_t evicted_entry = *victim_it;
                uint64_t evicted_tag = evicted_entry >> 14;

                switch_table.erase(victim_it);

              }
            } else {
              iter_next_process->dramsim_finished = true;
            }

            uint64_t new_entry = entry & ~(0x7ULL << 11);
            new_entry |= (1ULL << 11);                    // access_bits = 001
            switch_table.push_back(new_entry);

          }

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

          // Writebacks update existing directory state without allocating a new entry.
          if (request_type == access_type::WRITE) {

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

            // Downgrade a Modified entry after its dirty data reaches memory.
            if (it != table.end() && it->state() == MESI_M) {
              it->set_state(MESI_S);
#ifdef SWITCH_CACHE_CONFIG
              switch_cache_upsert(channel_id, *it);
#endif
            }

          } else {

            // Perform directory lookups and allocation for RFO and load requests.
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
#else
#endif
                  baseline_8case_stats[channel_id].read_hit_s++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved):
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
                    iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_a_half_penalty_count++;
#endif
                } else if (old_state == MESI_M) {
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
                  baseline_8case_stats[channel_id].write_hit_s++;
                  baseline_8case_stats[channel_id].write_hit_s_ccmsg += static_cast<uint64_t>(__builtin_popcountll(old_cpu_mask));
                  iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                    switch_case_b_half_penalty_count++;
                  new_state = MESI_M;
                  new_cpu_mask = cpu_mask;
                } else if (old_state == MESI_M) {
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

              // Move the updated entry to the most recently used position.

              // Directory Hit - CPU mask tracking
              uint64_t old_cpu_mask = it->cpu_mask();
              uint8_t old_state = it->state();

              // 8-case hit classification per channel: read/write x S/M hit.
              if (request_type == access_type::LOAD) {
                if (old_state == MESI_S) {
                  baseline_8case_stats[channel_id].read_hit_s++;
                } else if (old_state == MESI_M) {
                  baseline_8case_stats[channel_id].read_hit_m++;
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                }
              } else if (request_type == access_type::RFO) {
                if (old_state == MESI_S) {
                  baseline_8case_stats[channel_id].write_hit_s++;
                  baseline_8case_stats[channel_id].write_hit_s_ccmsg += static_cast<uint64_t>(__builtin_popcountll(old_cpu_mask));
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
                } else if (old_state == MESI_M) {
                  baseline_8case_stats[channel_id].write_hit_m++;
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

              // Check if new CPU access detected
              if (old_cpu_mask != it->cpu_mask()) {
              }

              // Downgrade a Modified entry once multiple CPUs share it.

              // This path omits the inter-chip round-trip penalty.
              if (__builtin_popcountll(it->cpu_mask()) >= 2) {
                if (it->state() == MESI_M) {
                  it->set_state(MESI_S);
                }
              }

              // An RFO takes write ownership unless this access already downgraded the entry.
              if (request_type == access_type::RFO && !m_access_downgraded) {
                uint8_t old_state = it->state();
                it->set_state(MESI_M);

              }

              DirectoryEntry updated_entry = *it;
              table.erase(it);
              table.push_back(updated_entry);
#ifdef SWITCH_CACHE_CONFIG
              switch_cache_upsert(channel_id, updated_entry);
#endif

// OPERATION_INTENSITY_PROFILING: STEP 2: Hit-case lookup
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
            } else {
              miss_count[channel_id]++;

#ifdef SWITCH_CACHE_CONFIG
              // Miss path: allocate/update switch cache entry immediately.
              switch_cache_upsert(channel_id, class_entry);
#endif

// OPERATION_INTENSITY_PROFILING: STEP 2: Miss-case lookup
#ifdef OPERATION_INTENSITY_PROFILING_MODE
              if (channel_id == 0) {
                ch0_dir_stats.lookup_count++;
                ch0_dir_stats.miss_count++;
              }
#endif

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
                  baseline_8case_stats[channel_id].read_miss_na++;
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
#ifdef SWITCH_CACHE_CONFIG
                    switch_case_d_full_penalty_count++;
#endif
                } else if (request_type == access_type::RFO) {
                  baseline_8case_stats[channel_id].write_miss_na++;
                  iter_next_process->event_cycle += ROUND_TRIP_PENALTY;
#ifdef SWITCH_CACHE_CONFIG
                    switch_case_dstar_full_penalty_count++;
#endif
                }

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

                  if (request_type == access_type::LOAD)
                    baseline_8case_stats[channel_id].read_miss_na_ccmsg += victim_sharer_count;
                  else if (request_type == access_type::RFO)
                    baseline_8case_stats[channel_id].write_miss_na_ccmsg += victim_sharer_count;

// OPERATION_INTENSITY_PROFILING: STEP 3: Eviction-case cycle costs
#ifdef OPERATION_INTENSITY_PROFILING_MODE
                  if (channel_id == 0) {
                    ch0_dir_stats.eviction_count++;
                    // Eviction: lookup(5) + victim_select(3) + eviction_write(3) + insert(2) = 13
                    ch0_dir_stats.cumulative_lookup_cycles += 5;
                    ch0_dir_stats.cumulative_eviction_cycles += (3 + 3 + 2);
                    ch0_dir_stats.cumulative_total_cycles += 13;

                    ch0_dir_stats.msg_D_to_S++;
                    ch0_dir_stats.msg_S_to_H += victim_sharer_count;
                  }
#endif

                  uint64_t evicted_tag = victim_it->tag();
                  victim_it->invalidate(); // Mark the victim invalid while its eviction is pending.
#ifdef SWITCH_CACHE_CONFIG
                  switch_cache_invalidate(channel_id, evicted_tag);
#endif

                  // Record the pending eviction and the replacement request.

                  delayed_eviction_list[channel_id].push_back({evicted_tag, global_sim_cycle, false, class_entry});

                  // Model the DRAM capacity penalty from the cumulative request count.
                  uint64_t capacity_penalty = 0;

                  int penalty_count_per_100 = 0;

                  if (total_dram_access > 48) {
                    penalty_count_per_100 = 17;
                  } else if (total_dram_access > 36) {
                    penalty_count_per_100 = 18;
                  } else if (total_dram_access > 24) {
                    penalty_count_per_100 = 19;
                  } else if (total_dram_access > 12) {
                    penalty_count_per_100 = 21;
                  } else if (total_dram_access > 1) {
                    penalty_count_per_100 = 32;
                  } else {
                    penalty_count_per_100 = 0;
                  }

                  if (penalty_count_per_100 > 0) {
                    static uint64_t baseline_total_penalty_applied = 0;

                    uint64_t baseline_expected_total_penalties = (total_dram_access * penalty_count_per_100) / 100;

                    // Charge a penalty when the cumulative target exceeds the number already charged.
                    if (baseline_expected_total_penalties > baseline_total_penalty_applied) {
                      capacity_penalty = 324;
                      baseline_total_penalty_applied++;
                    } else {
                      capacity_penalty = 0;
                    }
                  }

                  for (auto it = delayed_eviction_list[channel_id].begin(); it != delayed_eviction_list[channel_id].end();) {
                    uint64_t evict_cycle = it->eviction_cycle;

                    if (!it->eviction_sent && global_sim_cycle >= evict_cycle + (ROUND_TRIP_PENALTY / 2)) {
                      eviction_queue[channel_id].push(EvictionMessage(evicted_tag, // or track the original address
                                                                      0, cpu_mask, global_sim_cycle));
                      it->eviction_sent = true;
                    }

                    // ROUND_TRIP_PENALTY 3.6GHz 180ns
                    if (global_sim_cycle >= evict_cycle + ROUND_TRIP_PENALTY) {

                      auto victim_real_it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& e) { return e.tag() == it->entry; });

                      // Install the replacement if the victim remains when the eviction completes.
                      if (victim_real_it != table.end()) {
                        table.erase(victim_real_it);

                        DirectoryEntry new_entry = it->request_entry;
                        new_entry.set_access_bits(1);
                        table.push_back(new_entry);
                      } else {
                      }

                      it = delayed_eviction_list[channel_id].erase(it);
                    } else {
                      ++it;
                    }
                  }

                  //  channel_id, evicted_tag >> 11, global_sim_cycle, evicted_tag);
                }
                }
              } else if (!skip_dir_insert_non_coherent_addr) {

                // 8-case miss classification per channel: directory-not-full (Avail) miss.
#if defined(FSCALE_DIRECTORY_EVALUATION)
                if (request_type == access_type::LOAD) {
#else
                if (request_type == access_type::LOAD)
#endif
                  baseline_8case_stats[channel_id].read_miss_avail++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved): a* half penalty.
                } else if (request_type == access_type::RFO) {
#else
                else if (request_type == access_type::RFO)
#endif
                  baseline_8case_stats[channel_id].write_miss_avail++;
#if defined(FSCALE_DIRECTORY_EVALUATION)
                  // switch_with_data mode (saved): a* half penalty.
                }
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)

#ifdef SWITCH_CACHE_CONFIG
#endif
#else

#ifdef SWITCH_CACHE_CONFIG
                // Miss-not-full (a*): apply half penalty in switch cache mode.
                iter_next_process->event_cycle += switch_cache_scaled_penalty(ROUND_TRIP_PENALTY, true);
                switch_case_astar_half_penalty_count++;
#endif
#endif

// OPERATION_INTENSITY_PROFILING: STEP 3: Miss not-full cycle costs
#ifdef OPERATION_INTENSITY_PROFILING_MODE
                if (channel_id == 0) {
                  // Miss not-full: lookup(5) + insert(2) = 7
                  ch0_dir_stats.cumulative_lookup_cycles += 5;
                  ch0_dir_stats.cumulative_miss_insert_cycles += 2;
                  ch0_dir_stats.cumulative_total_cycles += 7;
                }
#endif

                class_entry.set_access_bits(1);
                table.push_back(class_entry);

              }

// OPERATION_INTENSITY_PROFILING: STEP 4: Occupancy Tracking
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

#endif

#if defined(REDIRECTION_MODE) && !defined(REDIRECTION_WITH_BASELINE)

              // Directory Miss && Directory Full
              if (table.size() >= TABLE_ENTRY_COUNT) {
                uint64_t addr = iter_next_process->pkt->value().address;
                constexpr uint64_t SUB_SEGMENT_SIZE = SEGMENT_SIZE / SUB_SEGMENT_COUNT;
                uint64_t segment_id_tag = addr / SEGMENT_SIZE;
                uint64_t offset_in_segment = addr % SEGMENT_SIZE;
                uint32_t sub_index = offset_in_segment / SUB_SEGMENT_SIZE;

                auto& this_record_table = record_table[channel_id];
                auto record_it = this_record_table.find(segment_id_tag);

                // Tag Hit (Record Table)
                if (record_it != this_record_table.end()) {
                  // Tag Hit, redirected, Access Count ++
                  record_it->second.access_count++;

                  // A recorded redirection target can be used as long as that target remains valid.
                  if (record_it->second.target_gfd_valid == 1) {
                    // Tag Hit, Target_gfd_valid=1, Bloom Filter hit -> Redirection and update target Dir.

                    uint32_t redirected_gfd = record_it->second.target_gfd;
                    auto& redirected_table = channel_tables[redirected_gfd];

                    // tracking table update
                    tracking_table[redirected_gfd].access_count++;

                    if (redirected_table.size() >= TABLE_ENTRY_COUNT) {
                      tracking_table[redirected_gfd].target_gfd_valid = false;
                      record_it->second.target_gfd_valid = false;
                    } else {

                      bool entry_found = false;
                      for (auto& e : redirected_table) {
                        if (e.tag() == tag) {
                          entry_found = true;

                          e.set_access_bits(std::min<uint8_t>(static_cast<uint8_t>(e.access_bits() + 1), 7));
                          e.add_cpu_mask(cpu_mask);

                          break;
                        }
                      }

                      if (!entry_found) {
                        DirectoryEntry redirected_entry = class_entry;

                        redirected_entry.set_redirected(true);
                        redirected_entry.set_access_bits(1);

                        redirected_table.push_back(redirected_entry);
                        // GFD:
                        // "
                        //            "{} | Cycle: {}\n",
                      }
                    }

                    // Redirection penalty: REDIRECTION_LATENCY cycles
                    iter_next_process->event_cycle += REDIRECTION_LATENCY;

                    // Tag hit, Valid bit hit, Bloom Filter miss -> Redirection and update Bloom Filter
                    // Record the segment when its Bloom filter lookup misses.
                    if (!record_it->second.access_bitmap.test(sub_index)) {
                      record_it->second.access_bitmap.set(sub_index);
                    }

                  }
                  // Tag Hit, Valid = 0
                  else {

                    // Bloom filter hit
                    if (record_it->second.access_bitmap.test(sub_index)) {
                      uint32_t redirected_gfd = record_it->second.target_gfd;
                      auto& redirected_table = channel_tables[redirected_gfd];

                      bool entry_found = false;

                      for (auto& e : redirected_table) {
                        if (e.tag() == tag) {
                          entry_found = true;

                          e.set_access_bits(std::min<uint8_t>(static_cast<uint8_t>(e.access_bits() + 1), 7));
                          e.add_cpu_mask(cpu_mask);

                          break;
                        }
                      }

                      if (entry_found) {
                        iter_next_process->event_cycle += REDIRECTION_LATENCY; // redirection penalty
                        tracking_table[redirected_gfd].access_count++;
                      } else {
                        iter_next_process->event_cycle += REDIRECTION_LATENCY; // redirection penalty
#ifndef REDIRECTION_IDEAL_MODE
                        iter_next_process->event_cycle += ROUND_TRIP_PENALTY; // remote miss penalty
                        global_remote_penalty_count += 1;
                        // Tag Hit, redirected, segment_remote_penalty_count
                        record_it->second.segment_remote_penalty_count++;

                        uint32_t failed_gfd = record_it->second.target_gfd;
                        if (!flush_done[failed_gfd]) {
                          // [REDIRECTION_FLUSH_ON_REMOTE_PENALTY with EVICTION_PERCENT]
                          auto& failed_table = channel_tables[failed_gfd];

                          std::vector<std::pair<uint64_t, uint64_t>> penalty_list; // <segment_id_tag, penalty_count>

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

                          for (size_t i = 0; i < num_to_evict; ++i) {
                            uint64_t segment_id_tag = penalty_list[i].first;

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

                            for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
                              auto& rt = record_table[ch];
                              auto it = rt.find(segment_id_tag);
                              if (it != rt.end() && it->second.target_gfd == failed_gfd)
                                rt.erase(it);
                            }
                          }

                          fmt::print("[@@@REDIRECTION_BLOCKED] GFD {} is flushed and blocked from redirection due to top {}% remote penalties | Cycle: {}\n",
                                     failed_gfd, EVICTION_PERCENT, global_sim_cycle);

                          // Flush the target once before falling back to eviction.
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

                          redirected_table.erase(victim_it);
                        }

                        DirectoryEntry redirected_entry = class_entry;
                        redirected_entry.set_redirected(true);
                        redirected_entry.set_access_bits(1);
                        redirected_table.push_back(redirected_entry);
                        tracking_table[redirected_gfd].access_count++;

                      }
                    }

                    // Tag Hit, Valid =1 Bloom Filter miss
                    else {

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

                          local_table.erase(victim_it);
                          DirectoryEntry local_entry = class_entry;
                          local_entry.set_access_bits(1);
                          local_table.push_back(local_entry);
                        }
                      }

                      iter_next_process->event_cycle += ROUND_TRIP_PENALTY; // Local miss penalty
                    }
                  }

                }
                // Tag Miss (Record Table)
                else {
                  // Tag Miss, Global Valid = 1
                  if (global_valid == 1) {
                    if (new_record_global_valid == 1) {

                      // Choose the least-occupied valid target GFD.

                      double min_occupancy_rate = 101.0;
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

                      if (min_access_gfd == -1) {

                        // Disable redirection when no valid target GFD remains.
                        global_valid = false;
                        new_record_global_valid = false;

                      }
                      else {
                        auto& redirected_table = channel_tables[min_access_gfd];

                        if (redirected_table.size() >= TABLE_ENTRY_COUNT) {

                          auto victim_it = std::find_if(redirected_table.begin(), redirected_table.end(), [](const DirectoryEntry& e) {
                            return e.valid();
                          });

                          if (victim_it != redirected_table.end()) {
                            uint64_t evicted_tag = victim_it->tag();

                            // Eviction debug
                            // global_sim_cycle);

                            redirected_table.erase(victim_it);
#ifdef SWITCH_CACHE_CONFIG
                            switch_cache_invalidate(static_cast<uint32_t>(min_access_gfd), evicted_tag);
#endif

                            DirectoryEntry redirected_entry = class_entry;
                            redirected_entry.set_redirected(true);
                            redirected_entry.set_access_bits(1);
                            redirected_table.push_back(redirected_entry);

                            // tracking update
                            tracking_table[min_access_gfd].access_count++;

                            // Invalidate the record's target after a full-directory eviction.
                            this_record_table[segment_id_tag] = RedirectRecord{.segment_id_tag = segment_id_tag,
                                                                               .target_gfd = static_cast<uint32_t>(min_access_gfd),
                                                                               .redirect_cycle = global_sim_cycle,
                                                                               .access_bitmap = std::bitset<SUB_SEGMENT_COUNT>().set(sub_index),
                                                                               .target_gfd_valid = false};

                          }

                          tracking_table[min_access_gfd].target_gfd_valid = false;
                        }
                        else {
                          DirectoryEntry redirected_entry = class_entry;
                          redirected_entry.set_redirected(true);
                          redirected_entry.set_access_bits(1);
                          redirected_table.push_back(redirected_entry);
                          tracking_table[min_access_gfd].access_count++;

                          this_record_table[segment_id_tag] = RedirectRecord{.segment_id_tag = segment_id_tag,
                                                                             .target_gfd = static_cast<uint32_t>(min_access_gfd),
                                                                             .redirect_cycle = global_sim_cycle,
                                                                             .access_bitmap = std::bitset<SUB_SEGMENT_COUNT>().set(sub_index),
                                                                             .target_gfd_valid = true};
                          //  .global_valid = true};

                          // Charge redirection latency once the request is redirected.
                          iter_next_process->event_cycle += REDIRECTION_LATENCY;
                        }
                      }
                    }
                  }

                  // An unavailable redirection target falls back to local eviction.
                  else {

                    // Local LRU
                    auto victim_it = std::find_if(table.begin(), table.end(), [](const DirectoryEntry& e) {
                      return e.valid();
                    });

                    if (victim_it != table.end()) {
                      uint64_t evicted_tag = victim_it->tag();

                      victim_it->invalidate();
#ifdef SWITCH_CACHE_CONFIG
                      switch_cache_invalidate(channel_id, evicted_tag);
#endif

                      delayed_eviction_list[channel_id].push_back(DelayedEvictionEntry{evicted_tag, global_sim_cycle, false, class_entry});
                      iter_next_process->event_cycle += ROUND_TRIP_PENALTY;

                      for (auto it = delayed_eviction_list[channel_id].begin(); it != delayed_eviction_list[channel_id].end();) {
                        uint64_t evict_cycle = it->eviction_cycle;

                        if (!it->eviction_sent && global_sim_cycle >= evict_cycle + (ROUND_TRIP_PENALTY / 2)) {
                          eviction_queue[channel_id].push(EvictionMessage(evicted_tag, // or track the original address
                                                                          0, cpu_mask, global_sim_cycle));
                          it->eviction_sent = true;
                        }

                        // ROUND_TRIP_PENALTY 3.6GHz 180ns
                        if (global_sim_cycle >= evict_cycle + ROUND_TRIP_PENALTY) {

                          auto victim_real_it = std::find_if(table.begin(), table.end(), [&](const DirectoryEntry& current_entry) {
                            return current_entry.tag() == it->entry;
                          });

                          if (victim_real_it != table.end()) {
                            // *victim_real_it);
                            table.erase(victim_real_it);

                            DirectoryEntry new_entry = it->request_entry;
                            new_entry.set_access_bits(1);
                            table.push_back(new_entry);

                          } else {
                          }

                          it = delayed_eviction_list[channel_id].erase(it);
                        } else {
                          ++it;
                        }
                      }

                      // Local Penalty!
                      //  channel_id, evicted_tag >> 11, global_sim_cycle, evicted_tag);
                    }

                    // Local LRU //////////////////////////////////////////////////////// Local LRU
                  }
                }

              }
              else {
                class_entry.set_access_bits(1);
                table.push_back(class_entry);
              }

#endif
            }
          }

          static uint64_t last_debug_cycle = 0;
          static uint64_t debug_print_counter = 0;

          if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
            last_debug_cycle = global_sim_cycle;
            debug_print_counter++;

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

              // OPERATION_INTENSITY_PROFILING: Channel 0 with profiling data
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

            // FALSE SHARING ANALYSIS: Every 5th interval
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

            fmt::print("=============================================\n");
          }

#if defined(REDIRECTION_MODE) || defined(REDIRECTION_WITH_BASELINE)

          static bool eviction_on = false;
          static uint64_t last_eviction_cycle = 0;

          if (global_valid == 0) {
            eviction_on = true;
          }
          if (eviction_on && (global_sim_cycle >= last_eviction_cycle + EVICTION_INTERVAL)) {
            bool any_evicted = false;

            // Eviction Loop: select low-occupancy GFDs and evict until 80% occupancy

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

              for (int access_threshold = 0; access_threshold <= 7 && directory_logical_size(gfd) > target_size; ++access_threshold) {
                auto it = table.begin();
                while (it != table.end() && directory_logical_size(gfd) > target_size) {

                  const DirectoryEntry& entry = *it;
                  bool valid = entry.valid();
                  uint64_t access_bits = entry.access_bits();

                  if (!valid) {
                    ++it; // Skip invalid entry
                    continue;
                  }

                  if (access_bits == access_threshold) {
                    uint64_t evicted_tag = entry.tag();
                    eviction_queue[gfd].push(EvictionMessage(evicted_tag, 0, /*cpu_mask=*/0, global_sim_cycle));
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
              global_valid = true;
              new_record_global_valid = true;
            } else {
            }

            last_eviction_cycle = global_sim_cycle;
            // Reset access counters before the next eviction interval.
            for (int i = 0; i < DRAM_CHANNELS; ++i) {
              for (auto& entry : channel_tables[i]) {

                if (!entry.valid())
                  continue;

                entry.set_access_bits(0);
              }
            }
          }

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

      auto op_rank = dram_get_rank(iter_next_schedule->value().address);
      auto op_bank = dram_get_bank(iter_next_schedule->value().address);
      auto op_row = dram_get_row(iter_next_schedule->value().address);

      auto op_idx = op_rank * DRAM_BANKS + op_bank;

      if (!channel.bank_request[op_idx].valid) {
        bool row_buffer_hit = (channel.bank_request[op_idx].open_row == op_row);

        // "
        //            "Current Cycle: {}\n",
        //            op_rank,                                                  // DRAM Rank
        //            op_bank,                                                  // DRAM Bank
        //            op_row,                                                   // DRAM Row
        //            op_idx,                                                   // Bank Index

        channel.bank_request[op_idx] = {true, row_buffer_hit, false, op_row, current_cycle + tCAS + (row_buffer_hit ? 0 : tRP + tRCD), iter_next_schedule};

        iter_next_schedule->value().scheduled = true;
        iter_next_schedule->value().event_cycle = std::numeric_limits<uint64_t>::max();

        ++progress;
      }
    }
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

// FALSE SHARING ANALYSIS: LLC Entry Check Implementation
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
