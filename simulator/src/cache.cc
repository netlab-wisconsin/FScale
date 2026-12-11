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

#include "cache.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional> // std::hash
#include <iomanip>
#include <numeric>
#include <tuple> // std::tuple 사용

#include "champsim.h"
#include "champsim_constants.h"
#include "deadlock.h"
#include "instruction.h"
#include "util/algorithm.h"
#include "util/span.h"
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <unordered_map>

std::queue<EvictionMessage> cache_miss_eviction_queue;

#if defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)
// ========== [NOISY_WITH_PENALTY] Per-LLC Eviction Queues ==========
std::array<std::deque<NoisyEvictionEntry>, (NUM_CPUS + 1) / 2> noisy_eviction_queues;
uint64_t global_queue_full_stall_count = 0;            // Queue full stall count
uint64_t global_noisy_dir_erase = 0;                   // Directory erase count
uint64_t global_noisy_dir_erase_candidate_zero = 0;    // Directory erase with cpu_mask == 0
uint64_t global_noisy_dir_erase_candidate_nonzero = 0; // Directory erase with cpu_mask != 0
#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef NOISY_QUEUE_FULL_ONE_SHOT
uint64_t global_queue_full_one_shot_fallback_count = 0; // Queue still full after the MSHR paid its one penalty.
#endif
#endif

#if ENABLE_NOISY_WRITE_QUEUE
// ========== [NOISY_WRITE_QUEUE] Per-LLC Dirty Eviction Queues ==========
std::array<std::deque<NoisyEvictionEntry>, (NUM_CPUS + 1) / 2> noisy_write_queues;
uint64_t global_write_queue_full_stall_count = 0;     // Write queue full stall count
uint64_t global_clean_eviction_count = 0;             // Clean eviction count
uint64_t global_dirty_eviction_count = 0;             // Dirty eviction count
uint64_t global_borrowed_write_queue_count = 0;       // Clean entries borrowed to write queue
uint64_t global_both_queues_full_stall_count = 0;     // Both clean and write queues full stall count
#endif

// ========== [NOISY_WITH_FULL_PREDICTION] Statistics ==========
uint64_t global_full_prediction_one_shared = 0;          // Case 1: cpu_mask == 1 (last CPU)
uint64_t global_full_prediction_insertion = 0;           // Case 2: Successfully added to queue
uint64_t global_prediction_cpu_shared_more_than_two = 0; // Case 3: cpu_mask != 1 (multiple CPUs)
uint64_t global_queue_replacement_count = 0;             // Queue entries replaced due to becoming shared

#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
uint64_t global_total_penalty_assigned = 0;              // Total penalty assignments
uint64_t global_virtual_mshr_allowed_count = 0;          // Virtual MSHR allowed miss count
#endif
// ============================================================
// ================================================================
#endif

#ifdef MSHR_PRESSURE_DEBUG
// ========== [MSHR_PRESSURE_DEBUG] Global MSHR Full Counters ==========
// LLC counters
uint64_t global_mshr_full_count_LLC_0 = 0;
uint64_t global_mshr_full_count_LLC_1 = 0;
uint64_t global_mshr_full_count_LLC_2 = 0;
uint64_t global_mshr_full_count_LLC_3 = 0;
// L2C counters
uint64_t global_mshr_full_count_L2C_0 = 0;
uint64_t global_mshr_full_count_L2C_1 = 0;
uint64_t global_mshr_full_count_L2C_2 = 0;
uint64_t global_mshr_full_count_L2C_3 = 0;
uint64_t global_mshr_full_count_L2C_4 = 0;
uint64_t global_mshr_full_count_L2C_5 = 0;
// L1D counters
uint64_t global_mshr_full_count_L1D_0 = 0;
uint64_t global_mshr_full_count_L1D_1 = 0;
uint64_t global_mshr_full_count_L1D_2 = 0;
uint64_t global_mshr_full_count_L1D_3 = 0;
uint64_t global_mshr_full_count_L1D_4 = 0;
uint64_t global_mshr_full_count_L1D_5 = 0;
// L1I counters
uint64_t global_mshr_full_count_L1I_0 = 0;
uint64_t global_mshr_full_count_L1I_1 = 0;
uint64_t global_mshr_full_count_L1I_2 = 0;
uint64_t global_mshr_full_count_L1I_3 = 0;
uint64_t global_mshr_full_count_L1I_4 = 0;
uint64_t global_mshr_full_count_L1I_5 = 0;
// ======================================================================
#endif

// extern std::queue<EvictionMessage> cache_miss_eviction_queue; // eviction 메시지를 담을 큐

// ✅ std::hash<std::tuple<uint8_t, uint64_t>> 특수화
namespace std
{
template <>
struct hash<std::tuple<uint8_t, uint64_t>> {
  size_t operator()(const std::tuple<uint8_t, uint64_t>& key) const
  {
    uint8_t cpu_num = std::get<0>(key);
    uint64_t vpage = std::get<1>(key);
    return std::hash<uint8_t>{}(cpu_num) ^ (std::hash<uint64_t>{}(vpage) << 1);
  }
};
} // namespace std

// 맵 선언
std::unordered_map<std::tuple<uint8_t, uint64_t>, uint64_t> vpage_to_ppage_map_cache;

extern uint64_t global_sim_cycle; // by_mj

CACHE::tag_lookup_type::tag_lookup_type(request_type req, bool local_pref, bool skip)
    : address(req.address), v_address(req.v_address), p_address_hook(req.p_address_hook), data(req.data), ip(req.ip), instr_id(req.instr_id),
      pf_metadata(req.pf_metadata), cpu(req.cpu), type(req.type), prefetch_from_this(local_pref), skip_fill(skip), is_translated(req.is_translated),
      instr_depend_on_me(req.instr_depend_on_me)
{
  // fmt::print("[DEBUG] tag_lookup_type constructor - instr_id: {} | v_addr: {:#x} | addr: {:#x} | p_address_hook: {:#x} | type: {}\n",
  // instr_id, v_address, address, req.p_address_hook,
  // access_type_names.at(champsim::to_underlying(type)));
}

CACHE::mshr_type::mshr_type(tag_lookup_type req, uint64_t cycle)
    : address(req.address), v_address(req.v_address), p_address_hook(req.p_address_hook), data(req.data), ip(req.ip), instr_id(req.instr_id),
      pf_metadata(req.pf_metadata), cpu(req.cpu), type(req.type), prefetch_from_this(req.prefetch_from_this), cycle_enqueued(cycle),
      instr_depend_on_me(req.instr_depend_on_me), to_return(req.to_return)
{
  // fmt::print("[DEBUG] mshr_type constructor - instr_id: {} | v_addr: {:#x} | addr: {:#x} | p_address_hook: {:#x} | type: {}\n",
  // instr_id, v_address, address, req.p_address_hook,
  // access_type_names.at(champsim::to_underlying(type)));
}

CACHE::mshr_type CACHE::mshr_type::merge(mshr_type predecessor, mshr_type successor)
{
  std::vector<std::reference_wrapper<ooo_model_instr>> merged_instr{};
  std::vector<std::deque<response_type>*> merged_return{};

  std::set_union(std::begin(predecessor.instr_depend_on_me), std::end(predecessor.instr_depend_on_me), std::begin(successor.instr_depend_on_me),
                 std::end(successor.instr_depend_on_me), std::back_inserter(merged_instr), ooo_model_instr::program_order);
  std::set_union(std::begin(predecessor.to_return), std::end(predecessor.to_return), std::begin(successor.to_return), std::end(successor.to_return),
                 std::back_inserter(merged_return));

  mshr_type retval{(successor.type == access_type::PREFETCH) ? predecessor : successor};
  retval.instr_depend_on_me = merged_instr;
  retval.to_return = merged_return;
  retval.data = predecessor.data;

  // if (predecessor.event_cycle < std::numeric_limits<uint64_t>::max()) {
  //   retval.event_cycle = predecessor.event_cycle;
  // }

  retval.event_cycle = std::min(predecessor.event_cycle, successor.event_cycle);
#if defined(FSCALE_DIRECTORY_EVALUATION)
  retval.noisy_queue_full_penalty_paid = predecessor.noisy_queue_full_penalty_paid || successor.noisy_queue_full_penalty_paid;
#endif
  // retval.to_finish = std::max(1UL, predecessor.to_finish + successor.to_finish - 1);

  if constexpr (champsim::debug_print) {
    if (successor.type == access_type::PREFETCH) {
      fmt::print("[MSHR] {} address {:#x} type: {} into address {:#x} type: {} event: {}\n", __func__, successor.address,
                 access_type_names.at(champsim::to_underlying(successor.type)), predecessor.address,
                 access_type_names.at(champsim::to_underlying(successor.type)), retval.event_cycle);
    } else {
      fmt::print("[MSHR] {} address {:#x} type: {} into address {:#x} type: {} event: {}\n", __func__, predecessor.address,
                 access_type_names.at(champsim::to_underlying(predecessor.type)), successor.address,
                 access_type_names.at(champsim::to_underlying(successor.type)), retval.event_cycle);
    }
  }

  return retval;
}

CACHE::BLOCK::BLOCK(mshr_type mshr)
    : valid(true), prefetch(mshr.prefetch_from_this), dirty(mshr.type == access_type::WRITE), address(mshr.address), v_address(mshr.v_address), data(mshr.data)
{
}

