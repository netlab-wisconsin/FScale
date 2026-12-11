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

#include "champsim.h"

#include <algorithm>
#include <chrono>
#include <numeric>
#include <vector>

#include "champsim_constants.h"
#include "core_inst.inc"
#include "environment.h"
#include "ooo_cpu.h"
#include "operable.h"
#include "phase_info.h"
#include "stats_printer.h"
#include "tracereader.h"
#include "vmem.h"
// #include "phase_info.h"
// #include "tracereader.h"
#include <fmt/chrono.h>
#include <fmt/core.h>
// 카운터 초기화
int cycle_counter = 0; // test

uint64_t global_sim_cycle = 0; // by_mj
uint64_t switch_access_count = 0; // ✅ Switch access count 전역 변수 (by_mj)
uint64_t total_dram_access = 0; // ✅ Total DRAM access count 전역 변수 (by_mj)
uint64_t global_remote_penalty_count = 0; // by_mj

bool runtime_time_mode_enabled = false;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
bool runtime_skip_warmup = false;
#endif
uint64_t runtime_main_time_limit_seconds = 0;
double runtime_warmup_target_occupancy = 90.0;
std::vector<uint64_t> runtime_last_warmup_instr(NUM_CPUS, 0);
std::vector<uint64_t> runtime_last_main_instr(NUM_CPUS, 0);
bool runtime_time_mode_force_stop = false;



auto start_time = std::chrono::steady_clock::now();

std::chrono::seconds elapsed_time() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start_time); }

