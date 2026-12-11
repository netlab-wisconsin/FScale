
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

#include <algorithm>
#include <ctime>
#include <fstream>
#include <numeric>
#include <string>
#include <vector>

#include "champsim.h"
#include "champsim_constants.h"
#include "core_inst.inc"
#include "phase_info.h"
#include "stats_printer.h"
#include "tracereader.h"
#include "vmem.h"
#include <CLI/CLI.hpp>
#include <fmt/core.h>

// extern uint64_t global_sim_cycle;   // by_mj

// ✅ Switch access count 전역 변수 정의

namespace champsim
{
std::vector<phase_stats> main(environment& env, std::vector<phase_info>& phases, std::vector<tracereader>& traces);
}

std::string get_current_time_as_string()
{
  std::time_t now = std::time(nullptr);
  std::tm local_time = *std::localtime(&now);

  std::ostringstream oss;
  oss << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

std::string get_command_line_as_string(int argc, char** argv)
{
  std::ostringstream oss;
  for (int i = 0; i < argc; ++i) {
    if (i > 0)
      oss << ' ';
    oss << argv[i];
  }
  return oss.str();
}

// Global variables for benchmark name extraction
char** argv_global = nullptr;
int argc_global = 0;

int main(int argc, char** argv)
{
  // Store command line arguments globally
  argc_global = argc;
  argv_global = argv;
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else

#ifdef CMS_PIFO
  fmt::print("[CMS_MODE] CMS_PIFO enabled: host-queue blocked background skip is active.\n");
#elif defined(CMS_FREEZE)
  fmt::print("[CMS_MODE] CMS_FREEZE enabled: hard-throttle injection blocking is active.\n");
#else
  fmt::print("[CMS_MODE] CMS disabled: baseline scheduling.\n");
#endif
  fmt::print("[EGRESS_QUEUE] SWITCH_EGRESS_QUEUE_SIZE={}\n", SWITCH_EGRESS_QUEUE_SIZE_CONFIG);
#endif
  
  
  
  // Start time stamp by mj
  auto start_time = std::chrono::steady_clock::now();

  champsim::configured::generated_environment gen_environment{};

  // Normalize user-friendly single-dash long options for CLI11 parsing.
  std::vector<std::string> normalized_args;
  normalized_args.reserve(argc);
  for (int i = 0; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "-hour")
      arg = "--hour";
    else if (arg == "-second")
      arg = "--second";
    normalized_args.push_back(std::move(arg));
  }

  std::vector<char*> normalized_argv;
  normalized_argv.reserve(normalized_args.size());
  for (auto& arg : normalized_args)
    normalized_argv.push_back(const_cast<char*>(arg.c_str()));

  int parse_argc = static_cast<int>(normalized_argv.size());
  char** parse_argv = normalized_argv.data();

  CLI::App app{"A microarchitecture simulator for research and education"};

  bool knob_cloudsuite{false};
  uint64_t warmup_instructions = 0;
  uint64_t simulation_instructions = std::numeric_limits<uint64_t>::max();
  uint64_t runtime_limit_hours = 0;
  uint64_t runtime_limit_seconds = 0;
  std::string json_file_name;
  std::vector<std::string> trace_names;

  auto set_heartbeat_callback = [&](auto) {
    for (O3_CPU& cpu : gen_environment.cpu_view())
      cpu.show_heartbeat = false;
  };

  app.add_flag("-c,--cloudsuite", knob_cloudsuite, "Read all traces using the cloudsuite format");
  app.add_flag("--hide-heartbeat", set_heartbeat_callback, "Hide the heartbeat output");
  auto warmup_instr_option = app.add_option("-w,--warmup-instructions", warmup_instructions, "The number of instructions in the warmup phase");
  auto deprec_warmup_instr_option =
      app.add_option("--warmup_instructions", warmup_instructions, "[deprecated] use --warmup-instructions instead")->excludes(warmup_instr_option);
  auto sim_instr_option = app.add_option("-i,--simulation-instructions", simulation_instructions,
                                         "The number of instructions in the detailed phase. If not specified, run to the end of the trace.");
  auto deprec_sim_instr_option =
      app.add_option("--simulation_instructions", simulation_instructions, "[deprecated] use --simulation-instructions instead")->excludes(sim_instr_option);

    auto hour_mode_option = app.add_option("--hour", runtime_limit_hours,
#if defined(FSCALE_DIRECTORY_EVALUATION)
                       "Time mode: ignore -w/-i, warmup until 90% directory occupancy, then run main phase for N hours");
#else
                       "Time mode: run main phase for N hours (default warmup: occupancy target). Use -w 0 to skip warmup.");