bool CACHE::handle_fill(const mshr_type& fill_mshr)
{
  cpu = fill_mshr.cpu;

  // cache_parallel_NOISY_mshr_penalty_Qsize
  //   #ifdef NOISY_WITH_PENALTY
  //   // ========== [NOISY_WITH_PENALTY] Process Eviction Queue Every Cycle ==========
  //   if (NAME.find("LLC") != std::string::npos && !warmup) {
  //     extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

  //     // Determine which LLC this is (e.g., LLC_0 → 0, LLC_1 → 1, LLC_2 → 2)
  //     int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
  //     auto& my_queue = noisy_eviction_queues[llc_index];

  //     // Process only the front entry (oldest) - FIFO queue for removal
  //     if (!my_queue.empty()) {
  //       auto& front = my_queue.front();
  //       uint64_t elapsed = global_sim_cycle - front.cycle_sent;

  //       // Check if ready to remove from queue (full round-trip done)
  //       if (elapsed >= ROUND_TRIP_PENALTY) {
  //         // fmt::print("[QUEUE_REMOVE] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} QueueSize:{}/{} - Removed\n",
  //         //            llc_index, front.tag, front.channel_id, global_sim_cycle, elapsed,
  //         //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE);
  //         my_queue.pop_front();
  //       }
  //     }

  //     // ========== [PARALLEL DIRECTORY ERASE] Process all entries at half round-trip ==========
  //     // Check all entries in queue and erase directory if elapsed >= 324 cycles
  //     for (auto& entry : my_queue) {
  //       if (!entry.dir_erased) {
  //         uint64_t elapsed = global_sim_cycle - entry.cycle_sent;
  //         uint64_t target_cycle = ROUND_TRIP_PENALTY / 2;

  //         // Allow ±50 cycle tolerance around target (274~374 cycles for 324 target)
  //         if (elapsed >= (target_cycle - 50) && elapsed <= (target_cycle + 50)) {
  //           auto& dir_table = global_directory_table[entry.channel_id];
  //           auto dir_it = std::find_if(dir_table.begin(), dir_table.end(),
  //             [tag = entry.cacheline / 64](const DirectoryEntry& e) { return e.tag() == tag; });

  //           if (dir_it != dir_table.end()) {
  //             // Clear the CPU bit for this eviction
  //             dir_it->clear_cpu_bit(entry.cpu_mask);

  //             // Only erase if all CPUs cleared (cpu_mask == 0)
  //             if (dir_it->cpu_mask() == 0) {
  //               dir_table.erase(dir_it);
  //               entry.dir_erased = true;
  //               global_noisy_dir_erase++;  // Increment directory erase counter
  //               // fmt::print("[DIR_ERASE] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} QueueSize:{}/{} - Erased\n",
  //               //            llc_index, entry.tag, entry.channel_id, global_sim_cycle, elapsed,
  //               //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE);
  //             } else {
  //               // CPUs still using, mark as processed but don't erase
  //               entry.dir_erased = true;
  //               // fmt::print("[DIR_SKIP] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} Remaining:{:08b} - Skipped\n",
  //               //            llc_index, entry.tag, entry.channel_id, global_sim_cycle, elapsed, dir_it->cpu_mask());
  //             }
  //           } else {
  //             // Directory entry not found (already deleted or never existed)
  //             entry.dir_erased = true;
  //             // fmt::print("[DIR_MISS] LLC_{} Tag:{:#x} Ch:{} Cycle:{} - Not found\n",
  //             //            llc_index, entry.tag, entry.channel_id, global_sim_cycle);
  //           }
  //         }
  //       }
  //     }
  //   }
  //   // ================================================================
  // #endif

  // find victim
  auto [set_begin, set_end] = get_set_span(fill_mshr.address);
  auto way = std::find_if_not(set_begin, set_end, [](auto x) { return x.valid; });
  if (way == set_end)
    way = std::next(set_begin, impl_find_victim(fill_mshr.cpu, fill_mshr.instr_id, get_set_index(fill_mshr.address), &*set_begin, fill_mshr.ip,
                                                fill_mshr.address, champsim::to_underlying(fill_mshr.type)));
  assert(set_begin <= way);
  assert(way <= set_end);
  const auto way_idx = static_cast<std::size_t>(std::distance(set_begin, way)); // cast protected by earlier assertion

  // fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} set: {} way: {} type: {} prefetch_metadata: {} cycle_enqueued: {} cycle: {}\n", NAME,
  //  __func__, fill_mshr.instr_id, fill_mshr.address, fill_mshr.v_address, get_set_index(fill_mshr.address), way_idx,
  //  access_type_names.at(champsim::to_underlying(fill_mshr.type)), fill_mshr.pf_metadata, fill_mshr.cycle_enqueued, current_cycle);

  if constexpr (champsim::debug_print) {
    fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} set: {} way: {} type: {} prefetch_metadata: {} cycle_enqueued: {} cycle: {}\n", NAME,
               __func__, fill_mshr.instr_id, fill_mshr.address, fill_mshr.v_address, get_set_index(fill_mshr.address), way_idx,
               access_type_names.at(champsim::to_underlying(fill_mshr.type)), fill_mshr.pf_metadata, fill_mshr.cycle_enqueued, current_cycle);
  }

  bool success = true;
  auto metadata_thru = fill_mshr.pf_metadata;
  auto pkt_address = (virtual_prefetch ? fill_mshr.v_address : fill_mshr.address) & ~champsim::bitmask(match_offset_bits ? 0 : OFFSET_BITS);
  if (way != set_end) {
    // Eviction when cache miss 이거 잘 고려해봐야된다!
    if (way->valid) {

#ifdef NOISY_WITHOUT_PENALTY
      // ========== [NOISY_WITHOUT_PENALTY] Direct Directory Deletion ==========
      if (NAME.find("LLC") != std::string::npos && !way->dirty && !warmup) {
        extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

        uint64_t addr = way->address;
        uint32_t channel_id = get_dram_channel_id(addr);
        uint64_t tag = addr / 64;
        uint64_t cpu_mask = (1ULL << fill_mshr.cpu);

        auto& dir_table = global_directory_table[channel_id];
        auto it = std::find_if(dir_table.begin(), dir_table.end(), [tag](const DirectoryEntry& e) { return e.tag() == tag && e.valid(); });

        if (it != dir_table.end()) {
          it->clear_cpu_bit(cpu_mask);

          if (it->cpu_mask() == 0) {
            // All CPUs cleared - Direct deletion
            it->set_valid(false);
            // extern uint64_t TABLE_ENTRY_COUNT;
            double occupancy_rate = (100.0 * dir_table.size() / TABLE_ENTRY_COUNT);
            dir_table.erase(it);
            // fmt::print("[DIRECT_DELETE] Tag:{:#x} CPU:{} Ch:{} Cycle:{} Occupancy:{:.2f}% - Entry deleted\n",
            //            tag, fill_mshr.cpu, channel_id, global_sim_cycle, occupancy_rate);
          } else {
            // Some CPUs still using
            // fmt::print("[BIT_CLEAR] Tag:{:#x} CPU:{} Ch:{} Cycle:{} Remaining:{:08b}\n",
            //            tag, fill_mshr.cpu, channel_id, current_cycle, it->cpu_mask());
          }
        } else {
          // Directory miss
          // fmt::print("[DIR_MISS] Tag:{:#x} CPU:{} Ch:{} Cycle:{}\n",
          //            tag, fill_mshr.cpu, channel_id, current_cycle);
        }
      }
      // ================================================================
#endif

#ifdef NOISY_WITH_PENALTY
      // ========== [NOISY_WITH_PENALTY] Queue-based Directory Deletion ==========
      // warmup이 아닐떄 noisy eviction with penalty (clean or dirty based on ENABLE_NOISY_WRITE_QUEUE)
      // Original: clean eviction only
      if (NAME.find("LLC") != std::string::npos && !way->dirty && !warmup) {
        extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

        // Determine which LLC this is (e.g., LLC_0 → 0, LLC_1 → 1, LLC_2 → 2)
        int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
        auto& my_queue = noisy_eviction_queues[llc_index];

        // ========== [QUEUE CLEANUP] Remove old entries from queue ==========
        // Check front entry and remove if round-trip penalty elapsed
        if (!my_queue.empty()) {
          auto& front = my_queue.front();
          uint64_t elapsed = global_sim_cycle - front.cycle_sent;

        //   // Check if ready to remove from queue (full round-trip done)
          if (elapsed >= ROUND_TRIP_PENALTY) {
            // static int queue_cleanup_debug = 0;
            // if (queue_cleanup_debug < 10) {
            //   fmt::print("[QUEUE_CLEANUP] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} QueueSize:{} - Removed\n",
            //              llc_index, front.tag, front.channel_id, global_sim_cycle, elapsed, my_queue.size());
            //   queue_cleanup_debug++;
            // }
            my_queue.pop_front();
          }
        }

        uint64_t addr = way->address;
        uint32_t channel_id = get_dram_channel_id(addr);
        uint64_t tag = addr / 64;
        uint64_t cpu_mask = (1ULL << fill_mshr.cpu);

        auto& dir_table = global_directory_table[channel_id];
        auto it = std::find_if(dir_table.begin(), dir_table.end(), [tag](const DirectoryEntry& e) { return e.tag() == tag && e.valid(); });

#ifdef FSCALE_DIRECTORY_SCALING
        const bool has_directory_entry = it != dir_table.end() || global_directory_dummy_entries[channel_id] > 0;
#else
        const bool has_directory_entry = it != dir_table.end();
#endif
        if (has_directory_entry) {
          // Clear CPU bit first
          // it->clear_cpu_bit(cpu_mask);

          // NOISY_mshr. erase dir entry whether queue size is full or not
          // it->clear_cpu_bit(cpu_mask);

          // if (it->cpu_mask() == 0) {
          //   // All CPUs cleared - Direct deletion
          //   it->set_valid(false);
          //   // extern uint64_t TABLE_ENTRY_COUNT;
          //   // double occupancy_rate = (100.0 * dir_table.size() / TABLE_ENTRY_COUNT);
          //   dir_table.erase(it);
          //   // fmt::print("[DIRECT_DELETE] Tag:{:#x} CPU:{} Ch:{} Cycle:{} Occupancy:{:.2f}% - Entry deleted\n",
          //   //            tag, fill_mshr.cpu, channel_id, global_sim_cycle, occupancy_rate);
          // }

          // ✅ ADAPTIVE NOISY: Check LLC MSHR occupancy first
          // bool llc_mshr_has_room = (MSHR.size() < MSHR_SIZE * NOISY_MSHR_FULL_PERCENT);
          // bool llc_mshr_has_room = (MSHR.size() < MSHR_SIZE * 1.1);

          // // Debug: Print MSHR occupancy check
          // static int mshr_check_debug = 0;
          // if (mshr_check_debug < 20) {
          //   mshr_check_debug++;
          //   fmt::print("[MSHR_CHECK] LLC_{} Tag:{:#x} Cycle:{} MSHR:{}/{} ({:.1f}%) HasRoom:{} QueueSize:{}\n",
          //              llc_index, tag, global_sim_cycle, MSHR.size(), MSHR_SIZE, 
          //              (100.0 * MSHR.size() / MSHR_SIZE), llc_mshr_has_room, my_queue.size());
          // }
          
#ifdef COALESCING_PROFILING
          // ========== [EVICTION_PROFILING] Spatial Locality Analysis ==========
          static std::array<uint64_t, 27> gran_reuse = {0};
          static uint64_t total = 0;
          static uint64_t last_debug_cycle = 0;
          total++;
          
          // Base address 계산 (앞 부분이 같은지 체크)
          uint64_t curr_64B = addr >> 6;      // Cacheline number
          uint64_t curr_256B = addr >> 8;     // 256B block number
          uint64_t curr_1KB = addr >> 10;     // 1KB block number
          uint64_t curr_4KB = addr >> 12;     // 4KB page number
          uint64_t curr_64KB = addr >> 16;    // 64KB region number
          uint64_t curr_256KB = addr >> 18;   // 256KB region number
          uint64_t curr_1MB = addr >> 20;     // 1MB region number
          uint64_t curr_2MB = addr >> 21;     // 2MB huge page number
          uint64_t curr_16MB = addr >> 24;    // 16MB region number
          uint64_t curr_64MB = addr >> 26;    // 64MB region number
          uint64_t curr_256MB = addr >> 28;   // 256MB region number
          uint64_t curr_1GB = addr >> 30;     // 1GB region number
          uint64_t curr_4GB = addr >> 32;     // 4GB region number
          uint64_t curr_16GB = addr >> 34;    // 16GB region number
          uint64_t curr_64GB = addr >> 36;    // 64GB region number
          uint64_t curr_256GB = addr >> 38;   // 256GB region number
          uint64_t curr_1TB = addr >> 40;     // 1TB region number
          uint64_t curr_4TB = addr >> 42;     // 4TB region number
          uint64_t curr_16TB = addr >> 44;    // 16TB region number
          uint64_t curr_64TB = addr >> 46;    // 64TB region number
          uint64_t curr_256TB = addr >> 48;   // 256TB region number
          uint64_t curr_1PB = addr >> 50;     // 1PB region number
          uint64_t curr_4PB = addr >> 52;     // 4PB region number
          uint64_t curr_16PB = addr >> 54;    // 16PB region number
          uint64_t curr_64PB = addr >> 56;    // 64PB region number
          uint64_t curr_256PB = addr >> 58;   // 256PB region number
          uint64_t curr_1EB = addr >> 60;     // 1EB region number
          uint64_t curr_4EB = addr >> 62;     // 4EB region number

          // 각 granularity별로 한 번만 체크
          std::array<bool, 27> hit = {false};
          
          for (const auto& entry : my_queue) {
              uint64_t e_64B = entry.cacheline >> 6;
              uint64_t e_256B = entry.cacheline >> 8;
              uint64_t e_1KB = entry.cacheline >> 10;
              uint64_t e_4KB = entry.cacheline >> 12;
              uint64_t e_64KB = entry.cacheline >> 16;
              uint64_t e_256KB = entry.cacheline >> 18;
              uint64_t e_1MB = entry.cacheline >> 20;
              uint64_t e_2MB = entry.cacheline >> 21;
              uint64_t e_16MB = entry.cacheline >> 24;
              uint64_t e_64MB = entry.cacheline >> 26;
              uint64_t e_256MB = entry.cacheline >> 28;
              uint64_t e_1GB = entry.cacheline >> 30;
              uint64_t e_4GB = entry.cacheline >> 32;
              uint64_t e_16GB = entry.cacheline >> 34;
              uint64_t e_64GB = entry.cacheline >> 36;
              uint64_t e_256GB = entry.cacheline >> 38;
              uint64_t e_1TB = entry.cacheline >> 40;
              uint64_t e_4TB = entry.cacheline >> 42;
              uint64_t e_16TB = entry.cacheline >> 44;
              uint64_t e_64TB = entry.cacheline >> 46;
              uint64_t e_256TB = entry.cacheline >> 48;
              uint64_t e_1PB = entry.cacheline >> 50;
              uint64_t e_4PB = entry.cacheline >> 52;
              uint64_t e_16PB = entry.cacheline >> 54;
              uint64_t e_64PB = entry.cacheline >> 56;
              uint64_t e_256PB = entry.cacheline >> 58;
              uint64_t e_1EB = entry.cacheline >> 60;
              uint64_t e_4EB = entry.cacheline >> 62;
              
              // 같은 region에 속하는지 체크 (base가 같은지)
              if (!hit[0] && e_64B == curr_64B && entry.cacheline != addr) hit[0] = true;
              if (!hit[1] && e_256B == curr_256B && entry.cacheline != addr) hit[1] = true;
              if (!hit[2] && e_1KB == curr_1KB && entry.cacheline != addr) hit[2] = true;
              if (!hit[3] && e_4KB == curr_4KB && entry.cacheline != addr) hit[3] = true;
              if (!hit[4] && e_64KB == curr_64KB && entry.cacheline != addr) hit[4] = true;
              if (!hit[5] && e_256KB == curr_256KB && entry.cacheline != addr) hit[5] = true;
              if (!hit[6] && e_1MB == curr_1MB && entry.cacheline != addr) hit[6] = true;
              if (!hit[7] && e_2MB == curr_2MB && entry.cacheline != addr) hit[7] = true;
              if (!hit[8] && e_16MB == curr_16MB && entry.cacheline != addr) hit[8] = true;
              if (!hit[9] && e_64MB == curr_64MB && entry.cacheline != addr) hit[9] = true;
              if (!hit[10] && e_256MB == curr_256MB && entry.cacheline != addr) hit[10] = true;
              if (!hit[11] && e_1GB == curr_1GB && entry.cacheline != addr) hit[11] = true;
              if (!hit[12] && e_4GB == curr_4GB && entry.cacheline != addr) hit[12] = true;
              if (!hit[13] && e_16GB == curr_16GB && entry.cacheline != addr) hit[13] = true;
              if (!hit[14] && e_64GB == curr_64GB && entry.cacheline != addr) hit[14] = true;
              if (!hit[15] && e_256GB == curr_256GB && entry.cacheline != addr) hit[15] = true;
              if (!hit[16] && e_1TB == curr_1TB && entry.cacheline != addr) hit[16] = true;
              if (!hit[17] && e_4TB == curr_4TB && entry.cacheline != addr) hit[17] = true;
              if (!hit[18] && e_16TB == curr_16TB && entry.cacheline != addr) hit[18] = true;
              if (!hit[19] && e_64TB == curr_64TB && entry.cacheline != addr) hit[19] = true;
              if (!hit[20] && e_256TB == curr_256TB && entry.cacheline != addr) hit[20] = true;
              if (!hit[21] && e_1PB == curr_1PB && entry.cacheline != addr) hit[21] = true;
              if (!hit[22] && e_4PB == curr_4PB && entry.cacheline != addr) hit[22] = true;
              if (!hit[23] && e_16PB == curr_16PB && entry.cacheline != addr) hit[23] = true;
              if (!hit[24] && e_64PB == curr_64PB && entry.cacheline != addr) hit[24] = true;
              if (!hit[25] && e_256PB == curr_256PB && entry.cacheline != addr) hit[25] = true;
              if (!hit[26] && e_1EB == curr_1EB && entry.cacheline != addr) hit[26] = true;
          }

          // 카운트 업데이트 (각 granularity당 최대 1번)
          for (int g = 0; g < 27; g++) {
              if (hit[g]) gran_reuse[g]++;
          }

          // WQ occupancy tracking (every eviction)
          static uint64_t wq_occ_sum = 0;
          static uint64_t wq_occ_max_seen = 0;
          if (!upper_levels.empty() && upper_levels[0]) {
              std::size_t curr_wq_occ = upper_levels[0]->wq_occupancy();
              wq_occ_sum += curr_wq_occ;
              if (curr_wq_occ > wq_occ_max_seen) {
                  wq_occ_max_seen = curr_wq_occ;
              }
          }

          // 주기적 출력 (DEBUG_PRINT_INTERVAL 기반)
          if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
              last_debug_cycle = global_sim_cycle;
              
              // LLC 자체의 WQ occupancy profiling (upper_levels[0])
              std::size_t llc_wq_occ = 0;
              std::size_t llc_wq_max = 0;
              if (!upper_levels.empty() && upper_levels[0]) {
                  llc_wq_occ = upper_levels[0]->wq_occupancy();
                  llc_wq_max = upper_levels[0]->wq_size();
              }
              
              fmt::print("\n[EVICT_PROFILE] Cycle:{} Total evictions: {}\n", 
                         global_sim_cycle, total);
              fmt::print("[WQ_PROFILE] LLC WQ occupancy: {}/{} ({:.2f}%)\n",
                         llc_wq_occ, llc_wq_max, llc_wq_max > 0 ? 100.0 * llc_wq_occ / llc_wq_max : 0.0);
              fmt::print("[WQ_PROFILE] LLC WQ avg: {:.2f} | max_seen: {}\n",
                         total > 0 ? (double)wq_occ_sum / total : 0.0, wq_occ_max_seen);
              
              // Per-LLC queue profiling
              fmt::print("[NOISY_QUEUE_PROFILE] Per-LLC Queue Occupancy:\n");
              for (int i = 0; i < (NUM_CPUS+1)/2; i++) {
                  fmt::print("  LLC_{}: clean={}/{}", i, 
                             noisy_eviction_queues[i].size(), NOISY_EVICTION_QUEUE_SIZE);
#if ENABLE_NOISY_WRITE_QUEUE
                  fmt::print(" dirty={}/{}\n", 
                             noisy_write_queues[i].size(), NOISY_WRITE_QUEUE_SIZE);
#else
                  fmt::print("\n");
#endif
              }
              
              // Total queue summary
              std::size_t total_clean_queue = 0;
              std::size_t total_dirty_queue = 0;
              for (int i = 0; i < (NUM_CPUS+1)/2; i++) {
                  total_clean_queue += noisy_eviction_queues[i].size();
#if ENABLE_NOISY_WRITE_QUEUE
                  total_dirty_queue += noisy_write_queues[i].size();
#endif
              }
              fmt::print("[NOISY_QUEUE_TOTAL] clean={}/{} dirty={}/{}\n",
                         total_clean_queue, NOISY_EVICTION_QUEUE_SIZE * ((NUM_CPUS+1)/2),
                         total_dirty_queue, NOISY_WRITE_QUEUE_SIZE * ((NUM_CPUS+1)/2));
#if ENABLE_NOISY_WRITE_QUEUE
              fmt::print("[EVICTION_COUNT] clean={} dirty={} total={}\n",
                         global_clean_eviction_count, global_dirty_eviction_count,
                         global_clean_eviction_count + global_dirty_eviction_count);
#endif
              
              // Granularity hits (commented out)
              // fmt::print("Same region hits:\n");
              // const char* names[] = {"64B", "256B", "1KB", "4KB", "64KB", "256KB", "1MB", "2MB", 
              //                        "16MB", "64MB", "256MB", "1GB", "4GB", "16GB", "64GB", "256GB", 
              //                        "1TB", "4TB", "16TB", "64TB", "256TB", "1PB", "4PB", "16PB",
              //                        "64PB", "256PB", "1EB", "4EB"};
              // for (int g = 0; g < 27; g++) {
              //     fmt::print("  {}: {} hits ({:.2f}%)\n", 
              //                names[g], gran_reuse[g], 100.0 * gran_reuse[g] / total);
              // }
              fmt::print("\n");
          }
          // ================================================================
#endif

          // if (llc_mshr_has_room){
          // Queue full: Only apply penalty if LLC has room (adaptive NOISY)
          if (my_queue.size() >= NOISY_EVICTION_QUEUE_SIZE) {
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
            global_queue_full_stall_count++; // Increment stall counter (clean queue only)
#endif

#if ENABLE_NOISY_WRITE_QUEUE
            auto& my_write_queue = noisy_write_queues[llc_index];
            
            // Check if write queue has space to borrow
            if (my_write_queue.size() < NOISY_WRITE_QUEUE_SIZE) {
              // Borrow write queue space for clean eviction
              my_write_queue.emplace_back(addr, channel_id, cpu_mask, global_sim_cycle, true); // is_borrowed_clean=true
              global_clean_eviction_count++;
              global_borrowed_write_queue_count++;  // Count borrowed entries
              // fmt::print("[CLEAN_BORROWED] LLC_{} Tag:{:#x} → write_queue (borrowed) size:{}/{}\n",
              //            llc_index, addr/64, my_write_queue.size(), NOISY_WRITE_QUEUE_SIZE);
            } else {
#if defined(FSCALE_DIRECTORY_EVALUATION)
              // Both queues full. In one-shot mode, charge this MSHR once and
              // then let a still-full retry continue through the baseline
              // fallback path without inserting into either eviction queue.
#ifdef NOISY_QUEUE_FULL_ONE_SHOT
              if (!fill_mshr.noisy_queue_full_penalty_paid) {
                global_queue_full_stall_count++;
                global_both_queues_full_stall_count++;
                auto& mutable_fill = const_cast<mshr_type&>(fill_mshr);
                mutable_fill.noisy_queue_full_penalty_paid = true;
                mutable_fill.event_cycle = current_cycle + ROUND_TRIP_PENALTY;
                return false;
              }
              global_queue_full_one_shot_fallback_count++;
#else
              global_queue_full_stall_count++;
              global_both_queues_full_stall_count++;
              const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
              return false;
#endif
#else
              // Both queues full - stall
              global_both_queues_full_stall_count++;  // Both clean and write queues full
              const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
              return false;  // CRITICAL: Must return to prevent overflow
#endif
            }
#else
            // Original behavior: stall when clean queue full
#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef NOISY_QUEUE_FULL_ONE_SHOT
            if (!fill_mshr.noisy_queue_full_penalty_paid) {
              global_queue_full_stall_count++;
              auto& mutable_fill = const_cast<mshr_type&>(fill_mshr);
              mutable_fill.noisy_queue_full_penalty_paid = true;
              mutable_fill.event_cycle = current_cycle + ROUND_TRIP_PENALTY;
              return false;
            }
            global_queue_full_one_shot_fallback_count++;
#else
            global_queue_full_stall_count++;
            const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
            return false;
#endif
#else
            global_queue_full_stall_count++; // Increment stall counter (clean queue only)

            // Directly modify the passed MSHR entry (safe because it's from MSHR container)
            const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
            // Q_FULL_MSHR_NO_PENALTY annotate above line
            return false; // Stall this fill, retry next cycle
#endif
#endif
          } else {
            // Queue has space - insert normally
            // Always insert to queue for delayed deletion (cpu_mask check happens at erasure time)
            my_queue.emplace_back(addr, channel_id, cpu_mask, global_sim_cycle);
#if ENABLE_NOISY_WRITE_QUEUE
            global_clean_eviction_count++;  // Count clean evictions
#endif
          }

          // conservative_NOISY_mshr. erase dir entry when queue size is available.
          //            llc_index, tag, fill_mshr.cpu, channel_id, global_sim_cycle,
          //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE, it->cpu_mask());
        } else {
          // Directory miss - still insert to queue to maintain FIFO ordering
          // if (my_queue.size() >= NOISY_EVICTION_QUEUE_SIZE) {
          //   global_queue_full_stall_count++;
          //   return false;
          // }
          // my_queue.emplace_back(tag, channel_id, cpu_mask, global_sim_cycle);
          // fmt::print("[DIR_MISS_INSERT] LLC_{} Tag:{:#x} CPU:{} Ch:{} Cycle:{} QueueSize:{}\n",
          //            llc_index, tag, fill_mshr.cpu, channel_id, global_sim_cycle, my_queue.size());
        }
      }
#endif

#if (defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)) && ENABLE_NOISY_WRITE_QUEUE
      // ========== [NOISY_WRITE_QUEUE] Dirty Eviction Handling ==========
      if (NAME.find("LLC") != std::string::npos && way->dirty && !warmup) {
        int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
        auto& my_write_queue = noisy_write_queues[llc_index];

          // // ========== [QUEUE CLEANUP] Remove old entries from write queue ==========
    // if (!my_write_queue.empty()) {
    //   auto& front = my_write_queue.front();
    //   uint64_t elapsed = global_sim_cycle - front.cycle_sent;
    //   if (elapsed >= ROUND_TRIP_PENALTY) {
    //     my_write_queue.pop_front();
    //   }
    // }

        // Cleanup old entries
        if (!my_write_queue.empty()) {
          auto& front = my_write_queue.front();
          uint64_t elapsed = global_sim_cycle - front.cycle_sent;
          if (elapsed >= ROUND_TRIP_PENALTY) {
            my_write_queue.pop_front();
          }
        }

        uint64_t addr = way->address;
        uint32_t channel_id = get_dram_channel_id(addr);
        uint64_t cpu_mask = (1ULL << fill_mshr.cpu);

        // Check write queue full
        if (my_write_queue.size() >= NOISY_WRITE_QUEUE_SIZE) {
          global_write_queue_full_stall_count++;
          // const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
          // return false; // Stall dirty eviction
        }
        else{

          // Insert to write queue
        my_write_queue.emplace_back(addr, channel_id, cpu_mask, global_sim_cycle);
        global_dirty_eviction_count++;  // Count dirty evictions
        }

        
      }
#endif
      // ================================================================

#ifdef NOISY_WITH_FULL_PREDICTION
      // ========== [NOISY_WITH_PENALTY] Queue-based Directory Deletion ==========
      // warmup이 아닐떄 noisy clean eviction with penalty
      if (NAME.find("LLC") != std::string::npos && !way->dirty && !warmup) {
        extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

        // Determine which LLC this is (e.g., LLC_0 → 0, LLC_1 → 1, LLC_2 → 2)
        int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
        auto& my_queue = noisy_eviction_queues[llc_index];

        uint64_t addr = way->address;
        uint32_t channel_id = get_dram_channel_id(addr);
        uint64_t tag = addr / 64;
        uint64_t cpu_mask = (1ULL << fill_mshr.cpu);

        auto& dir_table = global_directory_table[channel_id];
        auto it = std::find_if(dir_table.begin(), dir_table.end(), [tag](const DirectoryEntry& e) { return e.tag() == tag && e.valid(); });

        if (it != dir_table.end()) {
          // Case 1: Last CPU holding this block
          if (it->cpu_mask() == 1) {
            // global_last_cpu_eviction++;  // Increment case 1 counter
            global_full_prediction_one_shared++; // Increment case 1 counter
            it->set_valid(false);                // ← invalid 시켜서 dir 자체 lru eviction을 막아놨음

            it->clear_cpu_bit(cpu_mask);

            // Clear CPU bit first
            // it->clear_cpu_bit(cpu_mask);
            // NOISY_mshr. erase dir entry whether queue size is full or not
            // it->clear_cpu_bit(cpu_mask);

            // if (it->cpu_mask() == 0) {
            //   // All CPUs cleared - Direct deletion
            //   it->set_valid(false);
            //   // extern uint64_t TABLE_ENTRY_COUNT;
            //   // double occupancy_rate = (100.0 * dir_table.size() / TABLE_ENTRY_COUNT);
            //   dir_table.erase(it);
            //   // fmt::print("[DIRECT_DELETE] Tag:{:#x} CPU:{} Ch:{} Cycle:{} Occupancy:{:.2f}% - Entry deleted\n",
            //   //            tag, fill_mshr.cpu, channel_id, global_sim_cycle, occupancy_rate);
            // }

            // Queue full: Check all entries for shared blocks and replace them
            if (my_queue.size() >= 2) {
              int removed_count = 0;

              // Check all queue entries to see if they became shared (cpu_mask > 1)
              for (auto it_queue = my_queue.begin(); it_queue != my_queue.end();) {
                auto& queue_entry = *it_queue;
                auto& dir_table_check = global_directory_table[queue_entry.channel_id];
                auto dir_it_check = std::find_if(dir_table_check.begin(), dir_table_check.end(),
                                                 [tag_check = queue_entry.cacheline / 64](const DirectoryEntry& e) { return e.tag() == tag_check; });

                // If directory entry exists and became shared (cpu_mask has more than 1 bit set)

                if (dir_it_check != dir_table_check.end() && __builtin_popcountll(dir_it_check->cpu_mask()) >= 1) {
                  // Restore valid bit (it was set to false when inserted to prevent LRU eviction)
                  dir_it_check->set_valid(true);

                  // Remove from queue
                  it_queue = my_queue.erase(it_queue);
                  removed_count++;
                  global_queue_replacement_count++;
                } else {
                  ++it_queue;
                }
              }

              // If we freed up space, insert new entry
              if (removed_count > 0) {
                my_queue.emplace_back(addr, channel_id, cpu_mask, global_sim_cycle);
                global_full_prediction_insertion++;
              } else {
                // No shared entries found to replace, stall
                global_queue_full_stall_count++;
                const_cast<mshr_type&>(fill_mshr).event_cycle = current_cycle + ROUND_TRIP_PENALTY;
                return false; // Stall this fill, retry next cycle
              }
            } else {
              // Queue has space, insert normally
              my_queue.emplace_back(addr, channel_id, cpu_mask, global_sim_cycle);
              global_full_prediction_insertion++;
            }

            // Queue insertion is now handled in the if-else block above
            // it->clear_cpu_bit(cpu_mask);
            // if(it->cpu_mask() == 0) {
            //       my_queue.emplace_back(tag, channel_id, cpu_mask, global_sim_cycle, true);
            // }
            // else{
            //       my_queue.emplace_back(tag, channel_id, cpu_mask, global_sim_cycle,false);

            // }
            // fmt::print("[QUEUE_INSERT] LLC_{} Tag:{:#x} CPU:{} Ch:{} Cycle:{} QueueSize:{}/{} Remaining:{:08b}\n",
            //            llc_index, tag, fill_mshr.cpu, channel_id, global_sim_cycle,
            //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE, it->cpu_mask());
          } else {
            // Case 3: Multiple CPUs still holding this block
            global_prediction_cpu_shared_more_than_two++; // Increment case 3 counter
          }
        } else {
          // Directory miss - still insert to queue to maintain FIFO ordering
          // if (my_queue.size() >= NOISY_EVICTION_QUEUE_SIZE) {
          //   global_queue_full_stall_count++;
          //   return false;
          // }
          // my_queue.emplace_back(tag, channel_id, cpu_mask, global_sim_cycle);
          // fmt::print("[DIR_MISS_INSERT] LLC_{} Tag:{:#x} CPU:{} Ch:{} Cycle:{} QueueSize:{}\n",
          //            llc_index, tag, fill_mshr.cpu, channel_id, global_sim_cycle, my_queue.size());
        }
      }
      // ================================================================
#endif
    }

    //
    if (way->valid && way->dirty) {
      request_type writeback_packet;

      writeback_packet.cpu = fill_mshr.cpu;
      writeback_packet.address = way->address;
      // writeback_packet.address = fill_mshr.address;
      writeback_packet.data = way->data;
      writeback_packet.instr_id = fill_mshr.instr_id;
      writeback_packet.ip = 0;
      writeback_packet.type = access_type::WRITE;
      writeback_packet.pf_metadata = way->pf_metadata;
      writeback_packet.response_requested = false;

      // if (NAME.find("LLC") != std::string::npos) {
      // fmt::print("[{}] {} evict address: {:#x} v_address: {:#x} prefetch_metadata: {}\n", NAME, __func__, writeback_packet.address,
      // writeback_packet.v_address,
      //  fill_mshr.pf_metadata);
      // }

      //  fmt::print("[{}] \n",NAME);

      if constexpr (champsim::debug_print) {
        fmt::print("[{}] {} evict address: {:#x} v_address: {:#x} prefetch_metadata: {}\n", NAME, __func__, writeback_packet.address,
                   writeback_packet.v_address, fill_mshr.pf_metadata);
      }

      // inclusive
      success = lower_level->add_wq(writeback_packet);

      /* Won Hur(20241218) : Non-Inclusive cache (LLC) */
      // if (NAME.find("LLC") != std::string::npos) {
      //   if constexpr (champsim::debug_print) {
      //     fmt::print("No evict propagation for LLC!\n");
      //   }
      // } else {
      // success = lower_level->add_wq(writeback_packet);
      // }
    }

    if (success) {
      auto evicting_address = (ever_seen_data ? way->address : way->v_address) & ~champsim::bitmask(match_offset_bits ? 0 : OFFSET_BITS);

      if (way->prefetch)
        ++sim_stats.pf_useless;

      if (fill_mshr.type == access_type::PREFETCH)
        ++sim_stats.pf_fill;

      *way = BLOCK{fill_mshr};

      metadata_thru = impl_prefetcher_cache_fill(pkt_address, get_set_index(fill_mshr.address), way_idx, fill_mshr.type == access_type::PREFETCH,
                                                 evicting_address, metadata_thru);
      impl_update_replacement_state(fill_mshr.cpu, get_set_index(fill_mshr.address), way_idx, fill_mshr.address, fill_mshr.ip, evicting_address,
                                    champsim::to_underlying(fill_mshr.type), false);

      way->pf_metadata = metadata_thru;
    }
  } else {

    // Bypass
    assert(fill_mshr.type != access_type::WRITE);

    metadata_thru =
        impl_prefetcher_cache_fill(pkt_address, get_set_index(fill_mshr.address), way_idx, fill_mshr.type == access_type::PREFETCH, 0, metadata_thru);
    impl_update_replacement_state(fill_mshr.cpu, get_set_index(fill_mshr.address), way_idx, fill_mshr.address, fill_mshr.ip, 0,
                                  champsim::to_underlying(fill_mshr.type), false);
  }

  if (success) {
    // COLLECT STATS
    sim_stats.total_miss_latency += current_cycle - (fill_mshr.cycle_enqueued + 1);

    response_type response{fill_mshr.address, fill_mshr.v_address, fill_mshr.data, metadata_thru, fill_mshr.instr_depend_on_me};
    for (auto ret : fill_mshr.to_return)
      ret->push_back(response);
  }

  return success;
}