namespace champsim
{
phase_stats do_phase(phase_info phase, environment& env, std::vector<tracereader>& traces)
{
  auto [phase_name, is_warmup, length, trace_index, trace_names] = phase;
  auto operables = env.operable_view();

  std::vector<uint64_t> warmup_instr_count(NUM_CPUS, 0); // ✅ warmup 시점 기록용

  // Initialize phase
  for (champsim::operable& op : operables) {
    op.warmup = is_warmup;
    op.begin_phase();
  }

  // Perform phase
  int stalled_cycle{0};
  std::vector<bool> phase_complete(std::size(env.cpu_view()), false);

#ifdef FSCALE_DIRECTORY_SCALING
  // Preserve the pre-filled directory through an explicitly skipped warmup.
  if (is_warmup && length == 0) {
    for (O3_CPU& cpu : env.cpu_view()) {
      warmup_instr_count[cpu.cpu] = cpu.sim_instr();
      for (champsim::operable& op : operables)
        op.end_phase(cpu.cpu);
    }
    std::fill(phase_complete.begin(), phase_complete.end(), true);
    fmt::print("[ZERO_WARMUP_BYPASS] -w 0 requested; entering the measured phase immediately.\n");
  }
#endif
  // logical_and -> logical_or 하나라도 끝나면 다 끝나게끔, 근데 or은 뭔가 에러가 있는지 아예 실험이 안 돌아감
  // while (!std::accumulate(std::begin(phase_complete), std::end(phase_complete), true, std::logical_and{})) {
  // 하나라도 treu면 simulation 종료
  while (std::find(std::begin(phase_complete), std::end(phase_complete), true) == std::end(phase_complete)) {
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else

    if (is_warmup && runtime_skip_warmup) {
      std::fill(std::begin(phase_complete), std::end(phase_complete), true);
      continue;
    }
#endif

    if (runtime_time_mode_enabled && runtime_main_time_limit_seconds > 0) {
      auto total_elapsed = elapsed_time().count();
      if (total_elapsed >= runtime_main_time_limit_seconds) {
        fmt::print("[TIME_MODE_EXIT] Total elapsed {} seconds reached during {} phase. Terminating experiment.\n",
                   runtime_main_time_limit_seconds, is_warmup ? "Warmup" : "Simulation");
        runtime_time_mode_force_stop = true;

        // Snapshot phase stats for every CPU before forcing loop exit.
        for (O3_CPU& cpu : env.cpu_view()) {
          for (champsim::operable& op : operables)
            op.end_phase(cpu.cpu);
        }

        std::fill(phase_complete.begin(), phase_complete.end(), true);
        continue;
      }
    }


    // Early Warmup
if (is_warmup) {


  // Time limit check for warmup phase
  #ifdef TIME_LIMIT_ENABLE_WARMUP
  auto elapsed_warmup = elapsed_time().count();
  if (elapsed_warmup >= TIME_LIMIT_SECONDS_WARMUP) {
    for (O3_CPU& cpu : env.cpu_view()) {
      warmup_instr_count[cpu.cpu] = cpu.sim_instr(); // 기록해둠

      for (champsim::operable& op : operables)
        op.end_phase(cpu.cpu);

      double instructions = static_cast<double>(cpu.sim_instr());
      double cycles = static_cast<double>(cpu.sim_cycle());
      double ipc = (cycles > 0) ? instructions / cycles : 0.0;

      fmt::print("[TIME LIMIT EXIT] Warmup phase CPU {} instructions: {:.0f} (Elapsed: {:%H hr %M min %S sec})\n",
                 cpu.cpu, instructions,  elapsed_time());
                 
    }

    fmt::print("[Early Warmup Exit] Time limit exceeded {} seconds. Proceeding to simulation phase.\n",TIME_LIMIT_SECONDS_WARMUP);
    std::fill(phase_complete.begin(), phase_complete.end(), true);
  }
  #endif

  #ifdef OCCUPANCY_98PRECENT_ENABLE_WARMUP

  bool any_full = std::any_of(occupancy_vec.begin(), occupancy_vec.end(), [](double occ) { return occ >= 98.0; });
  if (any_full) {
    for (O3_CPU& cpu : env.cpu_view()) {
      warmup_instr_count[cpu.cpu] = cpu.sim_instr();
    }

    fmt::print("[Early Warmup Exit] Detected 98% occupancy in at least one channel.\n");
    std::fill(phase_complete.begin(), phase_complete.end(), true);
  }
  #endif

#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
  if (runtime_time_mode_enabled) {
    bool warmup_done = !occupancy_vec.empty() &&
                       std::any_of(std::begin(occupancy_vec), std::end(occupancy_vec),
                                   [](double occ) { return occ >= runtime_warmup_target_occupancy; });

    if (warmup_done) {
      fmt::print("[TIME_MODE_WARMUP_EXIT] Target occupancy {:.1f}% reached on at least one channel. Proceeding to simulation phase.\n",
                 runtime_warmup_target_occupancy);
      std::fill(phase_complete.begin(), phase_complete.end(), true);
    }
  }
#else
#ifndef TIME_LIMIT_ENABLE_WARMUP
  if (runtime_time_mode_enabled) {
    bool warmup_done = !occupancy_vec.empty() &&
                       std::any_of(std::begin(occupancy_vec), std::end(occupancy_vec),
                                   [](double occ) { return occ >= runtime_warmup_target_occupancy; });

    if (warmup_done) {
      fmt::print("[TIME_MODE_WARMUP_EXIT] Target occupancy {:.1f}% reached on at least one channel. Proceeding to simulation phase.\n",
                 runtime_warmup_target_occupancy);
      std::fill(phase_complete.begin(), phase_complete.end(), true);
    }
  }
#endif
#endif




}


    cycle_counter++; // test
    auto next_phase_complete = phase_complete;

    #ifdef MINUS_W_OPTION_INSTRUCTION_LIMIT_ENABLE_WARMUP
    if (!runtime_time_mode_enabled) {
      for (O3_CPU& cpu : env.cpu_view()) {
        if (is_warmup) {
          next_phase_complete[cpu.cpu] = next_phase_complete[cpu.cpu] || (cpu.sim_instr() >= length);
        }
      }
    }
    #endif

    #ifdef TIME_LIMIT_ENABLE
    // 시간 제한을 체크하고 24시간을 초과하면 시뮬레이션 종료
    auto elapsed = elapsed_time().count();
    if (elapsed >= TIME_LIMIT_SECONDS) {  // 24 hours
        fmt::print("[TIME LIMIT EXIT] Simulation exceeded {} seconds. Terminating simulation.\n",TIME_LIMIT_SECONDS);

        // 모든 operable에 대해 end_phase 호출하여 통계 수집
        for (O3_CPU& cpu : env.cpu_view()) {
            for (champsim::operable& op : operables)
                op.end_phase(cpu.cpu);

            fmt::print("{} finished CPU {} instructions: {} cycles: {} cumulative IPC: {:.4g} (Simulation time: {:%H hr %M min %S sec})\n",
                      phase_name, cpu.cpu, cpu.sim_instr(), cpu.sim_cycle(),
                      std::ceil(cpu.sim_instr()) / std::ceil(cpu.sim_cycle()),
                      elapsed_time());
        }

        // phase 완료 표시
        std::fill(phase_complete.begin(), phase_complete.end(), true);
        std::fill(next_phase_complete.begin(), next_phase_complete.end(), true);
    }
    #endif

    // Operate
    long progress{0};
    for (champsim::operable& op : operables) {
      progress += op._operate();
      // fmt::print("[Cycle: {}] Operating: {} progress: {} counter: {}\n", op.current_cycle, typeid(op).name(),progress,cycle_counter);
      //  fmt::print("Cycle: {} - Progress: {} - Cycle Counter: {}\n", cycle_counter, progress, cycle_counter);
    }

    // ***** 추가된 부분 시작 *****
    // CPU의 현재 사이클을 전역 변수에 업데이트
    for (O3_CPU& cpu : env.cpu_view()) {
      global_sim_cycle = cpu.sim_cycle(); // 전역 변수를 현재 CPU 사이클로 업데이트
    }
    // ***** 추가된 부분 끝 *****

    if (progress == 0) {
      ++stalled_cycle;
    } else {
      stalled_cycle = 0;
    }

    if (!is_warmup) {

      if (stalled_cycle >= DEADLOCK_CYCLE) {
        std::for_each(std::begin(operables), std::end(operables), [](champsim::operable& c) { c.print_deadlock(); });

        // 통계 수집
        phase_stats stats;
        stats.name = phase_name;

        // CPU 통계 수집 및 출력
        for (O3_CPU& cpu : env.cpu_view()) {
          double instructions = static_cast<double>(cpu.sim_instr());
          double cycles = static_cast<double>(cpu.sim_cycle());
          double ipc = (cycles > 0) ? instructions / cycles : 0.0;

          fmt::print("[DEADLOCK] CPU {} statistics - instructions: {:.0f} cycles: {:.0f} IPC: {:.4f}\n", cpu.cpu, instructions, cycles, ipc);
        }

        // CPU 통계 수집
        auto cpus = env.cpu_view();
        std::transform(std::begin(cpus), std::end(cpus), std::back_inserter(stats.sim_cpu_stats), [](const O3_CPU& cpu) { return cpu.sim_stats; });
        std::transform(std::begin(cpus), std::end(cpus), std::back_inserter(stats.roi_cpu_stats), [](const O3_CPU& cpu) { return cpu.roi_stats; });

        // Cache 통계 수집
        auto caches = env.cache_view();
        std::transform(std::begin(caches), std::end(caches), std::back_inserter(stats.sim_cache_stats), [](const CACHE& cache) { return cache.sim_stats; });
        std::transform(std::begin(caches), std::end(caches), std::back_inserter(stats.roi_cache_stats), [](const CACHE& cache) { return cache.roi_stats; });

        // DRAM 통계 수집
        auto dram = env.dram_view();
        std::transform(std::begin(dram.channels), std::end(dram.channels), std::back_inserter(stats.sim_dram_stats),
                       [](const DRAM_CHANNEL& chan) { return chan.sim_stats; });
        std::transform(std::begin(dram.channels), std::end(dram.channels), std::back_inserter(stats.roi_dram_stats),
                       [](const DRAM_CHANNEL& chan) { return chan.roi_stats; });

        // 통계 출력
        champsim::plain_printer{std::cout}.print(stats);
        abort();
      }
    }
    std::sort(std::begin(operables), std::end(operables),
              [](const champsim::operable& lhs, const champsim::operable& rhs) { return lhs.leap_operation < rhs.leap_operation; });

    // Read from trace
    for (O3_CPU& cpu : env.cpu_view()) {
      auto& trace = traces.at(trace_index.at(cpu.cpu));

      // Debug print: CPU와 trace 상태
      // fmt::print("[DEBUG] CPU {} - Trace Index: {}, Input Queue: {}/{}\n", cpu.cpu, trace_index.at(cpu.cpu), std::size(cpu.input_queue), cpu.IN_QUEUE_SIZE);

      for (auto pkt_count = cpu.IN_QUEUE_SIZE - static_cast<long>(std::size(cpu.input_queue)); !trace.eof() && pkt_count > 0; --pkt_count) {
        cpu.input_queue.push_back(trace());
      }
      auto packet = trace();

      // 메모리 주소 관련 정보
      // 모든 trace 정보 출력 (packet 내 멤버들을 출력)
      //   // 전체 trace packet 정보 출력 instruction.h
      // fmt::print("[DEBUG] Full Trace Packet Information:\n");
      // fmt::print("  Instr ID            : {}\n", packet.instr_id);
      // fmt::print("  IP                  : {:#x}\n", packet.ip);
      // fmt::print("  Event Cycle         : {}\n", packet.event_cycle);
      // fmt::print("  Is Branch           : {}\n", packet.is_branch);
      // fmt::print("  Branch Taken        : {}\n", packet.branch_taken);
      // fmt::print("  Branch Prediction   : {}\n", packet.branch_prediction);
      // fmt::print("  Branch Mispredicted : {}\n", packet.branch_mispredicted);
      // fmt::print("  ASID                : [{}, {}]\n", packet.asid[0], packet.asid[1]);
      // fmt::print("  Branch Type         : {}\n", packet.branch_type);
      // fmt::print("  Branch Target       : {:#x}\n", packet.branch_target);
      // fmt::print("  DIB Checked         : {}\n", packet.dib_checked);
      // fmt::print("  Fetched             : {}\n", packet.fetched);
      // fmt::print("  Decoded             : {}\n", packet.decoded);
      // fmt::print("  Scheduled           : {}\n", packet.scheduled);
      // fmt::print("  Executed            : {}\n", packet.executed);
      // fmt::print("  Completed Mem Ops   : {}\n", packet.completed_mem_ops);
      // fmt::print("  Num Reg Dependent   : {}\n", packet.num_reg_dependent);
      // fmt::print("[DEBUG] Trace Read - Instr ID: {}, IP: {:#x},  PA_hook: {:#x}\n",
      //   packet.instr_id, packet.ip, packet.p_address_hook);

      if (!packet.source_memory.empty()) {
        // fmt::print("[DEBUG_minjae] Source memory addresses: ");
        // for (const auto& addr : packet.source_memory) {
        //   fmt::print("{:#x} ", addr); // 16진수 주소 출력
        // }
        // fmt::print("\n");
      }

      if (!packet.destination_memory.empty()) {
        // fmt::print("[DEBUG_minjae] Destination memory addresses: ");
        // for (const auto& addr : packet.destination_memory) {
        //   fmt::print("{:#x} ", addr); // 16진수 주소 출력
        // }
        // fmt::print("\n");
      }

      // If any trace reaches EOF, terminate all phases
      if (trace.eof())
        std::fill(std::begin(next_phase_complete), std::end(next_phase_complete), true);
    }

    // Check for phase finish
    // 이게 warmup instruction이 지났을떄 끝내는 코드임.
    // for (O3_CPU& cpu : env.cpu_view()) {
    //   // Phase complete
    //   next_phase_complete[cpu.cpu] = next_phase_complete[cpu.cpu] || (cpu.sim_instr() >= (length));
    // }

    // Check for phase finish
    for (O3_CPU& cpu : env.cpu_view()) {
      if (!is_warmup) {
        uint64_t post_warmup_instr = cpu.sim_instr() - warmup_instr_count[cpu.cpu];
        next_phase_complete[cpu.cpu] = next_phase_complete[cpu.cpu] || (post_warmup_instr >= length);
      }
    }
    ///

    for (O3_CPU& cpu : env.cpu_view()) {
      if (next_phase_complete[cpu.cpu] != phase_complete[cpu.cpu]) {
        for (champsim::operable& op : operables)
          op.end_phase(cpu.cpu);

        // 오버플로우 방지를 위해 double로 변환하여 계산
        double instructions = static_cast<double>(cpu.sim_instr());
        double cycles = static_cast<double>(cpu.sim_cycle());
        double ipc = (cycles > 0) ? instructions / cycles : 0.0;

        fmt::print("{} finished CPU {} instructions: {:.0f} cycles: {:.0f} cumulative IPC: {:.4f} (Simulation time: {:%H hr %M min %S sec})\n", phase_name,
                   cpu.cpu, instructions, cycles, ipc, elapsed_time());
      }
    }

    phase_complete = next_phase_complete;
  }

  for (O3_CPU& cpu : env.cpu_view()) {
    // 오버플로우 방지를 위해 double로 변환하여 계산
    double instructions = static_cast<double>(cpu.sim_instr());
    double cycles = static_cast<double>(cpu.sim_cycle());
    double ipc = (cycles > 0) ? instructions / cycles : 0.0;

    fmt::print("{} complete CPU {} instructions: {:.0f} cycles: {:.0f} cumulative IPC: {:.4f} (Simulation time: {:%H hr %M min %S sec})\n", phase_name, cpu.cpu,
               instructions, cycles, ipc, elapsed_time());
    auto elapsed = elapsed_time().count();
    unsigned hours = elapsed / 3600;
    unsigned minutes = (elapsed % 3600) / 60;
    unsigned seconds = elapsed % 60;
    fmt::print("Simulation time: {} hr {} min {} sec\n", hours, minutes, seconds);

    if (is_warmup)
      runtime_last_warmup_instr[cpu.cpu] = static_cast<uint64_t>(instructions);
    else
      runtime_last_main_instr[cpu.cpu] = static_cast<uint64_t>(instructions);
  }

  if (!is_warmup && runtime_time_mode_enabled) {
    fmt::print("\n[TIME_MODE_CONSUMED_INSTRUCTIONS] Equivalent -w/-i usage per CPU\n");
    for (O3_CPU& cpu : env.cpu_view()) {
      fmt::print("CPU {} | consumed_warmup(-w): {} | consumed_main(-i): {}\n", cpu.cpu, runtime_last_warmup_instr[cpu.cpu],
                 runtime_last_main_instr[cpu.cpu]);
    }
  }

  if (is_warmup && runtime_time_mode_enabled && runtime_time_mode_force_stop) {
    fmt::print("\n[TIME_MODE_CONSUMED_INSTRUCTIONS] Equivalent -w/-i usage per CPU\n");
    for (O3_CPU& cpu : env.cpu_view()) {
      fmt::print("CPU {} | consumed_warmup(-w): {} | consumed_main(-i): {}\n", cpu.cpu, runtime_last_warmup_instr[cpu.cpu],
                 runtime_last_main_instr[cpu.cpu]);
    }
  }

  phase_stats stats;
  stats.name = phase.name;

  for (std::size_t i = 0; i < std::size(trace_index); ++i)
    stats.trace_names.push_back(trace_names.at(trace_index.at(i)));

  auto cpus = env.cpu_view();
  std::transform(std::begin(cpus), std::end(cpus), std::back_inserter(stats.sim_cpu_stats), [](const O3_CPU& cpu) { return cpu.sim_stats; });
  std::transform(std::begin(cpus), std::end(cpus), std::back_inserter(stats.roi_cpu_stats), [](const O3_CPU& cpu) { return cpu.roi_stats; });

  auto caches = env.cache_view();
  std::transform(std::begin(caches), std::end(caches), std::back_inserter(stats.sim_cache_stats), [](const CACHE& cache) { return cache.sim_stats; });
  std::transform(std::begin(caches), std::end(caches), std::back_inserter(stats.roi_cache_stats), [](const CACHE& cache) { return cache.roi_stats; });

  auto dram = env.dram_view();
  std::transform(std::begin(dram.channels), std::end(dram.channels), std::back_inserter(stats.sim_dram_stats),
                 [](const DRAM_CHANNEL& chan) { return chan.sim_stats; });
  std::transform(std::begin(dram.channels), std::end(dram.channels), std::back_inserter(stats.roi_dram_stats),
                 [](const DRAM_CHANNEL& chan) { return chan.roi_stats; });

  return stats;
}

// simulation entry point
std::vector<phase_stats> main(environment& env, std::vector<phase_info>& phases, std::vector<tracereader>& traces)
{
  for (champsim::operable& op : env.operable_view())
    op.initialize();

  std::vector<phase_stats> results;
  for (auto phase : phases) {
    // fmt::print("@@@@@Starting phase: {}\n", phase.name);  // phase 이름 출력
    auto stats = do_phase(phase, env, traces); // phase는 Warmup과 simulation 둘로 구성됨.
    if (!phase.is_warmup)
      results.push_back(stats);
    if (runtime_time_mode_force_stop) {
      // If forced stop happens during warmup, keep one snapshot so final printer
      // still emits DRAM/Cache/CPU stats blocks.
      if (results.empty())
        results.push_back(stats);
      break;
    }
  }

  return results;
}
} // namespace champsim
