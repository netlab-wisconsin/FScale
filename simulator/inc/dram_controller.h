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

#ifndef DRAM_H
#define DRAM_H

#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <memory>

#include "champsim_constants.h"
#include "channel.h"
#include "operable.h"
#include "champsim.h"
#include <bitset>
#include <vector>

// Forward declaration for DRAMSim3 integration
#ifdef SWITCH_DRAMSIM_MODE
class DRAMSim3_DRAM;
#endif
extern std::vector<double> occupancy_vec;
constexpr uint64_t SEGMENT_SIZE = 1ULL << 36; // 64GB
// constexpr uint64_t SEGMENT_SIZE = 1ULL << 33; // 8GB
// constexpr uint64_t SEGMENT_SIZE = 1ULL << 30; // 1GB
// constexpr uint64_t SEGMENT_SIZE = 1ULL << 27; // 128MB
// constexpr uint64_t SEGMENT_SIZE = 1ULL << 24; // 16MB
constexpr int SUB_SEGMENT_COUNT = 8;
// constexpr int SUB_SEGMENT_COUNT = 16;
// constexpr int SUB_SEGMENT_COUNT = 32;
// constexpr int SUB_SEGMENT_COUNT = 64;

// ========== [REFACTORING] DirectoryEntry 클래스 정의 ==========
// [champsim.h에서 이동] 순환 참조 문제 해결을 위해 dram_controller.h로 이동
// Directory Entry 클래스 정의
class DirectoryEntry {
private:
    uint64_t tag_;           // Physical address tag (58 bits)
    uint8_t access_bits_;    // LRU/access counter (3 bits: 0-7)
    uint8_t state_;          // Coherence state (2 bits: 0-3)
    bool valid_;             // Valid flag
    bool warmup_;            // Warmup flag (created during warmup phase)
  bool redirected_;        // Redirected flag
  uint64_t cpu_mask_;      // CPU bitmask (NUM_CPUS bits)

public:
    // Default constructor
    DirectoryEntry() : tag_(0), access_bits_(0), state_(0), valid_(false), warmup_(false), redirected_(false), cpu_mask_(0) {}
    
    // Constructor with fields
    DirectoryEntry(uint64_t tag, uint8_t state, uint64_t cpu_mask)
      : tag_(tag), access_bits_(0), state_(state), valid_(true), warmup_(false), redirected_(false), cpu_mask_(cpu_mask) {}
    
    // Getters
    uint64_t tag() const { return tag_; }
    uint8_t access_bits() const { return access_bits_; }
    uint8_t state() const { return state_; }
    bool valid() const { return valid_; }
    bool warmup() const { return warmup_; }
    bool redirected() const { return redirected_; }
    uint64_t cpu_mask() const { return cpu_mask_; }
    
    // Setters
    void set_access_bits(uint8_t bits) { 
        access_bits_ = (bits > 7) ? 7 : bits; 
    }
    void set_state(uint8_t state) { state_ = state & 0x3; }
    void set_valid(bool valid) { valid_ = valid; }
    void set_warmup(bool warmup) { warmup_ = warmup; }
    void set_redirected(bool redirected) { redirected_ = redirected; }
    void add_cpu_mask(uint64_t mask) { cpu_mask_ |= mask; }
    void set_cpu_mask(uint64_t mask) { cpu_mask_ = mask; }  // Direct setter
    void clear_cpu_bit(uint64_t mask) { cpu_mask_ &= ~mask; }  // Clear specific bit
    
    // Operations
    void increment_access() { 
        if (access_bits_ < 7) access_bits_++;
    }
    
    void invalidate() { 
        valid_ = false; 
    }
};

// ========== MESI Coherence Protocol States ==========
// MESI state encoding (2 bits)
enum MESI_State : uint8_t {
  MESI_M = 0,  // Modified: Exclusive + Dirty
  MESI_E = 1,  // Exclusive: Clean, single owner
  MESI_S = 2,  // Shared: Clean, multiple readers
  MESI_I = 3   // Invalid: No permission
};

// Helper function to convert MESI state to string (for debugging)
inline const char* mesi_state_to_string(uint8_t state) {
  switch(state) {
    case MESI_M: return "M";
    case MESI_E: return "E";
    case MESI_S: return "S";
    case MESI_I: return "I";
    default: return "?";
  }
}
// ====================================================

// ========== [GLOBAL DIRECTORY] ==========
// Global directory table accessible from cache.cc
extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