bool CACHE::try_hit(const tag_lookup_type& handle_pkt)
{
  cpu = handle_pkt.cpu;

  // access cache
  auto [set_begin, set_end] = get_set_span(handle_pkt.address);
  auto way = std::find_if(set_begin, set_end,
                          [match = handle_pkt.address >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) { return (entry.address >> shamt) == match; });
  const auto hit = (way != set_end);
  const auto useful_prefetch = (hit && way->prefetch && !handle_pkt.prefetch_from_this);

  // if (hit && current_cycle % 10000 == 0) {
  //   fmt::print("[DEBUG] Cache HIT | Addr: 0x{:x} | CPU: {} | Level: {} | Set: {} | Way: {}\n", handle_pkt.address, handle_pkt.cpu, NAME,
  //              get_set_index(handle_pkt.address), std::distance(set_begin, way));
  // }

  if constexpr (champsim::debug_print) {
    fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} data: {:#x} set: {} way: {} ({}) type: {} cycle: {}\n", NAME, __func__,
               handle_pkt.instr_id, handle_pkt.address, handle_pkt.v_address, handle_pkt.data, get_set_index(handle_pkt.address), std::distance(set_begin, way),
               hit ? "HIT" : "MISS", access_type_names.at(champsim::to_underlying(handle_pkt.type)), current_cycle);
  }

  // update prefetcher on load instructions and prefetches from upper levels
  auto metadata_thru = handle_pkt.pf_metadata;
  if (should_activate_prefetcher(handle_pkt)) {
    uint64_t pf_base_addr = (virtual_prefetch ? handle_pkt.v_address : handle_pkt.address) & ~champsim::bitmask(match_offset_bits ? 0 : OFFSET_BITS);
    metadata_thru = impl_prefetcher_cache_operate(pf_base_addr, handle_pkt.ip, hit, useful_prefetch, champsim::to_underlying(handle_pkt.type), metadata_thru);
  }

  if (hit) {
    ++sim_stats.hits[champsim::to_underlying(handle_pkt.type)][handle_pkt.cpu];

    // update replacement policy
    const auto way_idx = static_cast<std::size_t>(std::distance(set_begin, way)); // cast protected by earlier assertion
    impl_update_replacement_state(handle_pkt.cpu, get_set_index(handle_pkt.address), way_idx, way->address, handle_pkt.ip, 0,
                                  champsim::to_underlying(handle_pkt.type), true);

    response_type response{handle_pkt.address, handle_pkt.v_address, way->data, metadata_thru, handle_pkt.instr_depend_on_me};
    for (auto ret : handle_pkt.to_return)
      ret->push_back(response);

    way->dirty |= (handle_pkt.type == access_type::WRITE);

    // update prefetch stats and reset prefetch bit
    if (useful_prefetch) {
      ++sim_stats.pf_useful;
      way->prefetch = false;
    }
  }

  return hit;
}

