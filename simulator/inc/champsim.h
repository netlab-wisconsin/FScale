/*
 *    Copyright 2023 The ChampSim Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "Li// 아래 셋 중에 하나만 켜야함.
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

#ifndef CHAMPSIM_H
#define CHAMPSIM_H

// ========== Switch Directory Cache (fully-associative LRU) ==========
// Keep these defines before including dram_controller.h so every translation
// unit sees identical MEMORY_CONTROLLER layout.
#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION)
// #define SWITCH_CACHE_CONFIG
// #define SWITCH_CACHE_CONFIG
#elif defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define SWITCH_CACHE_CONFIG
// #define SWITCH_CACHE_CONFIG
#elif defined(FSCALE_MODE_SWITCH_CACHE_ON)
#define SWITCH_CACHE_CONFIG
#else
// #define SWITCH_CACHE_CONFIG
#endif
// SWITCH_CACHE_SIZE is the number of entries.
// Entry footprint assumption: 72B (= 64B cache line + 1bit state + 64bit sharer).
// Capacity to entry conversion uses floor(capacity_bytes / 72).
#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
// #define SWITCH_CACHE_SIZE 1820   // 128KB
#elif defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define SWITCH_CACHE_SIZE 58254
#else
#define SWITCH_CACHE_SIZE 1820   // 128KB
#endif
// #define SWITCH_CACHE_SIZE 3640  // 256KB
// #define SWITCH_CACHE_SIZE 7281  // 512KB
// #define SWITCH_CACHE_SIZE 14563 // 1MB
// #define SWITCH_CACHE_SIZE 29127 // 2MB
#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#define SWITCH_CACHE_SIZE 58254 // 4MB
#else
// #define SWITCH_CACHE_SIZE 58254 // 4MB
#endif
// ================================================================

#include <cstdint>
#include <exception>
#include "dram_controller.h"


// #define SDM
#if defined(FSCALE_DIRECTORY_EVALUATION)
#define BASELINE_INVALIDATION_MODE
#else
#define BASELINE_INVALIDATION_MODE //MSD-CF
#endif
// #define REDIRECTION_MODE // MSD-CF+RED. Eviction은 변수에 따라 다름. baseline_invalidation_mode는 끄고 써야함.
// #define SWITCH_MODE //SWITCH_MODE // SWSD-CF  Sw/itch Mode with unified directory
// #define SWITCH_DRAMSIM_MODE // SWITCH_MODE + DRAMSim3 integration
// #define DRAMSIM_MODE 1 // DRAMSim3 integration mode

#if defined(FSCALE_DIRECTORY_SCALING) && defined(FSCALE_MODE_BASELINE_98)
#define REDIRECTION_EVICTION_PERCENT 0.7
#elif defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE)
// #define REDIRECTION_WITH_BASELINE
#define REDIRECTION_EVICTION_PERCENT 0.9
// #define REDIRECTION_EVICTION_PERCENT 0.6
// #define REDIRECTION_EVICTION_PERCENT 0.6
#elif defined(FSCALE_MODE_EVICTION_BUFFER)
// #define REDIRECTION_WITH_BASELINE
#define REDIRECTION_EVICTION_PERCENT 0.7
// #define REDIRECTION_EVICTION_PERCENT 0.6
// #define REDIRECTION_EVICTION_PERCENT 0.6
#elif defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define REDIRECTION_WITH_BASELINE
#define REDIRECTION_EVICTION_PERCENT 0.7
// #define REDIRECTION_EVICTION_PERCENT 0.6
// #define REDIRECTION_EVICTION_PERCENT 0.6
#else
// #define REDIRECTION_WITH_BASELINE // BASELINE_INVALIDATION_MODE 내부에서 redirection(블룸 제외) 활성화 260323
// #define REDIRECTION_EVICTION_PERCENT 0.8 // 80% 남을떄까지 eviction 진행.
// #define REDIRECTION_EVICTION_PERCENT 0.7 // 70% 남을떄까지 eviction 진행.
#define REDIRECTION_EVICTION_PERCENT 0.6 // 60% 남을떄까지 eviction 진행.
#endif
//// #define REDIRECTION_EVICTION_PERCENT 0.9 // 90% 남을떄까지 eviction 진행.

// ========== Noisy Eviction Experiment Mode ==========
// #define NOISY_WITHOUT_PENALTY  // Ideal noisy eviction (clean eviction sends invalidation, no penalty)
#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION)
// #define NOISY_WITH_PENALTY
#elif defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define NOISY_WITH_PENALTY
#else
// #define NOISY_WITH_PENALTY        // Noisy with penalty (blocks replacement for ROUND_TRIP_PENALTY cycles)
#endif
// #define NOISY_WITH_FULL_PREDICTION  // Full prediction mode (predict channel from address, no directory lookup)
// if all modes are undefined, silent eviction (no invalidation, no penalty) is used
// ====================================================


// ========== [NOISY_WITH_PENALTY] Queue Configuration ==========
#if defined(FSCALE_MODE_BASELINE_98)
// #define NOISY_QUEUE_FULL_ONE_SHOT 1  // Charge one 648-cycle penalty per MSHR, then use the baseline fallback path.
#define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_DIRECTORY_BASELINE)
#define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define NOISY_QUEUE_FULL_ONE_SHOT 1
#define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_DIRECTORY_REDIRECTION)
// #define NOISY_QUEUE_FULL_ONE_SHOT 1
#define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
// #define NOISY_EVICTION_QUEUE_SIZE 16
#else
// #define NOISY_EVICTION_QUEUE_SIZE 999999999  // Same as typical MSHR size
// #define NOISY_EVICTION_QUEUE_SIZE 999999999  // Infinite queue - all entries get penalty once
// #define NOISY_EVICTION_QUEUE_SIZE 16  // Same as typical MSHR size E8 per core
#define NOISY_EVICTION_QUEUE_SIZE 32  // Same as typical MSHR size E16 per core
// #define NOISY_EVICTION_QUEUE_SIZE 999999999  // Same as typical MSHR size
#endif


#if defined(FSCALE_DIRECTORY_SCALING)
#define DEBUG_PRINT_INTERVAL 50000
#define EVICTION_INTERVAL 3600000
#elif defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE)
#define DEBUG_PRINT_INTERVAL 1000000
// #define DEBUG_PRINT_INTERVAL 50000
// #define DEBUG_PRINT_INTERVAL 50000
// #define DEBUG_PRINT_INTERVAL 50000
#define EVICTION_INTERVAL 36000000
// #define EVICTION_INTERVAL 3600000
#elif defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define DEBUG_PRINT_INTERVAL 50000
// #define DEBUG_PRINT_INTERVAL 50000
// #define DEBUG_PRINT_INTERVAL 50000
// #define DEBUG_PRINT_INTERVAL 50000
#define EVICTION_INTERVAL 3600000
// #define EVICTION_INTERVAL 3600000
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
// #define DEBUG_PRINT_INTERVAL 10000 // ✅ 주기적으로 디버그 정보 출력할 간격
// #define DEBUG_PRINT_INTERVAL 100000 // ✅ 주기적으로 디버그 정보 출력할 간격 (default)
#define DEBUG_PRINT_INTERVAL 1000000 // ✅ 주기적으로 디버그 정보 출력할 간격 (default*10) 정보가 많아져서 좀 덜 출력해도 될거같기도.
// #define DEBUG_PRINT_INTERVAL 50000 // ✅ 주기적으로 디버그 정보 출력할 간격 
#define EVICTION_INTERVAL 3600000 // ✅ 주기적으로 eviction 진행, 1ms
// #define EVICTION_INTERVAL 3600 // ✅ 주기적으로 eviction 진행, test
#else
#define DEBUG_PRINT_INTERVAL 10000 // ✅ 주기적으로 디버그 정보 출력할 간격
// #define DEBUG_PRINT_INTERVAL 100000 // ✅ 주기적으로 디버그 정보 출력할 간격 (default)
// #define DEBUG_PRINT_INTERVAL 1000000 // ✅ 주기적으로 디버그 정보 출력할 간격 (default*10) 정보가 많아져서 좀 덜 출력해도 될거같기도.
// #define DEBUG_PRINT_INTERVAL 50000 // ✅ 주기적으로 디버그 정보 출력할 간격 
#define EVICTION_INTERVAL 3600000 // ✅ 주기적으로 eviction 진행, 1ms
// #define EVICTION_INTERVAL 3600 // ✅ 주기적으로 eviction 진행, test
#endif


// #define TABLE_ENTRY_COUNT_MULTIPLIER 1 // LLC * 1
// #define TABLE_ENTRY_COUNT_MULTIPLIER 2 // LLC * 2
#define TABLE_ENTRY_COUNT_MULTIPLIER 4 // 32면 32배. 1이면 LLC의 1배. 4이면 default LLC의 4배.
// #define TABLE_ENTRY_COUNT_MULTIPLIER 6 // LLC * 6
// #define TABLE_ENTRY_COUNT_MULTIPLIER 8 //  LLC * 8
// #define TABLE_ENTRY_COUNT_MULTIPLIER 10 // LLC * 10
// #define TABLE_ENTRY_COUNT_MULTIPLIER 12 // LLC * 12
// #define TABLE_ENTRY_COUNT_MULTIPLIER 14 // LLC * 14    
// #define TABLE_ENTRY_COUNT_MULTIPLIER 16 // LLC * 16
// #define TABLE_ENTRY_COUNT_MULTIPLIER 10000000000 // LLC * 16
//3MB /8
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 16 / 8) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 16 ) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
#endif
//12MB
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 4) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
//24MB
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
//48MB (Default MSD-CF)
#define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
//36MB
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 4 * 3) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)
//60MB
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / 4 * 5) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)

// Table Entry Count for test OPERATION_INTENSITY_PROFILING_MODE 64 fits good. 1024 * 1024 * 2 / 64 and multi tenant switch experi.
//2K testing small entry.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / (128)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.
//4K
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / (128/2)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.
//8k
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / (128/4)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.
// 16K
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / (128/8)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.
// 32K
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2  / (128/16)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.
// 1M
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2 / (128)) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE)  // 1024 for testing small entry.














// MSHR Occupancy Threshold for Adaptive NOISY
#if defined(FSCALE_DIRECTORY_EVALUATION)
#define NOISY_MSHR_FULL_PERCENT 0.8
#else
#define NOISY_MSHR_FULL_PERCENT 0.8  // Apply penalty only if LLC MSHR < 80%
#endif



// ========== False Sharing Debug Mode ==========
// #define FALSE_SHARING_DEBUG  // Enable false sharing analysis output
// ===============================================

// ========== MSHR Pressure Debug Mode ==========
// #define MSHR_PRESSURE_DEBUG  // Enable MSHR occupancy/pressure monitoring
// ===============================================

// ========== Eviction Queue Profiling ==========
// #define COALESCING_PROFILING  // Track spatial locality in eviction queue
// ===============================================

// ========== Virtual MSHR Oracle Study ==========
// #define VIRTUAL_MSHR_ORACLE_STUDY_DEBUG  // Penalty-delayed entries don't count toward MSHR limit
// =========================







// ========== Directory Operation Intensity Profiling ==========
// #define OPERATION_INTENSITY_PROFILING_MODE  // Track directory operation latency breakdown
// ================================================================
//260316 for figure 4

// ========== Scenario Profile Selector ==========
// Define this to tag experiment scenario IDs in runtime config print.
// Example: #define SCENARIO_PROFILE 1
// #define SCENARIO_PROFILE 1
// ==============================================



// ========== [NOISY_WRITE_QUEUE] Dirty Eviction Queue ==========
#if defined(FSCALE_DIRECTORY_SCALING) && defined(FSCALE_MODE_BASELINE_98)
#define ENABLE_NOISY_WRITE_QUEUE 1
#define NOISY_WRITE_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_BASELINE)
// #define ENABLE_NOISY_WRITE_QUEUE 1  // Enable separate dirty eviction queue
#define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
// #define ENABLE_NOISY_WRITE_QUEUE 1  // Enable separate dirty eviction queue
#define NOISY_WRITE_QUEUE_SIZE 4
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
#elif defined(FSCALE_MODE_DIRECTORY_REDIRECTION)
#define ENABLE_NOISY_WRITE_QUEUE 1
#define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
// #define NOISY_WRITE_QUEUE_SIZE 16
#else
// #define ENABLE_NOISY_WRITE_QUEUE 1  // Enable separate dirty eviction queue
// #define NOISY_WRITE_QUEUE_SIZE 999999999    // Dirty eviction queue size , baseline
// #define NOISY_WRITE_QUEUE_SIZE 8    // Dirty eviction queue size , baseline
// #define NOISY_WRITE_QUEUE_SIZE 4    // Dirty eviction queue size 
// #define NOISY_WRITE_QUEUE_SIZE 2    // Dirty eviction queue size 
// #define NOISY_WRITE_QUEUE_SIZE 16    // Dirty eviction queue size 
#define NOISY_WRITE_QUEUE_SIZE 32    // Dirty eviction queue size
// #define NOISY_WRITE_QUEUE_SIZE 999999999    // Dirty eviction queue size
#endif
// ================================================================
// ================================================================
////////////////////////////////////////////////////////

// #define DEBUG_PRINT 1

// ========== Mixed Trace Debug (Main Phase) ==========
// Enable per-request C/N classification log for cpu0 in main phase.
// #define MIX_TRACE_CLASSIFY_DEBUG 1
#if defined(FSCALE_DIRECTORY_EVALUATION)
// #define SWITCH_MULTI_TENANT_DEBUG 1
// If enabled: switch ingress prints per-port C/N input+forwarded counts with global_sim_cycle.
// -> log format: [SWITCH-INGRESS-CN] gcyc=<cycle> port=<idx> in(C/N)=... moved(C/N)=...

// If enabled: switch routing is pinned by C/N class for profiling experiments.
// -> class C routes to ch 0, class N routes to ch 21 (fallback to last channel if DRAM_CHANNELS <= 21)
// #define SWITCH_MULTI_TENANT_PROFILE 1
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
// #define SWITCH_BOTTLENECK_DEBUG 1
// If enabled: switch prints per-channel RQ/WQ occupancy, add_rq fail ratio,
// and directory-full streak to localize bottlenecks under fixed routing.
#else
#define SWITCH_BOTTLENECK_DEBUG 1

// ========== CMS Congestion Control Modes ==========
// Baseline: keep both undefined.
// #define CMS_FREEZE  // Mode 1: hard throttling (temporarily block selected CPU injection)
// #define CMS_PIFO    // Mode 2: soft throttling (rank penalty in injection scheduling)
// Egress queue depth used by switch model and printed at startup.
#define SWITCH_EGRESS_QUEUE_SIZE_CONFIG 16
// ===================================================

// If enabled: switch prints per-channel RQ/WQ occupancy, add_rq fail ratio,
// and directory-full streak to localize bottlenecks under fixed routing.
#endif
constexpr uint64_t MIX_TRACE_NONCOH_ADDR_START = 0x100000000ULL;
constexpr uint64_t MIX_TRACE_NONCOH_ADDR_END = 0x103ffffc0ULL;

// Commit log throttling knobs (host-side debug).
constexpr uint64_t MIX_COMMIT_LOG_START_WINDOW = 200ULL;
constexpr uint64_t MIX_COMMIT_LOG_INTERVAL = 1000ULL;
constexpr uint64_t MIX_COMMIT_LOG_TAIL_WINDOW = 200ULL;
// Set expected counts (>0) to enable tail-window logging near completion.
constexpr uint64_t MIX_COMMIT_EXPECTED_N = 5000ULL;
constexpr uint64_t MIX_COMMIT_EXPECTED_C = 0ULL;

// C/N class-based fixed DRAM penalty (main phase).
constexpr uint64_t MIX_TRACE_N_DRAM_PENALTY = 324ULL;
constexpr uint64_t MIX_TRACE_C_DRAM_PENALTY = 648ULL;
// ====================================================

// #define NUM_CPUS 6                                                   // CPU 수 정의
#define TABLE_ENTRY_SIZE (NUM_CPUS + 58 + 2 +1 )                         // tag 58bit (64 - 6) 64byte per tag, state bit 2 bit, valid 1 bit, redirected bit 1 bit (9th bit)
#define TABLE_SIZE_MB_Per_GFD (8 * NUM_CPUS / (DRAM_CHANNELS)) // 7.2 per core LLC 2MB 니까 7 .2 폐기하고 *8 쓰기
// #define TABLE_SIZE_MB_Per_GFD 0.001 // 채널당 14.4MB

#define CHAMPSIM_TRACE_ADDR=0x270e01ef88 // 0이면 비활성화, 특정 주소로 설정하면 해당 주소 접근 시점에 로그 출력


// SWITCH MODE: 통합 디렉토리 설정
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 10MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 10 / 46) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 20MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 10 / 46 * 2) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 40MB directory size
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 4) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 60MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 10 / 46 * 6) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 80MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 10 / 46 * 8) // 모든 채널의 디렉토리를 통합한 크기
// switch mode 100MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 10 / 46 * 10) // 모든 채널의 디렉토리를 통합한 크기

//SWITCH_DRAMSIM_MODE 용 SRAM cache size sweep
// SWITCH MODE: 통합 디렉토리 설정
//debuging용
// #define SWITCH_DIRECTORY_SIZE 10// 4KB

// switch mode 1MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 1 / 46) // 1MB
// switch mode 12MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 12 / 46) // 12MB
// switch mode 24MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 24 / 46) // 24MB
// switch mode 36MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 36 / 46) // 36MB
// switch mode 48MB directory size
// #define SWITCH_DIRECTORY_SIZE (TABLE_ENTRY_COUNT * DRAM_CHANNELS * 48 / 46) // 48MB

// 16KB
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL))
// 64KB
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 4) 
// 256KB
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 16) 
// 1M
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 64) 
// 4M
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 256) 
// 16M
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 1024) 
// 32M
// #define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 2048) 
// 48M
#define SWITCH_DIRECTORY_SIZE ((((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) * TABLE_ENTRY_COUNT_MULTIPLIER / TABLE_ENTRY_SIZE) * DRAM_CHANNELS * 16ULL) / (46ULL * 1024ULL) * 3072) 


// #define DRAM_CAPACITY_MISS_MISSRATE 32 //  (1GB 일때 miss rate 32%)
// #define DRAM_CAPACITY_MISS_MISSRATE 21 // (12GB 일때 miss rate 21%)
// #define DRAM_CAPACITY_MISS_MISSRATE 19 // (24GB 일때 miss rate 19%)
// #define DRAM_CAPACITY_MISS_MISSRATE 18 // (36GB 일때 miss rate 18%)
#define DRAM_CAPACITY_MISS_MISSRATE 17 // (48GB 일때 miss rate 17%)
constexpr uint64_t SWITCH_ROUND_TRIP_PENALTY = 324; // 324 cycles penalty



// ✅ DRAM 용량별 threshold 상수 정의
// #define DRAM_CAPACITY_MISS_THRESHOLD 10000   //test
// #define DRAM_CAPACITY_MISS_THRESHOLD 5120000   // 5.12M entries (4GB 상당)
// #define DRAM_CAPACITY_MISS_THRESHOLD 10240000  // 10.24M entries (8GB 상당)
// #define DRAM_CAPACITY_MISS_THRESHOLD 20480000 // 20.48M entries (16GB 상당)
// #define DRAM_CAPACITY_MISS_THRESHOLD 40960000 // 40.96M entries (32GB 상당)




// for test
// #define SWITCH_DIRECTORY_SIZE 2600 // 모든 채널의 디렉토리를 통합한 크기

//for test
// #define TABLE_ENTRY_COUNT_MULTIPLIER 1  // 32면 32배. 1이면 LLC의 1배. 4이면 default LLC의 4배.
// #define TABLE_ENTRY_COUNT 10000
// #define TABLE_ENTRY_COUNT 2600


// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 2) / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 x1.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 4) / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 x2.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 계산 2,368,548 이게 크기 baseline.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) *2 / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 4배*2 8배.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) *4 / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 4배*4 16배.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) *8 / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 4배*4 32배.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) *16 / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 4배*4 64배.
// #define TABLE_ENTRY_COUNT ((TABLE_SIZE_MB_Per_GFD * 1024 * 1024 * 8) 32 / TABLE_ENTRY_SIZE) // 테이블 엔트리 수 4배*4 128배.
// #define TABLE_ENTRY_COUNT 10000

#if defined(FSCALE_MODE_BASELINE_98) && !defined(FSCALE_DIRECTORY_SCALING)
#define TIME_LIMIT_ENABLE
#define TIME_LIMIT_SECONDS 57600
// #define TIME_LIMIT_SECONDS 86400 // A day for seconds
#else
// #define TIME_LIMIT_ENABLE
// #define TIME_LIMIT_SECONDS 30                                                   // Time Limit for Second
#define TIME_LIMIT_SECONDS 86400 // A day for seconds
#endif
// #define TIME_LIMIT_SECONDS 172800                                                   // two day for seconds
// #define TIME_LIMIT_SECONDS 43200                                                   // Half day for seconds

#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define OCCUPANCY_98PRECENT_ENABLE_WARMUP
// #define MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP
#else
// #define OCCUPANCY_98PRECENT_ENABLE_WARMUP
#define MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP
#endif

#if defined(FSCALE_DIRECTORY_SCALING)
#define TIME_LIMIT_ENABLE_WARMUP
#define TIME_LIMIT_SECONDS_WARMUP 43200
#elif defined(FSCALE_MODE_BASELINE_98)
#define TIME_LIMIT_ENABLE_WARMUP
#define TIME_LIMIT_SECONDS_WARMUP 57600
#elif defined(FSCALE_MODE_DIRECTORY_BASELINE) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
// #define TIME_LIMIT_ENABLE_WARMUP
#define TIME_LIMIT_SECONDS_WARMUP 43200  // 12시간 warmup 
#elif defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#define TIME_LIMIT_ENABLE_WARMUP
#define TIME_LIMIT_SECONDS_WARMUP 43200
#else
#define TIME_LIMIT_ENABLE_WARMUP
#define TIME_LIMIT_SECONDS_WARMUP 3600  // 1 hour warmup for long host motivation runs
#endif
// #define TIME_LIMIT_SECONDS_WARMUP 43200 
// #define TIME_LIMIT_SECONDS_WARMUP 20 
// #define TIME_LIMIT_SECONDS_WARMUP 10



// #define DEADLOCK_CYCLE{5000000000};
#define DEADLOCK_CYCLE 10000000
// #define DEADLOCK_CYCLE{1000000000};
// #define DEADLOCK_CYCLE{30000};
// #define DEADLOCK_CYCLE{400}; // test

// 아래 셋 중에 하나만 켜야함.
// #define SDM
#if defined(FSCALE_DIRECTORY_EVALUATION)
// #define BASELINE_INVALIDATION_MODE
#else
#define BASELINE_INVALIDATION_MODE //MSD-CF
#endif
// #define REDIRECTION_MODE // MSD-CF+RED. Eviction은 변수에 따라 다름. baseline_invalidation_mode는 끄고 써야함. // switch discrete sram mode 실험 가능
// #define SWITCH_MODE //SWITCH_MODE // SWSD-CF  Sw/itch Mode with unified directory //switch unified sram mode
// #define SWITCH_DRAMSIM_MODE 1 // SWITCH_MODE + DRAMSim3 integration mode

// Command line arguments for benchmark name extraction
extern char** argv_global;
extern int argc_global;
// #define REDIRECTION_MODE // MSD-CF+RED. Eviction은 변수에 따라 다름. baseline_invalidation_mode는 끄고 써야함.


// #define EVICTION_ACCESS_THRESHOLD 1000 // Look at dram_controller.h variables.
#define EVICTION_PERCENT 100 // Look at dram_controller.h variables. // legacy. 레거시임 무시해도됨.
// #define REDIRECTION_IDEAL_MODE // Look at dram_controller.h variables.
// #define STOP_REDIRECTION_AND_EVICT
#define LRU_EVICTION_PERCENT 100 // 레거시. 미사용.


//Total latency 280ns // baseline // redirection latency sweep
#define SWITCH_MODE_ROUND_TRIP_PENALTY 324 //  90ns port 25 retimer 25 port 25 switch dcoh lookup 5 host lookup 10 -> 90 ns
// #define ROUND_TRIP_PENALTY 324 //  90ns switch mode round trip penalty. switch discrete directory 모사할건데, 그냥 msd-cf에서 latency 조절해서 모사하기.
// #define REDIRECTION_LATENCY 18 //  5ns 이거는 같은 스위치 내에서 옆 디렉토리 lookup하는거라서 5ns로 설정함.
// #define ROUND_TRIP_PENALTY 648 //  180ns
#define ROUND_TRIP_PENALTY 648 //  175ns
// #define ROUND_TRIP_PENALTY 648*3 //  for stall test
#if defined(FSCALE_DIRECTORY_EVALUATION)
#define REDIRECTION_LATENCY 360 //  100ns:  port 당 15ns 60ns + retimer 10ns씩 2번 20ns + 디렉토리 lookup 20ns 100ns.
#else
#define REDIRECTION_LATENCY 360 //  100ns:  port 당 10ns 40ns + retimer 5ns씩 2번 10ns+ 아니면 그냥 짧으니까 retimer 필요 x + 디렉토리 lookup 20ns 100ns.
#endif

// 
// #define REDIRECTION_LATENCY 288 //  80ns
// #define REDIRECTION_LATENCY 432 //  120ns
// #define REDIRECTION_LATENCY 504 //  140ns
// #define REDIRECTION_LATENCY 576 //  160ns


//Total latency 400ns
// #define ROUND_TRIP_PENALTY 922 //  256ns
// #define REDIRECTION_LATENCY 504 //  140ns

// //Total Latency 600ns
// #define ROUND_TRIP_PENALTY 1382 //  384ns
// #define REDIRECTION_LATENCY 756 //  210ns

// //Total Latency 800ns
// #define ROUND_TRIP_PENALTY 1844 //  512ns
// #define REDIRECTION_LATENCY 1008 //  280ns

// //Total Latency 1000ns
// #define ROUND_TRIP_PENALTY 2304 //  640ns
// #define REDIRECTION_LATENCY 1260 //  350ns





#include <queue>
#include <mutex>

// ========== [REFACTORING] DirectoryEntry 정의 위치 이동 ==========
// [변경] DirectoryEntry는 이제 dram_controller.h에 정의됨
// - 순환 참조 문제 해결을 위해 이동
// ===============================================================

// 메시지 구조체 정의
struct EvictionMessage {
    uint64_t evicted_p_address; // evicted address
    uint64_t evicted_v_address; // evicted address
    uint64_t cpu_bitmask;       // 요청한 CPU 정보 등 추가 데이터
    uint64_t request_cycle;

    // std::vector<uint64_t> evicted_addresse_vector;  // 여러 개의 주소를 저장

   // 생성자: evicted address, 요청한 CPU, 보낸 cycle, 완료 상태를 초기화
    EvictionMessage(uint64_t p_addr, uint64_t v_addr, uint64_t cpu_mask, uint64_t request_cycle)
        : evicted_p_address(p_addr),evicted_v_address(v_addr),  cpu_bitmask(cpu_mask), request_cycle(request_cycle){}
};

// ========== [NOISY_WITH_PENALTY] Eviction Queue Entry ==========
#if defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)
struct NoisyEvictionEntry {
    uint64_t cacheline;        // Cacheline address (full address)
    uint32_t channel_id;       // DRAM channel ID
  uint64_t cpu_mask;         // CPU mask being evicted
    uint64_t cycle_sent;       // Cycle when eviction message was sent
    bool dir_erased;           // Directory entry deletion completed?
    bool print_once;           // Already printed/counted flag
    bool is_borrowed_clean;    // True if clean entry borrowed to write queue
    
  NoisyEvictionEntry(uint64_t cl, uint32_t ch, uint64_t mask, uint64_t cycle, bool borrowed = false)
        : cacheline(cl), channel_id(ch), cpu_mask(mask), cycle_sent(cycle), 
          dir_erased(false), print_once(false), is_borrowed_clean(borrowed) {}
};

// Per-LLC noisy eviction queues ((NUM_CPUS+1)/2 LLCs for odd NUM_CPUS)
extern std::array<std::deque<NoisyEvictionEntry>, (NUM_CPUS+1)/2> noisy_eviction_queues;

#if ENABLE_NOISY_WRITE_QUEUE
// Per-LLC dirty eviction queues (separate from clean evictions)
extern std::array<std::deque<NoisyEvictionEntry>, (NUM_CPUS+1)/2> noisy_write_queues;
#endif
#endif
// ================================================================



// 공용 큐와 뮤텍스 정의
// extern std::queue<EvictionMessage> eviction_queue; // eviction 메시지를 담을 큐
// champsim.h에 eviction_queue 배열 선언
extern std::unordered_map<int, std::queue<EvictionMessage>> eviction_queue;

extern std::queue<EvictionMessage> cache_miss_eviction_queue; // eviction 메시지를 담을 큐

#ifdef NOISY_WITHOUT_PENALTY
extern std::array<std::queue<EvictionMessage>, DRAM_CHANNELS> invalidation_queue; // NOISY_WITHOUT_PENALTY용 invalidation queue
#endif



namespace champsim
{
struct deadlock : public std::exception {
  const uint32_t which;
  explicit deadlock(uint32_t cpu) : which(cpu) {}
};


// #ifdef DEBUG_PRINT
// constexpr bool debug_print = true;
// #else
// constexpr bool debug_print = false;
// #endif
constexpr bool debug_print = false;

} // namespace champsim



// ✅ Switch access count 전역 변수 선언
extern uint64_t switch_access_count;

// ✅ Total DRAM access count 전역 변수 선언 (모든 채널 합산)
extern uint64_t total_dram_access;

// Runtime phase control mode:
// - default: instruction-based (-w/-i)
// - time mode: -hour or -second
extern bool runtime_time_mode_enabled;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
extern bool runtime_skip_warmup;
#endif
extern uint64_t runtime_main_time_limit_seconds;
extern double runtime_warmup_target_occupancy;
extern std::vector<uint64_t> runtime_last_warmup_instr;
extern std::vector<uint64_t> runtime_last_main_instr;
extern bool runtime_time_mode_force_stop;

// ✅ [NOISY_WITH_PENALTY] Queue full stall count 전역 변수 선언
#if defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)
extern uint64_t global_queue_full_stall_count;
extern uint64_t global_noisy_dir_erase;
#if defined(FSCALE_MODE_BASELINE_98) || defined(FSCALE_MODE_DIRECTORY_REDIRECTION) || defined(FSCALE_MODE_EVICTION_BUFFER) || defined(FSCALE_MODE_EVICTION_REDIRECTION) || defined(FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE)
#ifdef NOISY_QUEUE_FULL_ONE_SHOT
extern uint64_t global_queue_full_one_shot_fallback_count;
#endif
#endif
#endif

#endif