#endif
    auto second_mode_option = app.add_option("--second", runtime_limit_seconds,
#if defined(FSCALE_DIRECTORY_EVALUATION)
                         "Time mode(debug): same as -hour but in seconds");
#else
                         "Time mode(debug): same as -hour but in seconds. Use -w 0 to skip warmup.");
#endif

#if defined(FSCALE_DIRECTORY_EVALUATION)
    hour_mode_option->excludes(warmup_instr_option)->excludes(deprec_warmup_instr_option)->excludes(sim_instr_option)->excludes(deprec_sim_instr_option)
#else
    hour_mode_option->excludes(sim_instr_option)->excludes(deprec_sim_instr_option)
#endif
      ->excludes(second_mode_option);
#if defined(FSCALE_DIRECTORY_EVALUATION)
    second_mode_option->excludes(warmup_instr_option)->excludes(deprec_warmup_instr_option)->excludes(sim_instr_option)->excludes(deprec_sim_instr_option)
#else
    second_mode_option->excludes(sim_instr_option)->excludes(deprec_sim_instr_option)
#endif
      ->excludes(hour_mode_option);
#if defined(FSCALE_DIRECTORY_EVALUATION)
    warmup_instr_option->excludes(hour_mode_option)->excludes(second_mode_option);
    deprec_warmup_instr_option->excludes(hour_mode_option)->excludes(second_mode_option);
#endif
    sim_instr_option->excludes(hour_mode_option)->excludes(second_mode_option);
    deprec_sim_instr_option->excludes(hour_mode_option)->excludes(second_mode_option);

  auto json_option =
      app.add_option("--json", json_file_name, "The name of the file to receive JSON output. If no name is specified, stdout will be used")->expected(0, 1);

  app.add_option("traces", trace_names, "The paths to the traces")->required()->expected(NUM_CPUS)->check(CLI::ExistingFile);

  CLI11_PARSE(app, parse_argc, parse_argv);

  const bool warmup_given = (warmup_instr_option->count() > 0) || (deprec_warmup_instr_option->count() > 0);
  const bool simulation_given = (sim_instr_option->count() > 0) || (deprec_sim_instr_option->count() > 0);
  const bool hour_mode_given = (hour_mode_option->count() > 0);
  const bool second_mode_given = (second_mode_option->count() > 0);
  const bool time_mode_given = hour_mode_given || second_mode_given;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
  const bool skip_warmup_in_time_mode = time_mode_given && warmup_given && (warmup_instructions == 0);
#endif

  if (deprec_warmup_instr_option->count() > 0)
    fmt::print("WARNING: option --warmup_instructions is deprecated. Use --warmup-instructions instead.\n");

  if (deprec_sim_instr_option->count() > 0)
    fmt::print("WARNING: option --simulation_instructions is deprecated. Use --simulation-instructions instead.\n");

  if (simulation_given && !warmup_given)
    warmup_instructions = simulation_instructions * 4 / 10; // 60%

  // Configure runtime phase control mode.
  runtime_time_mode_enabled = time_mode_given;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
  runtime_skip_warmup = skip_warmup_in_time_mode;
#endif
  runtime_warmup_target_occupancy = 90.0;
  if (hour_mode_given)
    runtime_main_time_limit_seconds = runtime_limit_hours * 3600;
  else if (second_mode_given)
    runtime_main_time_limit_seconds = runtime_limit_seconds;
  else
    runtime_main_time_limit_seconds = 0;

  if (time_mode_given) {
    // In time mode, instruction limits are intentionally ignored.
#if defined(FSCALE_DIRECTORY_EVALUATION)
    warmup_instructions = 0;
#endif
    simulation_instructions = std::numeric_limits<uint64_t>::max();
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
    if (!warmup_given)
      warmup_instructions = 0;

    if (warmup_given && warmup_instructions > 0) {
      fmt::print("WARNING: In time mode, -w > 0 is ignored. Using occupancy-based warmup target {:.1f}% before main phase.\n",
                 runtime_warmup_target_occupancy);
      warmup_instructions = 0;
    }
#endif
  }

  std::vector<champsim::tracereader> traces;
  std::transform(
      std::begin(trace_names), std::end(trace_names), std::back_inserter(traces),
      [knob_cloudsuite, repeat = (simulation_given || time_mode_given), i = uint8_t(0)](auto name) mutable {
        return get_tracereader(name, i++, knob_cloudsuite, repeat);
      });