#ifdef FSCALE_DIRECTORY_SCALING
// A channel's logical occupancy is its real entries plus its virtual entries.
extern std::array<uint64_t, DRAM_CHANNELS> global_directory_dummy_entries;
extern uint64_t global_dummy_buffer_evictions;
bool directory_consume_dummy(uint32_t channel_id);
#endif

// ========== [CHANNEL MAPPING] ==========
// Global function for consistent channel mapping between cache.cc and dram_controller.cc
inline uint32_t get_dram_channel_id(uint64_t address) {
  constexpr int GRANULARITY = 12; // 4KB granularity
  constexpr int INTLV = 5;        // 2^5 = 32
  
  uint32_t raw_channel = (address >> GRANULARITY) & ((1 << INTLV) - 1);
  return (raw_channel < DRAM_CHANNELS) ? raw_channel : (raw_channel - DRAM_CHANNELS);
}
// =========================================

// =========================================

// ==============================================================


struct dram_stats {
  std::string name{};
  uint64_t dbus_cycle_congested = 0, dbus_count_congested = 0;

  // unsigned WQ_ROW_BUFFER_HIT = 0, WQ_ROW_BUFFER_MISS = 0, RQ_ROW_BUFFER_HIT = 0, RQ_ROW_BUFFER_MISS = 0, WQ_FULL = 0;
  unsigned WQ_ROW_BUFFER_HIT = 0, WQ_ROW_BUFFER_MISS = 0, RQ_ROW_BUFFER_HIT = 0, RQ_ROW_BUFFER_MISS = 0;
  unsigned RQ_RD_ROW_BUFFER_HIT = 0, RQ_RD_ROW_BUFFER_MISS = 0;
  unsigned RQ_WR_ROW_BUFFER_HIT = 0, RQ_WR_ROW_BUFFER_MISS = 0;
#if defined(FSCALE_DIRECTORY_EVALUATION)
  unsigned WQ_FULL = 0, warmup_write_count = 0, warmup_read_count = 0;
#else
  unsigned RQ_FULL = 0, WQ_FULL = 0, warmup_write_count = 0, warmup_read_count = 0;
#endif
  unsigned warmup_rq_rd_count = 0, warmup_rq_wr_count = 0;

};

struct RedirectRecord {
  uint64_t segment_id_tag;     // 상위 address >> 36
  uint32_t target_gfd;     // 리다이렉션된 GFD (채널 ID)
  uint64_t redirect_cycle; // 선택적: 언제 리다이렉션 됐는지 (디버깅용)

  std::bitset<SUB_SEGMENT_COUNT> access_bitmap; // 6.4GB 단위 접근 체크
  bool target_gfd_valid = true; // 전체 record entry 유효 여부
  // bool global_valid = true; // 전체 record entry 유효 여부
  uint64_t access_count = 0; // ✅ 추가
  uint64_t segment_remote_penalty_count = 0; // ✅ 추가


};


struct TrackingStats {
  uint64_t access_count = 0;
  bool target_gfd_valid = true; // 전체 record entry 유효 여부

  // 추후 확장용: latency, redirection count 등
};

// 필요 시 외부 접근용 vector 선언도 extern으로
extern std::vector<TrackingStats> tracking_table;

// ========== [REFACTORING] DelayedEvictionEntry 구조체 변경 ==========
// [기존 방식 - 주석처리] uint64_t로 entry 저장
// struct DelayedEvictionEntry {
//   uint64_t entry;             // 실제 entry 값 (evicted tag)
//   uint64_t eviction_cycle;    // eviction 시작 시점
//   bool eviction_sent;         // eviction_queue에 push했는지 여부
//   uint64_t request_entry;     // 새로 들어올 request entry (bit-packed)
// };

// [새로운 방식] DirectoryEntry 클래스 사용
struct DelayedEvictionEntry {
  uint64_t entry;                // evicted entry의 tag (backward compatibility)
  uint64_t eviction_cycle;       // eviction 시작 시점
  bool eviction_sent;            // eviction_queue에 push했는지 여부
  DirectoryEntry request_entry;  // 새로 들어올 request entry (DirectoryEntry 클래스)
};
// ====================================================================

struct RequestRecord {
  uint64_t p_addr;
  uint64_t v_addr;
  uint64_t request_cycle;
  bool complete_eviction; // eviction completed in delayed_eviction_list
};

// ========== [OPERATION_INTENSITY_PROFILING] DirectoryOpStats ==========
struct DirectoryOpStats {
  // Per-operation cumulative cycles
  uint64_t cumulative_lookup_cycles = 0;
  uint64_t cumulative_hit_cycles = 0;
  uint64_t cumulative_miss_insert_cycles = 0;
  uint64_t cumulative_eviction_cycles = 0;
  uint64_t cumulative_total_cycles = 0;
  