bool CACHE::handle_miss(const tag_lookup_type& handle_pkt)
{
  // if(current_cycle % 10000==0){

  //   fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} type: {} local_prefetch: {} cycle: {}\n", NAME, __func__,
  //     handle_pkt.instr_id, handle_pkt.address, handle_pkt.v_address,
  //     access_type_names.at(champsim::to_underlying(handle_pkt.type)), handle_pkt.prefetch_from_this, current_cycle);
  //   }

  if constexpr (champsim::debug_print) {
    fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} type: {} local_prefetch: {} cycle: {}\n", NAME, __func__, handle_pkt.instr_id,
               handle_pkt.address, handle_pkt.v_address, access_type_names.at(champsim::to_underlying(handle_pkt.type)), handle_pkt.prefetch_from_this,
               current_cycle);
  }

  // if (NAME.find("LLC") != std::string::npos) {  // "LLC"가 포함된 경우만 출력
  //     fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} type: {} local_prefetch: {} cycle: {}\n",
  //                NAME, __func__, handle_pkt.instr_id, handle_pkt.address, handle_pkt.v_address,
  //                access_type_names.at(champsim::to_underlying(handle_pkt.type)), handle_pkt.prefetch_from_this, current_cycle);
  // }

  // if (handle_pkt.address == 0) {
  //   fmt::print("[CACHE] ERROR! Empty address received | instr_id: {} | v_address: {:#x} | p_address_hook: {:#x} | cycle: {}\n", handle_pkt.instr_id,
  //              handle_pkt.v_address, handle_pkt.p_address_hook, current_cycle);
  // }

  mshr_type to_allocate{handle_pkt, current_cycle};

  cpu = handle_pkt.cpu;

  // check mshr
  auto mshr_entry = std::find_if(std::begin(MSHR), std::end(MSHR), [match = handle_pkt.address >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) {
    return (entry.address >> shamt) == match;
  });
  
#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
  // Count only non-penalty-delayed entries toward MSHR limit
  auto real_mshr_count = std::count_if(std::begin(MSHR), std::end(MSHR), [](const auto& entry) {
    return !entry.penalty_delayed;
  });
  bool mshr_full = (real_mshr_count >= MSHR_SIZE);
  
  // Check if Virtual MSHR is helping (Physical would be full but Virtual allows)
  bool physical_would_be_full = (MSHR.size() >= MSHR_SIZE);
  if (!mshr_full && physical_would_be_full) {
    extern uint64_t global_virtual_mshr_allowed_count;
    global_virtual_mshr_allowed_count++;
  }
#else
  bool mshr_full = (MSHR.size() == MSHR_SIZE);
#endif

  //   if (MSHR.size() >= MSHR_SIZE) {
  //     fmt::print("[DEBUG_MEM_STALL] CPU {} | MSHR Full MSHR.size {}, MSHR_SIZE: {} - Stalling at Cycle {}\n", cpu,MSHR.size(),MSHR_SIZE , global_sim_cycle);
  // }

  if (mshr_entry != MSHR.end()) // miss already inflight
  {
    if (mshr_entry->type == access_type::PREFETCH && handle_pkt.type != access_type::PREFETCH) {
      // Mark the prefetch as useful
      if (mshr_entry->prefetch_from_this)
        ++sim_stats.pf_useful;
    }

    *mshr_entry = mshr_type::merge(*mshr_entry, to_allocate);
  } else {
    if (mshr_full) { // not enough MSHR resource
      // fmt::print("[DEBUG_MSHR_FULL] {} MSHR is full! Size: {} | MSHR_SIZE: {} | Cycle: {}\n",NAME, MSHR.size(), MSHR_SIZE, current_cycle);
      if constexpr (champsim::debug_print) {
        fmt::print("[{}] {} MSHR full\n", NAME, __func__);
      }

      return false; // TODO should we allow prefetches anyway if they will not be filled to this level?
    }

    request_type fwd_pkt;

    fwd_pkt.asid[0] = handle_pkt.asid[0];
    fwd_pkt.asid[1] = handle_pkt.asid[1];
    fwd_pkt.type = (handle_pkt.type == access_type::WRITE) ? access_type::RFO : handle_pkt.type;
    fwd_pkt.pf_metadata = handle_pkt.pf_metadata;
    fwd_pkt.cpu = handle_pkt.cpu;

    fwd_pkt.address = handle_pkt.address;
    fwd_pkt.v_address = handle_pkt.v_address;
    fwd_pkt.data = handle_pkt.data;
    fwd_pkt.instr_id = handle_pkt.instr_id;
    fwd_pkt.ip = handle_pkt.ip;
    fwd_pkt.p_address_hook = handle_pkt.p_address_hook; // by_mj
    // fmt::print("[DEBUG] Forwarding packet - p_address_hook: {:#x}, v_address: {:#x}, address: {:#x}\n",
    // fwd_pkt.p_address_hook, fwd_pkt.v_address, fwd_pkt.address);

    fwd_pkt.instr_depend_on_me = handle_pkt.instr_depend_on_me;
    fwd_pkt.response_requested = (!handle_pkt.prefetch_from_this || !handle_pkt.skip_fill);

    bool success;
    if (prefetch_as_load || handle_pkt.type != access_type::PREFETCH) {

      // fmt::print("[DEBUG] Forwarding packet - p_address_hook: {:#x}, v_address: {:#x}, address: {:#x}, current_cycle: {}, success_value: {} \n",
      //   fwd_pkt.p_address_hook, fwd_pkt.v_address, fwd_pkt.address,current_cycle,success);

      // if (fwd_pkt.address != 0) {
      //   success = lower_level->add_rq(fwd_pkt);

      // }

      success = lower_level->add_rq(fwd_pkt);

    } else
      success = lower_level->add_pq(fwd_pkt);

    if (!success) {
      // fmt::print("[DEBUG_MISS] lower_level->add_rq() or add_pq() FAILED! Cycle: {}\n", current_cycle);
      fmt::print("[DEBUG_LOWER] lower_level RQ size: {} | MSHR size: {} | MSHR occupancy: {} | PQ size: {} | Cycle: {}\n", lower_level->rq_occupancy(),
                 MSHR.size(), MSHR_SIZE, lower_level->pq_occupancy(), current_cycle);

      if constexpr (champsim::debug_print) {
        fmt::print("[{}] {} could not send to lower\n", NAME, __func__);
      }

      return false;
    }

    // Allocate an MSHR
    // fmt::print("[DEBUG]: fwd_pkt.response_requested: {} \n", fwd_pkt.response_requested);

    if (fwd_pkt.response_requested) {
      MSHR.push_back(to_allocate);
      MSHR.back().pf_metadata = fwd_pkt.pf_metadata;
      
#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
      // Debug: Print when adding entry to full or near-full MSHR
      if (NAME.find("LLC") != std::string::npos && MSHR.size() >= 32) {
        auto penalty_cnt = std::count_if(std::begin(MSHR), std::end(MSHR), [](const auto& e) {
          return e.penalty_delayed;
        });
        auto real_cnt = MSHR.size() - penalty_cnt;
        // fmt::print("[MSHR_ADD] {} | Total:{} | Real:{} | Penalty:{} | Addr:{:#x} | Cycle:{}\n",
        //            NAME, MSHR.size(), real_cnt, penalty_cnt, to_allocate.address, current_cycle);
      }
#endif
    }
  }

  ++sim_stats.misses[champsim::to_underlying(handle_pkt.type)][handle_pkt.cpu];

  return true;
}