#if defined(FSCALE_DIRECTORY_EVALUATION)
  std::vector<champsim::phase_info> phases{
      {champsim::phase_info{"Warmup", true, warmup_instructions, std::vector<std::size_t>(std::size(trace_names), 0), trace_names},
       champsim::phase_info{"Simulation", false, simulation_instructions, std::vector<std::size_t>(std::size(trace_names), 0), trace_names}}};
#else
  std::vector<champsim::phase_info> phases{};
  if (!runtime_skip_warmup) {
    phases.push_back(
        champsim::phase_info{"Warmup", true, warmup_instructions, std::vector<std::size_t>(std::size(trace_names), 0), trace_names});
  }
  phases.push_back(
      champsim::phase_info{"Simulation", false, simulation_instructions, std::vector<std::size_t>(std::size(trace_names), 0), trace_names});
#endif

  for (auto& p : phases)
    std::iota(std::begin(p.trace_index), std::end(p.trace_index), 0);

  fmt::print("\n=====Current Date: {}=====\n", get_current_time_as_string());
  fmt::print("Command Line: {}\n", get_command_line_as_string(argc, argv));
  if (runtime_time_mode_enabled) {
    fmt::print("Run Mode: TIME ({}) | Warmup target occupancy: {:.1f}% | Simulation total time limit: {} sec\n",
               hour_mode_given ? "-hour" : "-second", runtime_warmup_target_occupancy, runtime_main_time_limit_seconds);
  } else {
    fmt::print("Run Mode: INSTRUCTION (-w/-i)\n");
  }
  fmt::print("*** ChampSim Multicore Out-of-Order Simulator ***\nWarmup Instructions: {}\nSimulation Instructions: {}\nNumber of CPUs: {}\nPage size: {}\n\n",
#if defined(FSCALE_DIRECTORY_EVALUATION)
             phases.at(0).length, phases.at(1).length, std::size(gen_environment.cpu_view()), PAGE_SIZE);
#else
             warmup_instructions, simulation_instructions, std::size(gen_environment.cpu_view()), PAGE_SIZE);

  if (runtime_skip_warmup)
    fmt::print("[TIME_MODE] Warmup skipped by user request (-w 0 with -hour/-second).\n");
#endif

  fmt::print("\n=== Configuration Parameters ===\n");
  fmt::print("NUM_CPUS: {}\n", NUM_CPUS);
  fmt::print("TABLE_ENTRY_SIZE: {} bits\n", TABLE_ENTRY_SIZE);
  fmt::print("TABLE_SIZE_MB_Per_GFD: {} MB\n", TABLE_SIZE_MB_Per_GFD);
  // TABLE_ENTRY_COUNT 용량 계산 (250406 entries = 46MB 기준)
  double table_size_ratio = (double)TABLE_ENTRY_COUNT / 250406.0;
  double table_size_mb = 46.0 * table_size_ratio;
  if (table_size_mb >= 1.0) {
    fmt::print("TABLE_ENTRY_COUNT: {} (LLC x{}) ({:.2f} MB)\n", TABLE_ENTRY_COUNT, TABLE_ENTRY_COUNT_MULTIPLIER, table_size_mb);
  } else {
    fmt::print("TABLE_ENTRY_COUNT: {} (LLC x{}) ({:.2f} KB)\n", TABLE_ENTRY_COUNT, TABLE_ENTRY_COUNT_MULTIPLIER, table_size_mb * 1024);
  }
  fmt::print("DEBUG_PRINT_INTERVAL: {}\n", DEBUG_PRINT_INTERVAL);
  #ifdef TIME_LIMIT_ENABLE
  fmt::print("TIME_LIMIT_ENABLE: {}\n", true);
  #else
  fmt::print("TIME_LIMIT_ENABLE: {}\n", false);
  #endif
  fmt::print("TIME_LIMIT_SECONDS: {} seconds ({} days)\n", TIME_LIMIT_SECONDS, TIME_LIMIT_SECONDS / 86400);
  fmt::print("DEADLOCK_CYCLE: {}\n", DEADLOCK_CYCLE);
  #ifdef TIME_LIMIT_ENABLE_WARMUP
  fmt::print("TIME_LIMIT_ENABLE_WARMUP: {}\n", true);
  #else
  fmt::print("TIME_LIMIT_ENABLE_WARMUP: {}\n", false);
  #endif
  fmt::print("TIME_LIMIT_SECONDS_WARMUP: {}\n", TIME_LIMIT_SECONDS_WARMUP);
  #ifdef OCCUPANCY_98PRECENT_ENABLE_WARMUP
  fmt::print("OCCUPANCY_98PRECENT_ENABLE_WARMUP: {}\n", true);
  #else
  fmt::print("OCCUPANCY_98PRECENT_ENABLE_WARMUP: {}\n", false);
  #endif
  
  #ifdef MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP
  fmt::print("MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP: {}\n", true);
  #else
  fmt::print("MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP: {}\n", false);
  #endif

  #ifdef SDM
  fmt::print("SDM: {}\n", true);
  #else
  fmt::print("SDM: {}\n", false);
  #endif

  

    #ifdef SWITCH_MODE
  fmt::print("SWITCH_MODE: {}\n", true);
  #else
  fmt::print("SWITCH_MODE: {}\n", false); 
  #endif

  #ifdef SWITCH_DRAMSIM_MODE
  fmt::print("SWITCH_DRAMSIM_MODE: {}\n", true);
  // 250406 entries = 46MB 기준으로 계산
  double size_ratio = (double)SWITCH_DIRECTORY_SIZE / DRAM_CHANNELS / 250406.0;
  double total_size_mb = 46.0 * size_ratio;
  
  if (total_size_mb >= 1.0) {
    fmt::print("SWITCH_DIRECTORY_SIZE: {} entries ({:.2f} MB)\n", 
               SWITCH_DIRECTORY_SIZE, total_size_mb);
  } else {
    fmt::print("SWITCH_DIRECTORY_SIZE: {} entries ({:.2f} KB)\n", 
               SWITCH_DIRECTORY_SIZE, total_size_mb * 1024);
  }
  #else
  fmt::print("SWITCH_DRAMSIM_MODE: {}\n", false);
  #endif
  
  #ifdef BASELINE_INVALIDATION_MODE
  fmt::print("BASELINE_INVALIDATION_MODE: {}\n", true);
  #else
  fmt::print("BASELINE_INVALIDATION_MODE: {}\n", false);
  #endif

  #ifdef NOISY_WITHOUT_PENALTY
  fmt::print("NOISY_WITHOUT_PENALTY: {}\n", true);
  #else
  fmt::print("NOISY_WITHOUT_PENALTY: {}\n", false);
  #endif

    #ifdef COALESCING_PROFILING
  fmt::print("COALESCING_PROFILING: {}\n", true);
  #else
  fmt::print("COALESCING_PROFILING: {}\n", false);
  #endif
  
      #ifdef ENABLE_NOISY_WRITE_QUEUE
  fmt::print("ENABLE_NOISY_WRITE_QUEUE: {}\n", true);
  #else
  fmt::print("ENABLE_NOISY_WRITE_QUEUE: {}\n", false);
  #endif
  
    