  // Operation counts
  uint64_t lookup_count = 0;
  uint64_t hit_count = 0;
  uint64_t miss_count = 0;
  uint64_t eviction_count = 0;
  
  // Occupancy tracking
  double current_occupancy = 0.0;
  double max_occupancy_seen = 0.0;
  bool occupancy_full_flag = false;
  uint64_t occupancy_full_cycle = 0;

  // OI message counters (CXL-like direction tags)
  uint64_t msg_H_to_S = 0;
  uint64_t msg_S_to_D = 0;
  uint64_t msg_D_to_S = 0;
  uint64_t msg_S_to_H = 0;

  // 8 coherence scenarios (table-based debug summary)
  uint64_t read_hit_s = 0;      // (a)
  uint64_t read_hit_m = 0;      // (c)
  uint64_t read_miss_avail = 0; // (a)*
  uint64_t read_miss_na = 0;    // (d)
  uint64_t write_hit_s = 0;     // (b)
  uint64_t write_hit_m = 0;     // (c)*
  uint64_t write_miss_avail = 0;// (a)*
  uint64_t write_miss_na = 0;   // (d)*

  // Coherence message proxy counters (sum of sharers)
  uint64_t read_miss_na_ccmsg = 0;   // (d)_ccmsg
  uint64_t write_hit_s_ccmsg = 0;    // (b)_ccmsg
  uint64_t write_miss_na_ccmsg = 0;  // (d*)_ccmsg
};
// ========================================================================

struct DRAM_CHANNEL {
  using response_type = typename champsim::channel::response_type;
  struct request_type {
    bool scheduled = false;
    bool forward_checked = false;

    uint8_t asid[2] = {std::numeric_limits<uint8_t>::max(), std::numeric_limits<uint8_t>::max()};

    uint32_t pf_metadata = 0;
    uint32_t cpu=0;
    uint64_t address = 0;
    uint64_t v_address = 0;
    uint64_t virtual_address = 0; // by_mj
    uint64_t original_event_cycle = 0; // ✅ 최초 할당된 cycle 저장 (by_mj)
    uint64_t sent_global_sim_cycle = 0; // ✅ DRAMSim3 요청 전송 시점의 global_sim_cycle (by_mj)
    uint64_t sent_current_cycle = 0; // ✅ DRAMSim3 요청 전송 시점의 current_cycle (by_mj)
    bool done_dramsim3_callback = false; // ✅ DRAMSim3 처리 완료 여부 (by_mj)

    uint64_t data = 0;
    uint64_t event_cycle = std::numeric_limits<uint64_t>::max();

    std::vector<std::reference_wrapper<ooo_model_instr>> instr_depend_on_me{};
    std::vector<std::deque<response_type>*> to_return{};

    // champsim::access_type type = access_type::LOAD; // ✅ 추가**
    access_type type{access_type::LOAD}; // by_mj


    explicit request_type(typename champsim::channel::request_type);
  };
  using value_type = request_type;
  using queue_type = std::vector<std::optional<value_type>>;
  queue_type WQ{DRAM_WQ_SIZE}, RQ{DRAM_RQ_SIZE};

  struct BANK_REQUEST {
    bool valid = false, row_buffer_hit = false;
    bool dramsim_finished = false; // ✅ DRAMSim3 처리 완료 여부 (by_mj)

    std::size_t open_row = std::numeric_limits<uint32_t>::max();

    uint64_t event_cycle = 0;

    queue_type::iterator pkt;
  };

  using request_array_type = std::array<BANK_REQUEST, DRAM_RANKS * DRAM_BANKS>;
  request_array_type bank_request = {};
  request_array_type::iterator active_request = std::end(bank_request);

  bool write_mode = false;
  uint64_t dbus_cycle_available = 0;

  using stats_type = dram_stats;
  stats_type roi_stats, sim_stats;

  void check_collision();
  void print_deadlock();
};

class MEMORY_CONTROLLER : public champsim::operable
{

  using channel_type = champsim::channel;
  using request_type = typename channel_type::request_type;
  using response_type = typename channel_type::response_type;
  std::vector<channel_type*> queues;

  // Latencies
  const uint64_t tRP, tRCD, tCAS, DRAM_DBUS_TURN_AROUND_TIME, DRAM_DBUS_RETURN_TIME;