bool CACHE::handle_write(const tag_lookup_type& handle_pkt)
{
  // fmt::print("@@@@@@@@@@@@@@@@@@@@@@@\n");

  // fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} type: {} local_prefetch: {} cycle: {}\n", NAME, __func__, handle_pkt.instr_id,
  //            handle_pkt.address, handle_pkt.v_address, access_type_names.at(champsim::to_underlying(handle_pkt.type)), handle_pkt.prefetch_from_this,
  //            current_cycle);

  if constexpr (champsim::debug_print) {
    fmt::print("[{}] {} instr_id: {} address: {:#x} v_address: {:#x} type: {} local_prefetch: {} cycle: {}\n", NAME, __func__, handle_pkt.instr_id,
               handle_pkt.address, handle_pkt.v_address, access_type_names.at(champsim::to_underlying(handle_pkt.type)), handle_pkt.prefetch_from_this,
               current_cycle);
  }

  inflight_writes.emplace_back(handle_pkt, current_cycle);
  inflight_writes.back().event_cycle = current_cycle + (warmup ? 0 : FILL_LATENCY);
  // inflight_writes.back().event_cycle = current_cycle + (warmup ? 1 : FILL_LATENCY);

  ++sim_stats.misses[champsim::to_underlying(handle_pkt.type)][handle_pkt.cpu];

  return true;
}

template <bool UpdateRequest>
auto CACHE::initiate_tag_check(champsim::channel* ul)
{
  return [cycle = current_cycle + (warmup ? 0 : HIT_LATENCY), ul](const auto& entry) {
    // return [cycle = current_cycle + (warmup ? 1 : HIT_LATENCY), ul](const auto& entry) {
    CACHE::tag_lookup_type retval{entry};
    retval.event_cycle = cycle;

    if constexpr (UpdateRequest) {
      if (entry.response_requested)
        retval.to_return = {&ul->returned};
    }

    if constexpr (champsim::debug_print) {
      fmt::print("[TAG] initiate_tag_check instr_id: {} address: {:#x} v_address: {:#x} type: {} response_requested: {} event: {}\n", retval.instr_id,
                 retval.address, retval.v_address, access_type_names.at(champsim::to_underlying(retval.type)), !std::empty(retval.to_return),
                 retval.event_cycle);
    }

    return retval;
  };
}