#ifdef ENABLE_NOISY_WRITE_QUEUE
  fmt::print("NOISY_WRITE_QUEUE_SIZE: {}, {} Entry per core\n", NOISY_WRITE_QUEUE_SIZE, NOISY_WRITE_QUEUE_SIZE/2);
  #else
  fmt::print("NOISY_WRITE_QUEUE_SIZE: {}, {} Entry per core\n", NOISY_WRITE_QUEUE_SIZE, NOISY_WRITE_QUEUE_SIZE/2);
  #endif

    #ifdef NOISY_WITH_PENALTY
  fmt::print("NOISY_WITH_PENALTY: {}\n", true);
    {
      const int num_cpus_for_llc=2;
      fmt::print("NOISY_EVICTION_QUEUE_SIZE: {} ({} Entry per core)\n", NOISY_EVICTION_QUEUE_SIZE, NOISY_EVICTION_QUEUE_SIZE / num_cpus_for_llc);
    }
  fmt::print("NOISY_MSHR_FULL_PERCENT: {:.2f} ({:.0f}%)\n", NOISY_MSHR_FULL_PERCENT, NOISY_MSHR_FULL_PERCENT * 100);
  
  #else
  fmt::print("NOISY_WITH_PENALTY: {}\n", false);
  #endif

  #ifdef NOISY_WITH_FULL_PREDICTION
  fmt::print("NOISY_WITH_FULL_PREDICTION: {}\n", true);
  {
    const auto total_cpu_num = std::size(gen_environment.cpu_view());
    const auto llc_count = static_cast<std::size_t>(std::count_if(
        std::begin(gen_environment.cache_view()), std::end(gen_environment.cache_view()),
        [](const auto& cache) { return cache.NAME.find("LLC") != std::string::npos; }));
    const auto cpu_num = (llc_count > 0) ? ((total_cpu_num + llc_count - 1) / llc_count) : total_cpu_num;
    const auto qsize_per_core = (cpu_num > 0) ? (NOISY_EVICTION_QUEUE_SIZE / cpu_num) : 0;
    fmt::print("NOISY_EVICTION_QUEUE_SIZE: {} ({} Entry per core)\n", NOISY_EVICTION_QUEUE_SIZE, qsize_per_core);
  }
  fmt::print("NOISY_MSHR_FULL_PERCENT: {:.2f} ({:.0f}%)\n", NOISY_MSHR_FULL_PERCENT, NOISY_MSHR_FULL_PERCENT * 100);
  #else
  fmt::print("NOISY_WITH_FULL_PREDICTION: {}\n", false);
  #endif

  #if !defined(NOISY_WITH_PENALTY) && !defined(NOISY_WITHOUT_PENALTY) && !defined(NOISY_WITH_FULL_PREDICTION)
    fmt::print("SILENT EVICTION: {}\n", true);