  // these values control when to send out a burst of writes
  constexpr static std::size_t DRAM_WRITE_HIGH_WM = ((DRAM_WQ_SIZE * 7) >> 3);         // 7/8th
  constexpr static std::size_t DRAM_WRITE_LOW_WM = ((DRAM_WQ_SIZE * 6) >> 3);          // 6/8th
  constexpr static std::size_t MIN_DRAM_WRITES_PER_SWITCH = ((DRAM_WQ_SIZE * 1) >> 2); // 1/4

  void initiate_requests();
  bool add_rq(const request_type& pkt, champsim::channel* ul, uint32_t channel_id);
  bool add_wq(const request_type& pkt, uint32_t channel_id);

#ifdef SWITCH_CACHE_CONFIG
  struct switch_cache_entry {
    bool valid = false;
    uint32_t channel_id = 0;
    uint64_t tag = 0;
    uint8_t state = MESI_I;
    uint64_t cpu_mask = 0;
    uint64_t lru_stamp = 0;
  };

  std::vector<switch_cache_entry> switch_dir_cache;
  uint64_t switch_dir_cache_lru_clock = 0;
  uint64_t switch_dir_cache_hit = 0;
  uint64_t switch_dir_cache_miss = 0;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
  uint64_t switch_case_a_half_penalty_count = 0;
  uint64_t switch_case_astar_half_penalty_count = 0;
#endif
  uint64_t switch_case_b_half_penalty_count = 0;
  uint64_t switch_case_c_half_penalty_count = 0;
  uint64_t switch_case_cstar_half_penalty_count = 0;
  uint64_t switch_case_d_full_penalty_count = 0;
  uint64_t switch_case_dstar_full_penalty_count = 0;

  bool switch_cache_lookup(uint32_t channel_id, uint64_t tag, DirectoryEntry& out);
  void switch_cache_upsert(uint32_t channel_id, const DirectoryEntry& entry);
  void switch_cache_invalidate(uint32_t channel_id, uint64_t tag);
  uint64_t switch_cache_scaled_penalty(uint64_t base_penalty, bool cache_hit) const;
#endif

public:
  std::array<DRAM_CHANNEL, DRAM_CHANNELS> channels;

  // ========== [REFACTORING] channel_tables 타입 변경 ==========
  // by_mj
  // [기존 방식 - 주석처리] uint64_t로 bit-packed entry 저장
  // std::vector<std::vector<uint64_t>> channel_tables; // 채널별 테이블 저장
  
  // [새로운 방식] DirectoryEntry 클래스로 저장
  // - Global directory 사용 (cache.cc에서도 접근 가능)
  // - channel_tables는 global_directory_table을 가리킴
  std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS>& channel_tables = global_directory_table;
  // ============================================================
  
  uint32_t miss_count[DRAM_CHANNELS] = {0};  // ✅ 채널별 Miss Count
  uint32_t access_count[DRAM_CHANNELS] = {0};  // ✅ 채널별 Total Access Count

  // SWITCH MODE: 통합 디렉토리 
  std::vector<uint64_t> unified_switch_table; // 통합 스위치 디렉토리 테이블
  uint32_t switch_miss_count = 0;  // 통합 테이블 Miss Count
  // uint32_t switch_access_count = 0;  // 통합 테이블 Total Access Count

  // DRAMSim3 integration
#ifdef SWITCH_DRAMSIM_MODE
  DRAMSim3_DRAM* dramsim3_instance;
#endif


  MEMORY_CONTROLLER(double freq_scale, int io_freq, double t_rp, double t_rcd, double t_cas, double turnaround, std::vector<channel_type*>&& ul);
  ~MEMORY_CONTROLLER(); // 소멸자 추가

  void initialize() override final;
  long operate() override final;
  void begin_phase() override final;
  void end_phase(unsigned cpu) override final;
  void print_deadlock() override final;

  std::size_t size() const;

  uint32_t dram_get_channel(uint64_t address);
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
  uint32_t dram_get_channel(uint64_t address, uint32_t cpu);
#endif
  uint32_t dram_get_rank(uint64_t address);
  uint32_t dram_get_bank(uint64_t address);
  uint32_t dram_get_row(uint64_t address);
  uint32_t dram_get_column(uint64_t address);
    // ✅ Occupancy rate getter 추가 (main.cc에서 사용 가능)
    // std::vector<double> get_occupancy_rates() const;
};

// ========== [FALSE SHARING ANALYSIS] LLC Entry Check Helper ==========
// Forward declaration
class CACHE;

// Helper function to check if a directory entry exists in any LLC
// Returns: true if the entry exists in at least one LLC
extern bool check_entry_in_llc(uint64_t tag, uint32_t num_cpus);

// Helper function to get all LLC caches
extern std::vector<CACHE*> get_all_llc_caches();
// =====================================================================

#endif