long CACHE::operate()
{
  long progress{0};

#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
  // ========== [VIRTUAL_MSHR] Move penalty-delayed entries to virtual MSHR ==========
  auto penalty_it = std::find_if(std::begin(MSHR), std::end(MSHR),
                                  [](const auto& entry) { return entry.penalty_delayed; });
  
  while (penalty_it != std::end(MSHR)) {
    // Move to virtual MSHR
    virtual_mshr.push_back(*penalty_it);
    
    if (NAME.find("LLC") != std::string::npos) {
      // fmt::print("[VIRTUAL_MOVE] {} | Addr:{:#x} | MSHR:{} → Virtual:{} | Cycle:{}\n",
      //            NAME, penalty_it->address, MSHR.size(), virtual_mshr.size(), current_cycle);
    }
    
    // Remove from regular MSHR
    MSHR.erase(penalty_it);
    
    // Find next penalty entry
    penalty_it = std::find_if(std::begin(MSHR), std::end(MSHR),
                               [](const auto& entry) { return entry.penalty_delayed; });
  }
  
  // ========== [VIRTUAL_MSHR] Process virtual MSHR entries ==========
  // Check if any virtual MSHR entries are ready to be processed
  auto virtual_ready_it = std::find_if(std::begin(virtual_mshr), std::end(virtual_mshr),
                                       [cycle = current_cycle](const auto& entry) {
                                         return entry.event_cycle <= cycle;
                                       });
  
  if (virtual_ready_it != std::end(virtual_mshr)) {
    // Move back to regular MSHR for processing
    MSHR.push_back(*virtual_ready_it);
    MSHR.back().penalty_delayed = false;  // Clear penalty flag
    
    if (NAME.find("LLC") != std::string::npos) {
      // fmt::print("[VIRTUAL_RETURN] {} | Addr:{:#x} | VirtualSize:{} | MSHR_Size:{} | Cycle:{}\n",
      //            NAME, virtual_ready_it->address, virtual_mshr.size(), MSHR.size(), current_cycle);
    }
    
    virtual_mshr.erase(virtual_ready_it);
  }
#endif

  // //cache_every_cycle_Noisy_eviction_Qsize
#ifdef NOISY_WITH_PENALTY
  // ========== [NOISY_WITH_PENALTY] Process Directory Erase Every Cycle ==========
  if (NAME.find("LLC") != std::string::npos && !warmup) {
    extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

    // Determine which LLC this is (e.g., LLC_0 → 0, LLC_1 → 1, LLC_2 → 2)
    int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
    auto& my_queue = noisy_eviction_queues[llc_index];


    //     // ========== [QUEUE CLEANUP] Remove old entries from write queue ==========
    // if (!my_queue.empty()) {
    //   auto& front = my_queue.front();
    //   uint64_t elapsed = global_sim_cycle - front.cycle_sent;
    //   if (elapsed >= ROUND_TRIP_PENALTY*2) {
    //     my_queue.pop_front();
    //   }
    // }


    // ========== [PARALLEL DIRECTORY ERASE] Process all entries at half round-trip ==========
    // Check all entries in queue and erase directory if elapsed >= 324 cycles
    for (auto& entry : my_queue) {
      if (!entry.dir_erased) {
        uint64_t elapsed = global_sim_cycle - entry.cycle_sent;
        uint64_t target_cycle = ROUND_TRIP_PENALTY / 2;

        // Allow ±50 cycle tolerance around target (274~374 cycles for 324 target)
        // if (elapsed >= (target_cycle - 50) && elapsed <= (target_cycle + 50)) {
        if (elapsed >= target_cycle) {
          auto& dir_table = global_directory_table[entry.channel_id];
          auto dir_it = std::find_if(dir_table.begin(), dir_table.end(), [tag = entry.cacheline / 64](const DirectoryEntry& e) { return e.tag() == tag; });

          if (dir_it != dir_table.end()) {
            // Clear the CPU bit for this eviction
            dir_it->clear_cpu_bit(entry.cpu_mask);

            // Only erase if all CPUs cleared (cpu_mask == 0)
            if (dir_it->cpu_mask() == 0) {
              dir_table.erase(dir_it);
              entry.dir_erased = true;
              global_noisy_dir_erase++; // Increment directory erase counter
              // fmt::print("[DIR_ERASE] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} QueueSize:{}/{} - Erased\n",
              //            llc_index, entry.cacheline / 64, entry.channel_id, global_sim_cycle, elapsed,
              //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE);
            } else {
              // CPUs still using, mark as processed but don't erase
              entry.dir_erased = true;
              // fmt::print("[DIR_SKIP] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} Remaining:{:08b} - Skipped\n",
              //            llc_index, entry.tag, entry.channel_id, global_sim_cycle, elapsed, dir_it->cpu_mask());
            }
#ifdef FSCALE_DIRECTORY_SCALING
          } else if (directory_consume_dummy(entry.channel_id)) {
            entry.dir_erased = true;
            global_noisy_dir_erase++;
            global_dummy_buffer_evictions++;
#endif
          } else {
            // Directory entry not found (already deleted or never existed)
            entry.dir_erased = true;
            // fmt::print("[DIR_MISS] LLC_{} Tag:{:#x} Ch:{} Cycle:{} - Not found\n",
            //            llc_index, entry.tag, entry.channel_id, global_sim_cycle);
          }
        }
      }
    }
  }
  // ================================================================
#endif

#if (defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)) && ENABLE_NOISY_WRITE_QUEUE
  // ========== [NOISY_WRITE_QUEUE] Process Dirty Eviction Queue Every Cycle ==========
  if (NAME.find("LLC") != std::string::npos && !warmup) {
    extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

    int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
    auto& my_write_queue = noisy_write_queues[llc_index];

    // ========== [QUEUE CLEANUP] Remove old entries from write queue ==========
    if (!my_write_queue.empty()) {
      auto& front = my_write_queue.front();
      uint64_t elapsed = global_sim_cycle - front.cycle_sent;
      if (elapsed >= ROUND_TRIP_PENALTY) {
        my_write_queue.pop_front();
      }
    }

    // ========== [PARALLEL DIRECTORY ERASE] Process borrowed clean entries only ==========
    // Note: Real dirty evictions don't need directory erase (writeback = exclusive ownership)
    for (auto& entry : my_write_queue) {
      // Only process borrowed clean entries
      if (entry.is_borrowed_clean && !entry.dir_erased) {
        uint64_t elapsed = global_sim_cycle - entry.cycle_sent;
        uint64_t target_cycle = ROUND_TRIP_PENALTY / 2;

        // Allow ±50 cycle tolerance around target
        if (elapsed >= (target_cycle - 50) && elapsed <= (target_cycle + 50)) {
          auto& dir_table = global_directory_table[entry.channel_id];
          auto dir_it = std::find_if(dir_table.begin(), dir_table.end(), 
                                      [tag = entry.cacheline / 64](const DirectoryEntry& e) { 
                                        return e.tag() == tag; 
                                      });

          if (dir_it != dir_table.end()) {
            // Borrowed clean entry: handle like clean eviction (check cpu_mask)
            dir_it->clear_cpu_bit(entry.cpu_mask);
            
            if (dir_it->cpu_mask() == 0) {
              dir_table.erase(dir_it);
              entry.dir_erased = true;
              // global_noisy_dir_erase++; // Increment directory erase counter
              global_noisy_dir_erase++;
              // fmt::print("[BORROWED_CLEAN_ERASE] LLC_{} Tag:{:#x} Ch:{} Cycle:{} - Erased\n",
              //            llc_index, entry.cacheline/64, entry.channel_id, global_sim_cycle);
            } else {
              // CPUs still using, mark as processed
              entry.dir_erased = true;
              // fmt::print("[BORROWED_CLEAN_SKIP] LLC_{} Tag:{:#x} Ch:{} Remaining:{:08b}\n",
              //            llc_index, entry.cacheline/64, entry.channel_id, dir_it->cpu_mask());
            }
#ifdef FSCALE_DIRECTORY_SCALING
          } else if (directory_consume_dummy(entry.channel_id)) {
            entry.dir_erased = true;
            global_noisy_dir_erase++;
            global_dummy_buffer_evictions++;
#endif
          } else {
            // Directory entry not found
            entry.dir_erased = true;
          }
        }
      }
    }
  }
  // ================================================================
#endif

#ifdef NOISY_WITH_FULL_PREDICTION
  // ========== [NOISY_WITH_PENALTY] Process Eviction Queue Every Cycle ==========
  if (NAME.find("LLC") != std::string::npos && !warmup) {
    extern std::array<std::vector<DirectoryEntry>, DRAM_CHANNELS> global_directory_table;

    // Determine which LLC this is (e.g., LLC_0 → 0, LLC_1 → 1, LLC_2 → 2)
    int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
    auto& my_queue = noisy_eviction_queues[llc_index];

    // Process only the front entry (oldest) - FIFO queue for removal
    if (!my_queue.empty()) {
      auto& front = my_queue.front();
      uint64_t elapsed = global_sim_cycle - front.cycle_sent;

      // Check if ready to remove from queue (full round-trip done)
      if (elapsed >= ROUND_TRIP_PENALTY) {
        // fmt::print("[QUEUE_REMOVE] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} QueueSize:{}/{} - Removed\n",
        //            llc_index, front.tag, front.channel_id, global_sim_cycle, elapsed,
        //            my_queue.size(), NOISY_EVICTION_QUEUE_SIZE);
        my_queue.pop_front();
      }
    }

    // ========== [PARALLEL DIRECTORY ERASE] Process all entries at half round-trip ==========
    // Check all entries in queue and erase directory if elapsed >= 324 cycles
    for (auto& entry : my_queue) {
      if (!entry.dir_erased) {
        uint64_t elapsed = global_sim_cycle - entry.cycle_sent;
        uint64_t target_cycle = ROUND_TRIP_PENALTY / 2;

        // Allow ±50 cycle tolerance around target (274~374 cycles for 324 target)
        if (elapsed >= (target_cycle - 50) && elapsed <= (target_cycle + 50)) {
          auto& dir_table = global_directory_table[entry.channel_id];
          auto dir_it = std::find_if(dir_table.begin(), dir_table.end(), [tag = entry.cacheline / 64](const DirectoryEntry& e) { return e.tag() == tag; });

          if (dir_it != dir_table.end()) {
            // Clear the CPU bit for this eviction
            dir_it->clear_cpu_bit(entry.cpu_mask);

            // Check cpu_mask before deletion for debugging
            if (dir_it->cpu_mask() == 0) {
              // fmt::print("[DIR_ERASE_ZERO] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} cpu_mask:0 - Deleting\n",
              //  llc_index, entry.tag, entry.channel_id, global_sim_cycle, elapsed);
                      
              global_noisy_dir_erase_candidate_zero++; // Increment zero cpu_mask counter
        
              // Only erase when cpu_mask is zero
              dir_table.erase(dir_it);
              entry.dir_erased = true;
              if (!entry.print_once) {
                global_noisy_dir_erase++; // Increment directory erase counter
                entry.print_once = true;  // Mark as printed to prevent repeated counting
              }
            } else {
              entry.dir_erased = true;

              if (!entry.print_once) {
                // fmt::print("[DIR_ERASE_NONZERO] LLC_{} Tag:{:#x} Ch:{} Cycle:{} Elapsed:{} cpu_mask:{:08b} - NOT deleting\n", llc_index, entry.tag,
                          //  entry.channel_id, global_sim_cycle, elapsed, dir_it->cpu_mask());
                global_noisy_dir_erase_candidate_nonzero++; // Increment non-zero cpu_mask counter
                entry.print_once = true;                    // Mark as printed to prevent repeated counting
              }
            }

          } else {
            // Directory entry not found (already deleted or never existed)
            entry.dir_erased = true;
            // fmt::print("[DIR_MISS] LLC_{} Tag:{:#x} Ch:{} Cycle:{} - Not found\n",
            //            llc_index, entry.tag, entry.channel_id, global_sim_cycle);
          }
        }
      }
    }
  }
  // ================================================================
#endif

  if (NAME.find("LLC") != std::string::npos) {
    for (int i = 0; i < DRAM_CHANNELS; ++i) {
      if (!eviction_queue[i].empty()) {
        // 큐의 첫 번째 entry를 가져옴
        EvictionMessage evicted_entry = eviction_queue[i].front();

        uint64_t evicted_p_addr_tag = evicted_entry.evicted_p_address;
        uint64_t evicted_v_addr = evicted_entry.evicted_v_address;
        uint64_t evicted_cpu_mask = evicted_entry.cpu_bitmask;
        uint64_t request_cycle = evicted_entry.request_cycle;

        // Determine which LLC this is (e.g., LLC_2 → 2) 4th character
        int llc_index = std::stoi(NAME.substr(NAME.find("LLC_") + 4));

        // Check if this LLC is responsible for any of the CPUs in cpu_bitmask
        bool relevant = false;
        for (int cpu = 0; cpu < NUM_CPUS; ++cpu) {
          if ((evicted_cpu_mask >> cpu) & 1) {
            if ((cpu / 2) == llc_index) {
              relevant = true;
              // break; 이걸 주석함으로써 10000001 이렇게 1이 두개 이상인 LLC도 다 선택이 됨.
            }
          }
        }

        // cpu mask를 보고 해당 캐시만 처리 ex) cpu0 -> LLC 0
        if (relevant) {

          // 조건 체크: global_sim_cycle이 request_cycle보다 648 사이클 이상 크다면 왕복 648cycle, 편도 324cycle
          if (global_sim_cycle - request_cycle >= (ROUND_TRIP_PENALTY / 2)) {
            // ✅ Step 2: 해당 eviction address가 캐시에 있는지 확인
            auto [set_begin, set_end] = get_set_span(evicted_p_addr_tag);
            // auto block_it = std::find_if(set_begin, set_end,
            //  [&](const BLOCK& block) { return block.valid && (block.address >> OFFSET_BITS) == (evicted_p_addr_tag >> OFFSET_BITS); });
            // 어차피 64 나뉘어서 도착함.
            auto block_it =
                std::find_if(set_begin, set_end, [&](const BLOCK& block) { return block.valid && (block.address >> OFFSET_BITS) == (evicted_p_addr_tag); });

            // fmt::print("[{}] Checking evicted_p_addr_tag: {:#x}\n", NAME, evicted_p_addr_tag);

            if (block_it != set_end) {
              // ✅ Step 3: 블록 무효화 (Eviction 수행)
              block_it->valid = false;

              // 이거 가끔 뜨는거 확인했음. evict hit.
              // fmt::print("[Invalidation][CACHE_EVICT_HIT] [{}] Evicted from cache | Set: {} | Way: {} | p_addr: {:#x} | CPU Mask: {:08b}, global_sim_cycle
              // {}, "
              //            "request_cycle {}, {}\n",
              //            NAME, get_set_index(evicted_p_addr_tag), std::distance(set_begin, block_it), evicted_p_addr_tag, evicted_cpu_mask, global_sim_cycle,
              //            request_cycle, OFFSET_BITS);
            } else {
              // fmt::print("[Invalidation][CACHE_EVICT_MISS] Address not found in cache | p_addr: {:#x}, CPU Mask: {:08b}, global_sim_cycle {}, request_cycle
              // {}\n", evicted_p_addr_tag, evicted_cpu_mask, global_sim_cycle, request_cycle);
            }

            // entry를 pop하고 디버그 출력
            eviction_queue[i].pop();
          }
          // fmt::print("[Invalidation][CACHE_EVICT] Evicted | p_addr: {:#x}, v_addr: {:#x}, CPU Mask: {:08b} | Queue Size: {} request_cycle {},
          // global_sim_cycle
          // {}\n", evicted_p_addr_tag, evicted_v_addr, evicted_cpu_mask, eviction_queue[i].size(), request_cycle, global_sim_cycle);
        }
      }
    }
  }

  for (auto ul : upper_levels)
    ul->check_collision();

  // if (current_cycle % 100000 == 0) {

  // fmt::print("check collision after code \n");
  //   }

  // Finish returns
  std::for_each(std::cbegin(lower_level->returned), std::cend(lower_level->returned), [this](const auto& pkt) { this->finish_packet(pkt); });
  progress += std::distance(std::cbegin(lower_level->returned), std::cend(lower_level->returned));
  lower_level->returned.clear();

  // if (current_cycle % 10000 == 0) {
  //   if (lower_level->returned.empty()) {
  //     fmt::print("[DEBUG] lower_level->returned empty! size: {} packets at cycle {}\n", lower_level->returned.size(), current_cycle);
  //   }
  // }

  // Finish translations
  if (lower_translate != nullptr) {
    std::for_each(std::cbegin(lower_translate->returned), std::cend(lower_translate->returned), [this](const auto& pkt) { this->finish_translation(pkt); });
    progress += std::distance(std::cbegin(lower_translate->returned), std::cend(lower_translate->returned));
    lower_translate->returned.clear();
  }

  // Perform fills
  auto fill_bw = MAX_FILL;

  // Debug: MSHR occupancy tracking (commented out - only show when full)
  // if (NAME.find("LLC") != std::string::npos && MSHR.size() > 0 && current_cycle % 100000 == 0) {
  //   fmt::print("[MSHR_OCCUPANCY] {} Cycle:{} Size:{}/{} ({:.1f}%) Pending_Events:[",
  //              NAME, current_cycle, MSHR.size(), MSHR_SIZE,
  //              (MSHR.size() * 100.0) / MSHR_SIZE);
  //   int count = 0;
  //   for (const auto& entry : MSHR) {
  //     if (count++ < 5) {  // Show first 5 entries
  //       fmt::print(" {}:{}", entry.event_cycle > current_cycle ? entry.event_cycle - current_cycle : 0,
  //                  entry.event_cycle > current_cycle ? "waiting" : "ready");
  //     }
  //   }
  //   if (MSHR.size() > 5) fmt::print(" ...+{} more", MSHR.size() - 5);
  //   fmt::print(" ]\n");
  // }

  for (auto q : {std::ref(MSHR), std::ref(inflight_writes)}) {
    auto [fill_begin, fill_end] =
        champsim::get_span_p(std::cbegin(q.get()), std::cend(q.get()), fill_bw, [cycle = current_cycle](const auto& x) { return x.event_cycle <= cycle; });
    auto complete_end = std::find_if_not(fill_begin, fill_end, [this](const auto& x) { return this->handle_fill(x); });
    fill_bw -= std::distance(fill_begin, complete_end);
    q.get().erase(fill_begin, complete_end);
  }

  progress += MAX_FILL - fill_bw;

  // Initiate tag checks
  auto tag_bw = std::max(0ll, std::min<long long>(static_cast<long long>(MAX_TAG), MAX_TAG * HIT_LATENCY - std::size(inflight_tag_check)));
  auto can_translate = [avail = (std::size(translation_stash) < static_cast<std::size_t>(MSHR_SIZE))](const auto& entry) {
    return avail || entry.is_translated;
  };
  auto stash_bandwidth_consumed = champsim::transform_while_n(
      translation_stash, std::back_inserter(inflight_tag_check), tag_bw, [](const auto& entry) { return entry.is_translated; }, initiate_tag_check<false>());
  tag_bw -= stash_bandwidth_consumed;
  progress += stash_bandwidth_consumed;
  std::vector<long long> channels_bandwidth_consumed{};
  for (auto* ul : upper_levels) {
    for (auto q : {std::ref(ul->WQ), std::ref(ul->RQ), std::ref(ul->PQ)}) {
      auto bandwidth_consumed =
          champsim::transform_while_n(q.get(), std::back_inserter(inflight_tag_check), tag_bw, can_translate, initiate_tag_check<true>(ul));
      channels_bandwidth_consumed.push_back(bandwidth_consumed);
      tag_bw -= bandwidth_consumed;
      progress += bandwidth_consumed;
    }
  }
  auto pq_bandwidth_consumed =
      champsim::transform_while_n(internal_PQ, std::back_inserter(inflight_tag_check), tag_bw, can_translate, initiate_tag_check<false>());
  tag_bw -= pq_bandwidth_consumed;
  progress += pq_bandwidth_consumed;

  // Issue translations
  issue_translation();

  // Find entries that would be ready except that they have not finished translation, move them to the stash
  auto [last_not_missed, stash_end] = champsim::extract_if(std::begin(inflight_tag_check), std::end(inflight_tag_check), std::back_inserter(translation_stash),
                                                           [cycle = current_cycle](const auto& x) { return x.event_cycle < cycle && !x.is_translated; });
  progress += std::distance(last_not_missed, std::end(inflight_tag_check));
  inflight_tag_check.erase(last_not_missed, std::end(inflight_tag_check));

  // if (current_cycle % 100000 == 0) {

  //   fmt::print("[DEBUG] try_hit current cycle: {}\n", current_cycle);
  // }

  // Perform tag checks
  auto do_tag_check = [this](const auto& pkt) {
    if (this->try_hit(pkt))
      return true;

    // fmt::print("[DEBUG_TAG_CHECK] Addr: {:#x} | Type: {} | match_offset_bits: {} | Cycle: {}\n", pkt.address,
    //  access_type_names.at(champsim::to_underlying(pkt.type)), this->match_offset_bits, current_cycle);
    // if (pkt.type == access_type::WRITE)
    if (pkt.type == access_type::WRITE && !this->match_offset_bits)
      // if (pkt.type == access_type::WRITE)
      return this->handle_write(pkt); // Treat writes (that is, writebacks) like fills
    else
      return this->handle_miss(pkt); // Treat writes (that is, stores) like reads
  };
  auto [tag_check_ready_begin, tag_check_ready_end] =
      champsim::get_span_p(std::begin(inflight_tag_check), std::end(inflight_tag_check), MAX_TAG,
                           [cycle = current_cycle](const auto& pkt) { return pkt.event_cycle <= cycle && pkt.is_translated; });
  auto finish_tag_check_end = std::find_if_not(tag_check_ready_begin, tag_check_ready_end, do_tag_check);
  auto tag_bw_consumed = std::distance(tag_check_ready_begin, finish_tag_check_end);
  progress += std::distance(tag_check_ready_begin, finish_tag_check_end);
  inflight_tag_check.erase(tag_check_ready_begin, finish_tag_check_end);

  impl_prefetcher_cycle_operate();

  // if (current_cycle %100000 ==0){
  // fmt::print("[{}] {} cycle completed: {} tags checked: {} remaining: {} stash consumed: {} remaining: {} channel consumed: {} pq consumed {} unused consume
  // bw {}\n", NAME, __func__, current_cycle,
  //   tag_bw_consumed, std::size(inflight_tag_check),
  //   stash_bandwidth_consumed, std::size(translation_stash),
  //   channels_bandwidth_consumed, pq_bandwidth_consumed, tag_bw);
  // }

  // if constexpr (champsim::debug_print) {
  //   fmt::print("[{}] {} cycle completed: {} tags checked: {} remaining: {} stash consumed: {} remaining: {} channel consumed: {} pq consumed {} unused
  //   consume bw {}\n", NAME, __func__, current_cycle,
  //       tag_bw_consumed, std::size(inflight_tag_check),
  //       stash_bandwidth_consumed, std::size(translation_stash),
  //       channels_bandwidth_consumed, pq_bandwidth_consumed, tag_bw);
  // }

#ifdef MSHR_PRESSURE_DEBUG
  // ========== [MSHR_PRESSURE_DEBUG] Periodic MSHR status monitoring ==========
  static uint64_t mshr_debug_print_counter = 0;
  static uint64_t mshr_last_debug_cycle = 0;
  
  // Track MSHR full for all cache levels
  if (!warmup) {
#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
    auto real_mshr_count = std::count_if(std::begin(MSHR), std::end(MSHR), [](const auto& entry) {
      return !entry.penalty_delayed;
    });
    bool mshr_full = (real_mshr_count >= MSHR_SIZE);
    
    // Immediate debug: Print when Total >= 33 (anytime, not just periodic)
    if (MSHR.size() >= 33 && NAME.find("LLC") != std::string::npos) {
      auto penalty_cnt = std::count_if(std::begin(MSHR), std::end(MSHR), [](const auto& e) {
        return e.penalty_delayed;
      });
      fmt::print("[TOTAL_33+] {} | Real:{}/{} | Total:{} | Penalty:{} | Cycle:{}\n",
                 NAME, real_mshr_count, MSHR_SIZE, MSHR.size(), penalty_cnt, current_cycle);
    }
#else
    bool mshr_full = (MSHR.size() >= MSHR_SIZE);
#endif
    
    if (mshr_full) {
      // LLC counters
      if (NAME.find("LLC_") != std::string::npos) {
        int idx = std::stoi(NAME.substr(NAME.find("LLC_") + 4));
        if (idx == 0) global_mshr_full_count_LLC_0++;
        else if (idx == 1) global_mshr_full_count_LLC_1++;
        else if (idx == 2) global_mshr_full_count_LLC_2++;
        else if (idx == 3) global_mshr_full_count_LLC_3++;
      }
      // L2C counters
      else if (NAME.find("L2C") != std::string::npos) {
        int idx = std::stoi(NAME.substr(NAME.find("cpu") + 3, 1));
        if (idx == 0) global_mshr_full_count_L2C_0++;
        else if (idx == 1) global_mshr_full_count_L2C_1++;
        else if (idx == 2) global_mshr_full_count_L2C_2++;
        else if (idx == 3) global_mshr_full_count_L2C_3++;
        else if (idx == 4) global_mshr_full_count_L2C_4++;
        else if (idx == 5) global_mshr_full_count_L2C_5++;
      }
      // L1D counters
      else if (NAME.find("L1D") != std::string::npos) {
        int idx = std::stoi(NAME.substr(NAME.find("cpu") + 3, 1));
        if (idx == 0) global_mshr_full_count_L1D_0++;
        else if (idx == 1) global_mshr_full_count_L1D_1++;
        else if (idx == 2) global_mshr_full_count_L1D_2++;
        else if (idx == 3) global_mshr_full_count_L1D_3++;
        else if (idx == 4) global_mshr_full_count_L1D_4++;
        else if (idx == 5) global_mshr_full_count_L1D_5++;
      }
      // L1I counters
      else if (NAME.find("L1I") != std::string::npos) {
        int idx = std::stoi(NAME.substr(NAME.find("cpu") + 3, 1));
        if (idx == 0) global_mshr_full_count_L1I_0++;
        else if (idx == 1) global_mshr_full_count_L1I_1++;
        else if (idx == 2) global_mshr_full_count_L1I_2++;
        else if (idx == 3) global_mshr_full_count_L1I_3++;
        else if (idx == 4) global_mshr_full_count_L1I_4++;
        else if (idx == 5) global_mshr_full_count_L1I_5++;
      }
    }
  }
  
  // Print every DEBUG_PRINT_INTERVAL cycles for LLC_0 only
//   if (NAME == "LLC_0" && !warmup) {
    
//     // Only print periodically
//     if (global_sim_cycle >= mshr_last_debug_cycle + DEBUG_PRINT_INTERVAL) {
//     // if (global_sim_cycle >= mshr_last_debug_cycle + 5) {
//       mshr_last_debug_cycle = global_sim_cycle;
//       mshr_debug_print_counter++;
      
//       fmt::print("\n===== [MSHR_PRESSURE] Status (Cycle:{}, Counter:{}) =====\n", 
//                  global_sim_cycle, mshr_debug_print_counter);
      
//       // Helper lambda to print cache MSHR status
//       auto print_mshr = [&](CACHE* cache, uint64_t full_count) {
//         if (!cache) return;
        
//         uint64_t total_size = cache->MSHR.size();
//         uint64_t waiting = 0, ready = 0;
        
// #ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
//         uint64_t penalty_count = 0;
//         for (const auto& e : cache->MSHR) {
//           if (e.penalty_delayed) penalty_count++;
//           if (e.event_cycle > current_cycle) waiting++;
//           else ready++;
//         }
//         uint64_t real_size = total_size - penalty_count;
//         double real_occupancy = (cache->MSHR_SIZE > 0) ? (100.0 * real_size / cache->MSHR_SIZE) : 0.0;
//         bool is_full = (real_size >= cache->MSHR_SIZE);
        
//         std::string overflow = (total_size > cache->MSHR_SIZE) ? " OVERFLOW!" : "";
        
//         fmt::print("[MSHR_PRESSURE] {} | Real:{}/{} ({:.1f}%) | Total:{} | Penalty:{} | Full:{} | Ready:{} Waiting:{} | FullCount:{}{}\n",
//                    cache->NAME, real_size, cache->MSHR_SIZE, real_occupancy, total_size, penalty_count,
//                    is_full ? "YES" : "NO", ready, waiting, full_count, overflow);
        
//         // Debug: Show penalty entries if any
//         if (penalty_count > 0 && cache->NAME.find("LLC") != std::string::npos) {
//           fmt::print("  [PENALTY_DEBUG] Penalty entries: ");
//           int count = 0;
//           for (const auto& e : cache->MSHR) {
//             if (e.penalty_delayed && count++ < 5) {
//               fmt::print("Addr:{:#x} EventCycle:{} ", e.address, e.event_cycle);
//             }
//           }
//           fmt::print("(showing {}/{})\n", std::min((int)penalty_count, 5), penalty_count);
//         }
// #else
//         for (const auto& e : cache->MSHR) {
//           if (e.event_cycle > current_cycle) waiting++;
//           else ready++;
//         }
//         double occupancy = (cache->MSHR_SIZE > 0) ? (100.0 * total_size / cache->MSHR_SIZE) : 0.0;
//         bool is_full = (total_size >= cache->MSHR_SIZE);
        
//         fmt::print("[MSHR_PRESSURE] {} | Size:{}/{} ({:.1f}%) | Full:{} | Ready:{} Waiting:{} | FullCount:{}\n",
//                    cache->NAME, total_size, cache->MSHR_SIZE, occupancy,
//                    is_full ? "YES" : "NO", ready, waiting, full_count);
// #endif
//       };
      
//       // Get all cache pointers from generated environment
//       extern std::vector<CACHE*> g_llc_caches;
//       extern std::vector<CACHE*> g_l1i_caches;
//       extern std::vector<CACHE*> g_l1d_caches;
//       extern std::vector<CACHE*> g_l2c_caches;
      
//       // Print L1I
//       fmt::print("\n--- L1I Caches ---\n");
//       for (size_t i = 0; i < g_l1i_caches.size(); i++) {
//         auto* cache = g_l1i_caches[i];
//         uint64_t fc = (i == 0) ? global_mshr_full_count_L1I_0 :
//                       (i == 1) ? global_mshr_full_count_L1I_1 :
//                       (i == 2) ? global_mshr_full_count_L1I_2 :
//                       (i == 3) ? global_mshr_full_count_L1I_3 :
//                       (i == 4) ? global_mshr_full_count_L1I_4 : global_mshr_full_count_L1I_5;
//         print_mshr(cache, fc);
//       }
      
//       // Print L1D  
//       fmt::print("\n--- L1D Caches ---\n");
//       for (size_t i = 0; i < g_l1d_caches.size(); i++) {
//         auto* cache = g_l1d_caches[i];
//         uint64_t fc = (i == 0) ? global_mshr_full_count_L1D_0 :
//                       (i == 1) ? global_mshr_full_count_L1D_1 :
//                       (i == 2) ? global_mshr_full_count_L1D_2 :
//                       (i == 3) ? global_mshr_full_count_L1D_3 :
//                       (i == 4) ? global_mshr_full_count_L1D_4 : global_mshr_full_count_L1D_5;
//         print_mshr(cache, fc);
//       }
      
//       // Print L2C
//       fmt::print("\n--- L2C Caches ---\n");
//       for (size_t i = 0; i < g_l2c_caches.size(); i++) {
//         auto* cache = g_l2c_caches[i];
//         uint64_t fc = (i == 0) ? global_mshr_full_count_L2C_0 :
//                       (i == 1) ? global_mshr_full_count_L2C_1 :
//                       (i == 2) ? global_mshr_full_count_L2C_2 :
//                       (i == 3) ? global_mshr_full_count_L2C_3 :
//                       (i == 4) ? global_mshr_full_count_L2C_4 : global_mshr_full_count_L2C_5;
//         print_mshr(cache, fc);
//       }
      
//       // Print LLC
//       fmt::print("\n--- LLC Caches ---\n");
//       for (auto* llc : g_llc_caches) {
//         int idx = std::stoi(llc->NAME.substr(llc->NAME.find("LLC_") + 4));
//         uint64_t fc = (idx == 0) ? global_mshr_full_count_LLC_0 :
//                       (idx == 1) ? global_mshr_full_count_LLC_1 :
//                       (idx == 2) ? global_mshr_full_count_LLC_2 : global_mshr_full_count_LLC_3;
//         print_mshr(llc, fc);
//       }
      
// #ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
//       // Print total penalty assignments and Virtual MSHR effectiveness
//       extern uint64_t global_total_penalty_assigned;
//       extern uint64_t global_virtual_mshr_allowed_count;
//       fmt::print("\n[VIRTUAL_MSHR_DEBUG] Total penalties assigned: {}\n",
//                  global_total_penalty_assigned);
//       fmt::print("[VIRTUAL_MSHR_DEBUG] Virtual MSHR allowed requests: {} (would be blocked in physical MSHR)\n",
//                  global_virtual_mshr_allowed_count);
// #endif
      
//       fmt::print("========================================================\n");

//     }
//   }
  // ============================================================================
#endif

  return progress;
}