#else
    fmt::print("SILENT EVICTION: {}\n", false);
#endif

#ifdef FALSE_SHARING_DEBUG
  fmt::print("FALSE_SHARING_DEBUG: {}\n", true);
#else
  fmt::print("FALSE_SHARING_DEBUG: {}\n", false);
#endif

#ifdef MSHR_PRESSURE_DEBUG
  fmt::print("MSHR_PRESSURE_DEBUG: {}\n", true);
#else
  fmt::print("MSHR_PRESSURE_DEBUG: {}\n", false);
#endif

#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
  fmt::print("VIRTUAL_MSHR_ORACLE_STUDY_DEBUG: {}\n", true);
  fmt::print("  -> Penalty-delayed MSHR entries do NOT count toward MSHR_SIZE limit\n");
#else
  fmt::print("VIRTUAL_MSHR_ORACLE_STUDY_DEBUG: {}\n", false);
#endif

#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef SWITCH_MULTI_TENANT_DEBUG
  fmt::print("SWITCH_MULTI_TENANT_DEBUG: {}\n", true);
  fmt::print("  -> Switch ingress prints per-port C/N in/moved counts at global_sim_cycle\n");
#else
  fmt::print("SWITCH_MULTI_TENANT_DEBUG: {}\n", false);
#endif

#ifdef SWITCH_MULTI_TENANT_PROFILE
  fmt::print("SWITCH_MULTI_TENANT_PROFILE: {}\n", true);
  fmt::print("  -> Routing profile pins class C->ch0 and class N->ch21 (fallback to last channel when unavailable)\n");
#else
  fmt::print("SWITCH_MULTI_TENANT_PROFILE: {}\n", false);
#endif
#else
#ifdef SWITCH_BOTTLENECK_DEBUG
  fmt::print("SWITCH_BOTTLENECK_DEBUG: {}\n", true);
  fmt::print("  -> Prints switch egress-queue occupancy/CPU-share and per-channel directory-full streak\n");
#else
  fmt::print("SWITCH_BOTTLENECK_DEBUG: {}\n", false);
#endif
#endif

#ifdef SWITCH_CACHE_CONFIG
  fmt::print("SWITCH_CACHE_CONFIG: {}\n", true);
  fmt::print("SWITCH_CACHE_SIZE: {} entries\n", SWITCH_CACHE_SIZE);
#else
  fmt::print("SWITCH_CACHE_CONFIG: {}\n", false);
#endif

#ifdef OPERATION_INTENSITY_PROFILING_MODE
  fmt::print("OPERATION_INTENSITY_PROFILING_MODE: {}\n", true);
  fmt::print("  -> Tracking directory operation latency breakdown per channel (Channel 0 focus)\n");
#else
  fmt::print("OPERATION_INTENSITY_PROFILING_MODE: {}\n", false);
#endif

//260316 for figure 4
#ifdef SCENARIO_PROFILE
  fmt::print("SCENARIO_PROFILE: {}\n", true);
  fmt::print("  -> Tracking Scenario Profile for figure 4. with multi sharers\n");
#else
  fmt::print("SCENARIO_PROFILE: {}\n", false);
#endif

  #ifdef REDIRECTION_MODE
  fmt::print("REDIRECTION_MODE: {}\n", true);
  fmt::print("SEGMENT_SIZE: {}\n", SEGMENT_SIZE);
  fmt::print("SUB_SEGMENT_COUNT: {}\n", SUB_SEGMENT_COUNT);
  #else
  fmt::print("REDIRECTION_MODE: {}\n", false);
  #endif

  #ifdef REDIRECTION_WITH_BASELINE
  fmt::print("REDIRECTION_WITH_BASELINE: {}\n", true);
  #else
  fmt::print("REDIRECTION_WITH_BASELINE: {}\n", false);
  #endif

  #ifdef DRAM_CAPACITY_MISS_MISSRATE
  fmt::print("DRAM_CAPACITY_MISS_MISSRATE: {}\n", DRAM_CAPACITY_MISS_MISSRATE);
  #else
  fmt::print("DRAM_CAPACITY_MISS_MISSRATE: {}\n", false);
  #endif

  #ifdef REDIRECTION_IDEAL_MODE
  fmt::print("REDIRECTION_IDEAL_MODE: {}\n", true);
  #else
  fmt::print("REDIRECTION_IDEAL_MODE: {}\n", false);
  #endif

  #ifdef EVICTION_ACCESS_THRESHOLD
  fmt::print("EVICTION_ACCESS_THRESHOLD: {}\n", EVICTION_ACCESS_THRESHOLD);
  #else
  fmt::print("EVICTION_ACCESS_THRESHOLD: {}\n", false);
  #endif

  #ifdef EVICTION_PERCENT
  fmt::print("EVICTION_PERCENT: {}\n", EVICTION_PERCENT);
  #else
  fmt::print("EVICTION_PERCENT: {}\n", false);
  #endif

  #ifdef STOP_REDIRECTION_AND_EVICT
  fmt::print("STOP_REDIRECTION_AND_EVICT: {}\n", true);
  #else
  fmt::print("STOP_REDIRECTION_AND_EVICT: {}\n", false);
  #endif

#ifdef EVICTION_INTERVAL
  fmt::print("EVICTION_INTERVAL: {}\n", EVICTION_INTERVAL);
  #else
  fmt::print("EVICTION_INTERVAL: {}\n", false);
  #endif

  #ifdef REDIRECTION_EVICTION_PERCENT
  fmt::print("REDIRECTION_EVICTION_PERCENT: {}\n", REDIRECTION_EVICTION_PERCENT);
  #else
  fmt::print("REDIRECTION_EVICTION_PERCENT: {}\n", false);
  #endif

  #ifdef ROUND_TRIP_PENALTY
  fmt::print("ROUND_TRIP_PENALTY: {} cycles {} ns\n", ROUND_TRIP_PENALTY, ROUND_TRIP_PENALTY / 3.6 );
  #else
  fmt::print("ROUND_TRIP_PENALTY: {}\n", false);
  #endif

  #ifdef REDIRECTION_LATENCY
  fmt::print("REDIRECTION_LATENCY: {} cycles {} ns\n", REDIRECTION_LATENCY, REDIRECTION_LATENCY / 3.6 );
  #else
  fmt::print("REDIRECTION_LATENCY: {}\n", false);
  #endif

  fmt::print("=============================\n\n");

  // if(global_sim_cycle % 100000 == 0){
  //   for (int i = 0; i < occupancy_vec.size(); ++i) {
  //       fmt::print("Channel {} occupancy: {:.2f}%\n", i, occupancy_vec[i]);
  //   }
  // }

  // ========== [FALSE SHARING] Initialize LLC pointers ==========
  extern std::vector<CACHE*> g_llc_caches;
  g_llc_caches.clear();
#ifdef MSHR_PRESSURE_DEBUG
  extern std::vector<CACHE*> g_l1i_caches;
  extern std::vector<CACHE*> g_l1d_caches;
  extern std::vector<CACHE*> g_l2c_caches;
  g_l1i_caches.clear();
  g_l1d_caches.clear();
  g_l2c_caches.clear();
#endif
  for (CACHE& cache : gen_environment.cache_view()) {
    if (cache.NAME.find("LLC") != std::string::npos) {
      g_llc_caches.push_back(&cache);
    }
#ifdef MSHR_PRESSURE_DEBUG
    else if (cache.NAME.find("L1I") != std::string::npos) {
      g_l1i_caches.push_back(&cache);
    }
    else if (cache.NAME.find("L1D") != std::string::npos) {
      g_l1d_caches.push_back(&cache);
    }
    else if (cache.NAME.find("L2C") != std::string::npos) {
      g_l2c_caches.push_back(&cache);
    }
#endif
  }
  fmt::print("[FALSE_SHARING_INIT] Found {} LLC caches\n", g_llc_caches.size());
#ifdef MSHR_PRESSURE_DEBUG
  fmt::print("[MSHR_PRESSURE_INIT] Found {} L1I, {} L1D, {} L2C caches\n", 
             g_l1i_caches.size(), g_l1d_caches.size(), g_l2c_caches.size());