// LCOV_EXCL_START exclude deprecated function
uint64_t CACHE::get_set(uint64_t address) const { return get_set_index(address); }
// LCOV_EXCL_STOP

std::size_t CACHE::get_set_index(uint64_t address) const { return (address >> OFFSET_BITS) & champsim::bitmask(champsim::lg2(NUM_SET)); }

template <typename It>
std::pair<It, It> get_span(It anchor, typename std::iterator_traits<It>::difference_type set_idx, typename std::iterator_traits<It>::difference_type num_way)
{
  auto begin = std::next(anchor, set_idx * num_way);
  return {std::move(begin), std::next(begin, num_way)};
}

auto CACHE::get_set_span(uint64_t address) -> std::pair<std::vector<BLOCK>::iterator, std::vector<BLOCK>::iterator>
{
  const auto set_idx = get_set_index(address);
  assert(set_idx < NUM_SET);
  return get_span(std::begin(block), static_cast<std::vector<BLOCK>::difference_type>(set_idx), NUM_WAY); // safe cast because of prior assert
}

auto CACHE::get_set_span(uint64_t address) const -> std::pair<std::vector<BLOCK>::const_iterator, std::vector<BLOCK>::const_iterator>
{
  const auto set_idx = get_set_index(address);
  assert(set_idx < NUM_SET);
  return get_span(std::cbegin(block), static_cast<std::vector<BLOCK>::difference_type>(set_idx), NUM_WAY); // safe cast because of prior assert
}

// LCOV_EXCL_START exclude deprecated function
uint64_t CACHE::get_way(uint64_t address, uint64_t) const
{
  auto [begin, end] = get_set_span(address);
  return std::distance(
      begin, std::find_if(begin, end, [match = address >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) { return (entry.address >> shamt) == match; }));
}
// LCOV_EXCL_STOP

uint64_t CACHE::invalidate_entry(uint64_t inval_addr)
{
  auto [begin, end] = get_set_span(inval_addr);
  auto inv_way =
      std::find_if(begin, end, [match = inval_addr >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) { return (entry.address >> shamt) == match; });

  if (inv_way != end)
    inv_way->valid = 0;

  return std::distance(begin, inv_way);
}

bool CACHE::has_entry(uint64_t address) const
{
  auto [begin, end] = get_set_span(address);
  auto it = std::find_if(begin, end,
                         [match = address >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) { return entry.valid && (entry.address >> shamt) == match; });
  return it != end;
}

int CACHE::prefetch_line(uint64_t pf_addr, bool fill_this_level, uint32_t prefetch_metadata)
{
  ++sim_stats.pf_requested;

  if (std::size(internal_PQ) >= PQ_SIZE)
    return false;

  request_type pf_packet;
  pf_packet.type = access_type::PREFETCH;
  pf_packet.pf_metadata = prefetch_metadata;
  pf_packet.cpu = cpu;
  pf_packet.address = pf_addr;
  pf_packet.v_address = virtual_prefetch ? pf_addr : 0;
  pf_packet.is_translated = !virtual_prefetch;

  internal_PQ.emplace_back(pf_packet, true, !fill_this_level);
  ++sim_stats.pf_issued;

  return true;
}

// LCOV_EXCL_START exclude deprecated function
int CACHE::prefetch_line(uint64_t, uint64_t, uint64_t pf_addr, bool fill_this_level, uint32_t prefetch_metadata)
{
  return prefetch_line(pf_addr, fill_this_level, prefetch_metadata);
}
// LCOV_EXCL_STOP

void CACHE::finish_packet(const response_type& packet)
{
  // check MSHR information
  auto mshr_entry = std::find_if(std::begin(MSHR), std::end(MSHR),
                                 [match = packet.address >> OFFSET_BITS, shamt = OFFSET_BITS](const auto& entry) { return (entry.address >> shamt) == match; });
  auto first_unreturned = std::find_if(MSHR.begin(), MSHR.end(), [](auto x) { return x.event_cycle == std::numeric_limits<uint64_t>::max(); });

  // sanity check
  if (mshr_entry == MSHR.end()) {
    fmt::print(stderr, "[{}_MSHR] {} cannot find a matching entry! address: {:#x} v_address: {:#x}\n", NAME, __func__, packet.address, packet.v_address);
    assert(0);
  }
  // else{
  //       fmt::print("[DEBUG_FINISH_PACKET] Found MSHR entry: address: {:#x} v_address: {:#x} instr_id: {} Cycle: {}\n",
  //                  mshr_entry->address, mshr_entry->v_address, mshr_entry->instr_id, current_cycle);

  // }

  // MSHR holds the most updated information about this request
  mshr_entry->data = packet.data;
  mshr_entry->pf_metadata = packet.pf_metadata;
  mshr_entry->event_cycle = current_cycle + (warmup ? 0 : FILL_LATENCY);

  // if (current_cycle % 10000 == 0) {
  //   fmt::print("[{}_MSHR] {} instr_id: {} address: {:#x} data: {:#x} type: {} to_finish: {} event: {} current: {}\n", NAME, __func__, mshr_entry->instr_id,
  //              mshr_entry->address, mshr_entry->data, access_type_names.at(champsim::to_underlying(mshr_entry->type)), std::size(lower_level->returned),
  //              mshr_entry->event_cycle, current_cycle);
  // }

  if constexpr (champsim::debug_print) {
    fmt::print("[{}_MSHR] {} instr_id: {} address: {:#x} data: {:#x} type: {} to_finish: {} event: {} current: {}\n", NAME, __func__, mshr_entry->instr_id,
               mshr_entry->address, mshr_entry->data, access_type_names.at(champsim::to_underlying(mshr_entry->type)), std::size(lower_level->returned),
               mshr_entry->event_cycle, current_cycle);
  }

  // Order this entry after previously-returned entries, but before non-returned
  // entries
  std::iter_swap(mshr_entry, first_unreturned);
}