#endif
  // ================================================================

  auto phase_stats = champsim::main(gen_environment, phases, traces);

  fmt::print("\nChampSim completed all CPUs\n\n");

  if (runtime_time_mode_force_stop) {
    fmt::print("[TIME_MODE] Forced-stop run: printing partial final ChampSim stats snapshot.\n");
  }
  champsim::plain_printer{std::cout}.print(phase_stats);

  for (CACHE& cache : gen_environment.cache_view())
    cache.impl_prefetcher_final_stats();

  for (CACHE& cache : gen_environment.cache_view())
    cache.impl_replacement_final_stats();

  if (json_option->count() > 0) {
    if (json_file_name.empty()) {
      champsim::json_printer{std::cout}.print(phase_stats);
    } else {
      std::ofstream json_file{json_file_name};
      champsim::json_printer{json_file}.print(phase_stats);
    }
  }

  fmt::print("\nCurrent Date: {}\n", get_current_time_as_string());

  // Record end time
  auto end_time = std::chrono::steady_clock::now();
  auto total_duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

  // Convert to days, hours, minutes, seconds
  auto days = total_duration.count() / (24 * 3600);
  auto hours = (total_duration.count() % (24 * 3600)) / 3600;
  auto minutes = (total_duration.count() % 3600) / 60;
  auto seconds = total_duration.count() % 60;

  fmt::print("\n=====Simulation Time: {:02d}day {:02d}hours {:02d}min {:02d}sec=====\n", days, hours, minutes, seconds);

#if defined(NOISY_WITH_PENALTY) || defined(NOISY_WITH_FULL_PREDICTION)
  // ========== [NOISY] Global Statistics ==========
  extern uint64_t global_queue_full_stall_count;
  extern uint64_t global_noisy_dir_erase;
  extern uint64_t global_noisy_dir_erase_candidate_zero;
  extern uint64_t global_noisy_dir_erase_candidate_nonzero;
  extern uint64_t global_full_prediction_one_shared;
  extern uint64_t global_full_prediction_insertion;
  extern uint64_t global_prediction_cpu_shared_more_than_two;
  extern uint64_t global_queue_replacement_count;
  
  fmt::print("\n========== [NOISY EVICTION STATISTICS] ==========\n");
  fmt::print("global_queue_full_stall_count: {}\n", global_queue_full_stall_count);
  fmt::print("global_queue_replacement_count: {}\n", global_queue_replacement_count);
  fmt::print("global_noisy_dir_erase: {}\n", global_noisy_dir_erase);
  fmt::print("global_noisy_dir_erase_candidate_zero: {}\n", global_noisy_dir_erase_candidate_zero);
  fmt::print("global_noisy_dir_erase_candidate_nonzero: {}\n", global_noisy_dir_erase_candidate_nonzero);
  fmt::print("global_full_prediction_one_shared: {}\n", global_full_prediction_one_shared);
  fmt::print("global_full_prediction_insertion: {}\n", global_full_prediction_insertion);
  fmt::print("global_prediction_cpu_shared_more_than_two: {}\n", global_prediction_cpu_shared_more_than_two);
#if ENABLE_NOISY_WRITE_QUEUE
  extern uint64_t global_write_queue_full_stall_count;
  extern uint64_t global_clean_eviction_count;
  extern uint64_t global_dirty_eviction_count;
  extern uint64_t global_borrowed_write_queue_count;
  extern uint64_t global_both_queues_full_stall_count;
  fmt::print("global_write_queue_full_stall_count: {}\n", global_write_queue_full_stall_count);
  fmt::print("global_clean_eviction_count: {}\n", global_clean_eviction_count);
  fmt::print("global_dirty_eviction_count: {}\n", global_dirty_eviction_count);
  fmt::print("global_borrowed_write_queue_count: {}\n", global_borrowed_write_queue_count);
  fmt::print("global_both_queues_full_stall_count: {}\n", global_both_queues_full_stall_count);
  fmt::print("clean/dirty ratio: {:.2f}%/{:.2f}%\n", 
             (global_clean_eviction_count + global_dirty_eviction_count) > 0 
               ? 100.0 * global_clean_eviction_count / (global_clean_eviction_count + global_dirty_eviction_count) : 0.0,
             (global_clean_eviction_count + global_dirty_eviction_count) > 0 
               ? 100.0 * global_dirty_eviction_count / (global_clean_eviction_count + global_dirty_eviction_count) : 0.0);
#endif
#ifdef VIRTUAL_MSHR_ORACLE_STUDY_DEBUG
  extern uint64_t global_total_penalty_assigned;
  extern uint64_t global_virtual_mshr_allowed_count;
  fmt::print("global_total_penalty_assigned: {} (Virtual MSHR Oracle)\n", global_total_penalty_assigned);
  fmt::print("global_virtual_mshr_allowed_count: {} (requests allowed by Virtual MSHR)\n", global_virtual_mshr_allowed_count);
#endif
  fmt::print("=================================================\n");
#endif

#ifdef MSHR_PRESSURE_DEBUG
  // ========== [MSHR_PRESSURE_DEBUG] Final Statistics ==========
  extern uint64_t global_mshr_full_count_LLC_0, global_mshr_full_count_LLC_1, global_mshr_full_count_LLC_2, global_mshr_full_count_LLC_3;
  extern uint64_t global_mshr_full_count_L2C_0, global_mshr_full_count_L2C_1, global_mshr_full_count_L2C_2, global_mshr_full_count_L2C_3, global_mshr_full_count_L2C_4, global_mshr_full_count_L2C_5;
  extern uint64_t global_mshr_full_count_L1D_0, global_mshr_full_count_L1D_1, global_mshr_full_count_L1D_2, global_mshr_full_count_L1D_3, global_mshr_full_count_L1D_4, global_mshr_full_count_L1D_5;
  extern uint64_t global_mshr_full_count_L1I_0, global_mshr_full_count_L1I_1, global_mshr_full_count_L1I_2, global_mshr_full_count_L1I_3, global_mshr_full_count_L1I_4, global_mshr_full_count_L1I_5;
  
  fmt::print("\n========== [MSHR PRESSURE STATISTICS] ==========\n");
  
  fmt::print("\n--- L1I MSHR Full Counts ---\n");
  fmt::print("L1I_0: {} | L1I_1: {} | L1I_2: {} | L1I_3: {} | L1I_4: {} | L1I_5: {}\n",
             global_mshr_full_count_L1I_0, global_mshr_full_count_L1I_1, global_mshr_full_count_L1I_2,
             global_mshr_full_count_L1I_3, global_mshr_full_count_L1I_4, global_mshr_full_count_L1I_5);
  uint64_t total_l1i = global_mshr_full_count_L1I_0 + global_mshr_full_count_L1I_1 + global_mshr_full_count_L1I_2 + 
                       global_mshr_full_count_L1I_3 + global_mshr_full_count_L1I_4 + global_mshr_full_count_L1I_5;
  fmt::print("Total L1I MSHR full: {}\n", total_l1i);
  
  fmt::print("\n--- L1D MSHR Full Counts ---\n");
  fmt::print("L1D_0: {} | L1D_1: {} | L1D_2: {} | L1D_3: {} | L1D_4: {} | L1D_5: {}\n",
             global_mshr_full_count_L1D_0, global_mshr_full_count_L1D_1, global_mshr_full_count_L1D_2,
             global_mshr_full_count_L1D_3, global_mshr_full_count_L1D_4, global_mshr_full_count_L1D_5);
  uint64_t total_l1d = global_mshr_full_count_L1D_0 + global_mshr_full_count_L1D_1 + global_mshr_full_count_L1D_2 + 
                       global_mshr_full_count_L1D_3 + global_mshr_full_count_L1D_4 + global_mshr_full_count_L1D_5;
  fmt::print("Total L1D MSHR full: {}\n", total_l1d);
  
  fmt::print("\n--- L2C MSHR Full Counts ---\n");
  fmt::print("L2C_0: {} | L2C_1: {} | L2C_2: {} | L2C_3: {} | L2C_4: {} | L2C_5: {}\n",
             global_mshr_full_count_L2C_0, global_mshr_full_count_L2C_1, global_mshr_full_count_L2C_2,
             global_mshr_full_count_L2C_3, global_mshr_full_count_L2C_4, global_mshr_full_count_L2C_5);
  uint64_t total_l2c = global_mshr_full_count_L2C_0 + global_mshr_full_count_L2C_1 + global_mshr_full_count_L2C_2 + 
                       global_mshr_full_count_L2C_3 + global_mshr_full_count_L2C_4 + global_mshr_full_count_L2C_5;
  fmt::print("Total L2C MSHR full: {}\n", total_l2c);
  
  fmt::print("\n--- LLC MSHR Full Counts ---\n");
  fmt::print("LLC_0: {} | LLC_1: {} | LLC_2: {} | LLC_3: {}\n",
             global_mshr_full_count_LLC_0, global_mshr_full_count_LLC_1, 
             global_mshr_full_count_LLC_2, global_mshr_full_count_LLC_3);
  uint64_t total_llc = global_mshr_full_count_LLC_0 + global_mshr_full_count_LLC_1 + 
                       global_mshr_full_count_LLC_2 + global_mshr_full_count_LLC_3;
  fmt::print("Total LLC MSHR full: {}\n", total_llc);
  
  fmt::print("\nTotal sampled cycles with ANY MSHR at 100%% full: {}\n", total_l1i + total_l1d + total_l2c + total_llc);
  fmt::print("===============================================\n");
#endif

  return 0;
}