void CACHE::finish_translation(const response_type& packet)
{
  auto matches_vpage = [page_num = packet.v_address >> LOG2_PAGE_SIZE](const auto& entry) {
    return (entry.v_address >> LOG2_PAGE_SIZE) == page_num;
  };
  auto mark_translated = [p_page = packet.data, this](auto& entry) {
    // fmt::print("[CACHE] Finish_Translation - v_address: {:#x}, p_address_hook: {:#x}, translated address: {:#x}, cycle: {}, type: {}\n",
    //   entry.v_address, entry.p_address_hook, champsim::splice_bits(entry.p_address_hook, entry.v_address, LOG2_PAGE_SIZE), current_cycle,
    //   access_type_names.at(champsim::to_underlying(entry.type)));

    // entry.address = champsim::splice_bits(p_page, entry.v_address, LOG2_PAGE_SIZE); // translated address
    // entry.address = p_page; // by_mj 이거 vmem.cc에서 p_address_hook 으로 바꿔놓고 p_page로 해놓으니까 캐시 수행을 못해버림 p_address_hook으로 바꿔주면

    //   if (entry.p_address_hook == 0) {
    //     fmt::print("[ERROR] p_address_hook is 0! Setting fallback value.\n");
    //     entry.p_address_hook = 0x100000; // 예비 기본값
    // }
    // entry.address =167738732424;
    // entry.address =entry_;
    //   if(p_page ==0){
    //     entry.address = champsim::splice_bits(entry.v_address, entry.v_address, LOG2_PAGE_SIZE); // translated address
    //   }
    //   else{
    //   entry.address = champsim::splice_bits(p_page, entry.v_address, LOG2_PAGE_SIZE); // translated address
    // }

    // entry.address = champsim::splice_bits(p_page, entry.v_address, LOG2_PAGE_SIZE); // translated address

    // entry.address = entry.p_address_hook; // by_mj error occurs

    uint8_t cpu_num = entry.cpu;                        // 현재 CPU 번호
    uint64_t vpage = entry.v_address >> LOG2_PAGE_SIZE; // VA 페이지 단위
    uint64_t ppage = entry.p_address_hook;              // 현재 `p_address_hook`

    auto key = std::make_tuple(cpu_num, vpage);

    // 새로운 VA → PA 매핑이 들어왔을 때 기존 것을 유지하도록 설정
    if (vpage_to_ppage_map_cache.find(key) == vpage_to_ppage_map_cache.end()) {
      // 처음 들어온 p_address_hook 값 저장
      if (ppage == 0) {
        ppage = p_page; // 초기값이 0이면 대체값 설정
        // ppage = 0xfffffff; // testsetsetsts
        // ppage = 167738732424;  // 초기값이 0이면 대체값 설정
      }
      vpage_to_ppage_map_cache[key] = ppage;
    } else {
      // 기존 값 유지, 새로운 p_address_hook 값 무시
      ppage = vpage_to_ppage_map_cache[key];
    }

    entry.address = champsim::splice_bits(ppage, entry.v_address, LOG2_PAGE_SIZE); // translated address

    // entry.address = champsim::splice_bits(p_page, entry.v_address, LOG2_PAGE_SIZE); // baseline translation

    entry.is_translated = true; // This entry is now translated
    // fmt::print("[{}] finish_translation: entry.address: {:#x}, v_address: {:#x}, LOG2_PAGE_SIZE: {}, p_address_hook: {:#x}, current_cycle: {}, entry_cpu :
    // {}\n",
    //   NAME ,entry.address, entry.v_address, LOG2_PAGE_SIZE, entry.p_address_hook, current_cycle,entry.cpu);

    // fmt::print("[{}] finish_translation: p_page: {:#x}, v_address: {:#x}, LOG2_PAGE_SIZE: {}, p_address_hook: {:#x}, current_cycle: {}, entry_cpu : {}\n",
    //   NAME ,p_page, entry.v_address, LOG2_PAGE_SIZE, entry.p_address_hook, current_cycle,entry.cpu);

    if constexpr (champsim::debug_print) {
      fmt::print("[{}_TRANSLATE] finish_translation p_page: {:#x}, paddr: {:#x} vaddr: {:#x} cycle: {}\n", this->NAME, p_page, entry.address, entry.v_address,
                 this->current_cycle);
    }
  };

  // Restart stashed translations
  auto finish_begin = std::find_if_not(std::begin(translation_stash), std::end(translation_stash), [](const auto& x) { return x.is_translated; });
  auto finish_end = std::stable_partition(finish_begin, std::end(translation_stash), matches_vpage);
  std::for_each(finish_begin, finish_end, mark_translated);

  // Find all packets that match the page of the returned packet
  for (auto& entry : inflight_tag_check) {
    // if (entry.v_address == 0) {
    //   fmt::print("[ERROR] Skipping translation: v_address is 0\n");
    //   continue;
    // }

    if ((entry.v_address >> LOG2_PAGE_SIZE) == (packet.v_address >> LOG2_PAGE_SIZE)) {
      mark_translated(entry);
    }
  }
}

void CACHE::issue_translation()
{
  auto issue = [this](auto& q_entry) {
    if (!q_entry.translate_issued && !q_entry.is_translated) {
      request_type fwd_pkt;
      fwd_pkt.asid[0] = q_entry.asid[0];
      fwd_pkt.asid[1] = q_entry.asid[1];
      fwd_pkt.type = access_type::LOAD;
      fwd_pkt.cpu = q_entry.cpu;

      fwd_pkt.address = q_entry.address;
      fwd_pkt.v_address = q_entry.v_address;
      fwd_pkt.data = q_entry.data;
      fwd_pkt.instr_id = q_entry.instr_id;
      fwd_pkt.ip = q_entry.ip;

      if (q_entry.p_address_hook == 0) {
        // fmt::print("hello!@@@@@@@@@@@@\n");
        fwd_pkt.p_address_hook = 167738732424;
      } else {
        fwd_pkt.p_address_hook = q_entry.p_address_hook;
      }

      fwd_pkt.instr_depend_on_me = q_entry.instr_depend_on_me;
      fwd_pkt.is_translated = true;

      q_entry.translate_issued = this->lower_translate->add_rq(fwd_pkt);
      // fmt::print("[ISSUE_TRNASLATION] address: {:#x}, v_address: {:#x}, data: {:#x}, p_address_hook: {:#x}\n",
      // fwd_pkt.address, fwd_pkt.v_address, fwd_pkt.data, fwd_pkt.p_address_hook);

      if constexpr (champsim::debug_print) {
        if (q_entry.translate_issued) {
          fmt::print("[TRANSLATE] do_issue_translation instr_id: {} paddr: {:#x} vaddr: {:#x} cycle: {}\n", q_entry.instr_id, q_entry.address,
                     q_entry.v_address, access_type_names.at(champsim::to_underlying(q_entry.type)));
        }
      }
    }
  };

  std::for_each(std::begin(inflight_tag_check), std::end(inflight_tag_check), issue);
  std::for_each(std::begin(translation_stash), std::end(translation_stash), issue);
}

std::size_t CACHE::get_mshr_occupancy() const { return std::size(MSHR); }

std::vector<std::size_t> CACHE::get_rq_occupancy() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->rq_occupancy(); });
  return retval;
}

std::vector<std::size_t> CACHE::get_wq_occupancy() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->wq_occupancy(); });
  return retval;
}

std::vector<std::size_t> CACHE::get_pq_occupancy() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->pq_occupancy(); });
  retval.push_back(std::size(internal_PQ));
  return retval;
}

// LCOV_EXCL_START exclude deprecated function
std::size_t CACHE::get_occupancy(uint8_t queue_type, uint64_t)
{
  if (queue_type == 0)
    return get_mshr_occupancy();
  return 0;
}
// LCOV_EXCL_STOP

std::size_t CACHE::get_mshr_size() const { return MSHR_SIZE; }

std::vector<std::size_t> CACHE::get_rq_size() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->rq_size(); });
  return retval;
}

std::vector<std::size_t> CACHE::get_wq_size() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->wq_size(); });
  return retval;
}

std::vector<std::size_t> CACHE::get_pq_size() const
{
  std::vector<std::size_t> retval;
  std::transform(std::begin(upper_levels), std::end(upper_levels), std::back_inserter(retval), [](auto ulptr) { return ulptr->pq_size(); });
  retval.push_back(PQ_SIZE);
  return retval;
}

// LCOV_EXCL_START exclude deprecated function
std::size_t CACHE::get_size(uint8_t queue_type, uint64_t)
{
  if (queue_type == 0)
    return get_mshr_size();
  return 0;
}
// LCOV_EXCL_STOP

namespace
{
double occupancy_ratio(std::size_t occ, std::size_t sz) { return std::ceil(occ) / std::ceil(sz); }

std::vector<double> occupancy_ratio_vec(std::vector<std::size_t> occ, std::vector<std::size_t> sz)
{
  std::vector<double> retval;
  std::transform(std::begin(occ), std::end(occ), std::begin(sz), std::back_inserter(retval), occupancy_ratio);
  return retval;
}
} // namespace

double CACHE::get_mshr_occupancy_ratio() const { return ::occupancy_ratio(get_mshr_occupancy(), get_mshr_size()); }

std::vector<double> CACHE::get_rq_occupancy_ratio() const { return ::occupancy_ratio_vec(get_rq_occupancy(), get_rq_size()); }

std::vector<double> CACHE::get_wq_occupancy_ratio() const { return ::occupancy_ratio_vec(get_wq_occupancy(), get_wq_size()); }

std::vector<double> CACHE::get_pq_occupancy_ratio() const { return ::occupancy_ratio_vec(get_pq_occupancy(), get_pq_size()); }

void CACHE::initialize()
{
  impl_prefetcher_initialize();
  impl_initialize_replacement();
}

void CACHE::begin_phase()
{
  stats_type new_roi_stats, new_sim_stats;

  new_roi_stats.name = NAME;
  new_sim_stats.name = NAME;

  roi_stats = new_roi_stats;
  sim_stats = new_sim_stats;

  for (auto ul : upper_levels) {
    channel_type::stats_type ul_new_roi_stats, ul_new_sim_stats;
    ul->roi_stats = ul_new_roi_stats;
    ul->sim_stats = ul_new_sim_stats;
  }
}

void CACHE::end_phase(unsigned finished_cpu)
{
  auto total_miss = 0ull;
  for (auto type : {access_type::LOAD, access_type::RFO, access_type::PREFETCH, access_type::WRITE, access_type::TRANSLATION}) {
    total_miss = std::accumulate(std::begin(sim_stats.misses.at(champsim::to_underlying(type))), std::end(sim_stats.misses.at(champsim::to_underlying(type))),
                                 total_miss);
  }
  sim_stats.avg_miss_latency = std::ceil(sim_stats.total_miss_latency) / std::ceil(total_miss);

  roi_stats.total_miss_latency = sim_stats.total_miss_latency;
  roi_stats.avg_miss_latency = std::ceil(roi_stats.total_miss_latency) / std::ceil(total_miss);

  for (auto type : {access_type::LOAD, access_type::RFO, access_type::PREFETCH, access_type::WRITE, access_type::TRANSLATION}) {
    roi_stats.hits.at(champsim::to_underlying(type)).at(finished_cpu) = sim_stats.hits.at(champsim::to_underlying(type)).at(finished_cpu);
    roi_stats.misses.at(champsim::to_underlying(type)).at(finished_cpu) = sim_stats.misses.at(champsim::to_underlying(type)).at(finished_cpu);
  }

  roi_stats.pf_requested = sim_stats.pf_requested;
  roi_stats.pf_issued = sim_stats.pf_issued;
  roi_stats.pf_useful = sim_stats.pf_useful;
  roi_stats.pf_useless = sim_stats.pf_useless;
  roi_stats.pf_fill = sim_stats.pf_fill;

  for (auto ul : upper_levels) {
    ul->roi_stats.RQ_ACCESS = ul->sim_stats.RQ_ACCESS;
    ul->roi_stats.RQ_MERGED = ul->sim_stats.RQ_MERGED;
    ul->roi_stats.RQ_FULL = ul->sim_stats.RQ_FULL;
    ul->roi_stats.RQ_TO_CACHE = ul->sim_stats.RQ_TO_CACHE;

    ul->roi_stats.PQ_ACCESS = ul->sim_stats.PQ_ACCESS;
    ul->roi_stats.PQ_MERGED = ul->sim_stats.PQ_MERGED;
    ul->roi_stats.PQ_FULL = ul->sim_stats.PQ_FULL;
    ul->roi_stats.PQ_TO_CACHE = ul->sim_stats.PQ_TO_CACHE;

    ul->roi_stats.WQ_ACCESS = ul->sim_stats.WQ_ACCESS;
    ul->roi_stats.WQ_MERGED = ul->sim_stats.WQ_MERGED;
    ul->roi_stats.WQ_FULL = ul->sim_stats.WQ_FULL;
    ul->roi_stats.WQ_TO_CACHE = ul->sim_stats.WQ_TO_CACHE;
    ul->roi_stats.WQ_FORWARD = ul->sim_stats.WQ_FORWARD;
  }
}

template <typename T>
bool CACHE::should_activate_prefetcher(const T& pkt) const
{
  return ((1 << champsim::to_underlying(pkt.type)) & pref_activate_mask) && !pkt.prefetch_from_this;
}

// LCOV_EXCL_START Exclude the following function from LCOV
void CACHE::print_deadlock()
{
  std::string_view mshr_write{"instr_id: {} address: {:#x} v_addr: {:#x} type: {} event: {}"};
  auto mshr_pack = [](const auto& entry) {
    return std::tuple{entry.instr_id, entry.address, entry.v_address, access_type_names.at(champsim::to_underlying(entry.type)), entry.event_cycle};
  };

  std::string_view tag_check_write{"instr_id: {} address: {:#x} v_addr: {:#x} is_translated: {} translate_issued: {} event_cycle: {}"};
  auto tag_check_pack = [](const auto& entry) {
    return std::tuple{entry.instr_id, entry.address, entry.v_address, entry.is_translated, entry.translate_issued, entry.event_cycle};
  };

  champsim::range_print_deadlock(MSHR, NAME + "_MSHR", mshr_write, mshr_pack);
  champsim::range_print_deadlock(inflight_tag_check, NAME + "_tags", tag_check_write, tag_check_pack);
  champsim::range_print_deadlock(translation_stash, NAME + "_translation", tag_check_write, tag_check_pack);

  std::string_view q_writer{"instr_id: {} address: {:#x} v_addr: {:#x} type: {} translated: {}"};
  auto q_entry_pack = [](const auto& entry) {
    return std::tuple{entry.instr_id, entry.address, entry.v_address, access_type_names.at(champsim::to_underlying(entry.type)), entry.is_translated};
  };

  for (auto* ul : upper_levels) {
    champsim::range_print_deadlock(ul->RQ, NAME + "_RQ", q_writer, q_entry_pack);
    champsim::range_print_deadlock(ul->WQ, NAME + "_WQ", q_writer, q_entry_pack);
    champsim::range_print_deadlock(ul->PQ, NAME + "_PQ", q_writer, q_entry_pack);
  }
}
// LCOV_EXCL_STOP
