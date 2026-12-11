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

#ifndef TRACEREADER_H
#define TRACEREADER_H

#include <cstring>
#include <deque>
#include <memory>
#include <numeric>
#include <string>

#include "instruction.h"
#include "util/detect.h"
#include <fmt/core.h>

namespace champsim
{
class tracereader
{
  static uint64_t instr_unique_id;
  struct reader_concept {
    virtual ~reader_concept() = default;
    virtual ooo_model_instr operator()() = 0;
    virtual bool eof() const = 0;
  };

  template <typename T>
  struct reader_model final : public reader_concept {
    T intern_;
    reader_model(T&& val) : intern_(std::move(val)) {}

    template <typename U>
    using has_eof = decltype(std::declval<U>().eof());

    ooo_model_instr operator()() override { return intern_(); }
    bool eof() const override
    {
      if constexpr (champsim::is_detected_v<has_eof, T>)
        return intern_.eof();
      return false; // If an eof() member function is not provided, assume the trace never ends.
    }
  };

  std::unique_ptr<reader_concept> pimpl_;

public:
  template <typename T>
  tracereader(T&& val) : pimpl_(std::make_unique<reader_model<T>>(std::move(val)))
  {
  }

  auto operator()()
  {
    auto retval = (*pimpl_)();
    retval.instr_id = instr_unique_id++;
    return retval;
  }

  auto eof() const { return pimpl_->eof(); }
};

template <typename T, typename F>
class bulk_tracereader
{
  static_assert(std::is_trivial_v<T>);
  static_assert(std::is_standard_layout_v<T>);

  uint8_t cpu;
  bool eof_ = false;
  F trace_file;

  constexpr static std::size_t buffer_size = 128;
  constexpr static std::size_t refresh_thresh = 1;
  std::deque<ooo_model_instr> instr_buffer;

public:
  ooo_model_instr operator()();

  bulk_tracereader(uint8_t cpu_idx, std::string tf) : cpu(cpu_idx), trace_file(tf) {}
  bulk_tracereader(uint8_t cpu_idx, F&& file) : cpu(cpu_idx), trace_file(std::move(file)) {}

  bool eof() const { return trace_file.eof() && std::size(instr_buffer) <= refresh_thresh; }
};

ooo_model_instr apply_branch_target(ooo_model_instr branch, const ooo_model_instr& target);

template <typename It>
void set_branch_targets(It begin, It end)
{
  std::reverse_iterator rbegin{end}, rend{begin};
  std::adjacent_difference(rbegin, rend, rbegin, apply_branch_target);
}

template <typename T, typename F>
ooo_model_instr bulk_tracereader<T, F>::operator()()
{
  if (std::size(instr_buffer) <= refresh_thresh) {
    std::array<T, buffer_size - refresh_thresh> trace_read_buf;
    std::array<char, std::size(trace_read_buf) * sizeof(T)> raw_buf;
    std::size_t bytes_read;

    // Read from trace file
    trace_file.read(std::data(raw_buf), std::size(raw_buf));
    bytes_read = static_cast<std::size_t>(trace_file.gcount());
    eof_ = trace_file.eof();

    // Transform bytes into trace format instructions
    std::memcpy(std::data(trace_read_buf), std::data(raw_buf), bytes_read);

    // Inflate trace format into core model instructions
    auto begin = std::begin(trace_read_buf);
    auto end = std::next(begin, bytes_read / sizeof(T));

    // std::vector<ooo_model_instr> temp_instrs;
    // temp_instrs.reserve(buffer_size - refresh_thresh);

    // for (auto it = begin; it != end; ++it) {
    //   ooo_model_instr instr{cpu, *it};

    //   // 🚨 p_address_hook 값이 0xfffffff이면 건너뛰기
    //   if (instr.p_address_hook == 0xfffffff) {
    //     continue;
    //   }

    //   // fmt::print("[DEBUG] Converted Instruction - IP: {:#x}, va: {:#x}, pa: {:#x}, is_branch: {}, branch_taken: {}, sizeof(input_instr): {}, "
    //   //            "offsetof(p_address_hook): {}\n",
    //   //            instr.ip, instr.source_memory.empty() ? 0ull : instr.source_memory.front(), instr.p_address_hook, instr.is_branch, instr.branch_taken,
    //   //            sizeof(input_instr), offsetof(input_instr, p_address_hook));

    //   temp_instrs.push_back(instr);
    // }

    // // 🚨 필터링된 temp_instrs 내용을 instr_buffer로 이동
    // instr_buffer.insert(instr_buffer.end(), temp_instrs.begin(), temp_instrs.end());

    std::transform(begin, end, std::back_inserter(instr_buffer), [cpu = this->cpu](T t) {
      ooo_model_instr instr{cpu, t};

    //   // 디버그 프린트문
    //   if(instr.source_memory.empty() != 1){
    //   if (instr.p_address_hook == 0xfffffff && instr.source_memory.front() != 0x0) {
    //     fmt::print("[DEBUG] Converted Instruction - IP: {:#x}, va: {:#x}, pa: {:#x}, "
    //                "is_branch: {}, branch_taken: {}, sizeof(input_instr): {}, "
    //                "offsetof(p_address_hook): {}, src_regs: {}, dst_regs: {}\n",
    //                instr.ip, instr.source_memory.empty() ? 0ull : instr.source_memory.front(), instr.p_address_hook, instr.is_branch, instr.branch_taken,
    //                sizeof(input_instr), offsetof(input_instr, p_address_hook),
    //                instr.source_registers,     // 소스 레지스터 출력
    //                instr.destination_registers // 목적지 레지스터 출력
    //     );
    //   }
    // }
      // 이거 사실 va: 0x0 은 source_memory가 empty라서 0ull이 뽑히는 거였음.
      // Debug: Print key instruction info after conversion
      // static int debug_counter_temp =0 ;
      // debug_counter_temp +=1;
      // if(debug_counter_temp % 1000 == 0 && instr.p_address_hook != 0xfffffff){
      // if(instr.source_memory.empty() != 0){
      // fmt::print("[DEBUG] Converted Instruction - IP: {:#x}, va: {:#x}, pa: {:#x}, is_branch: {}, branch_taken: {}, sizeof(input_instr): {},
      // offsetof(p_address_hook): {}\n",
      //  instr.ip,
      //  instr.source_memory.empty() ? 0ull : instr.source_memory.front(),
      //  instr.p_address_hook,
      //  instr.is_branch,
      //  instr.branch_taken,
      //  sizeof(input_instr),
      //  offsetof(input_instr, p_address_hook)
      //  );
      // }
      // debug_counter_temp =0;
      // }

      // 이거 사실 va: 0x0 은 source_memory가 empty라서 0ull이 뽑히는 거였음.
      // Debug: Print key instruction info after conversion
      //  static int debug_counter_temp =0 ;
      //  debug_counter_temp +=1;
      //  // if(debug_counter_temp % 1000 == 0 && instr.p_address_hook != 0xfffffff){
      //  // if(instr.destination_memory.empty() != 0){
      //    fmt::print("[DEBUG] Converted Instruction - IP: {:#x}, destination: {:#x}, pa: {:#x}, is_branch: {}, branch_taken: {}, sizeof(input_instr):
      //  {}, offsetof(p_address_hook): {}\n",
      //     instr.ip,
      //     instr.destination_memory.empty() ? 0ull : instr.destination_memory.front(),
      //     instr.p_address_hook,
      //     instr.is_branch,
      //     instr.branch_taken,
      //     sizeof(input_instr),
      //     offsetof(input_instr, p_address_hook)
      //     );
      //    // }
      //    debug_counter_temp =0;
      //  }

      //   if (!instr.destination_memory.empty()) {
      //     uint64_t first_dest = instr.destination_memory.front();
      //     fmt::print("[DEBUG] Converted Instruction - IP: {:#x}, destination: {:#x}, pa: {:#x}, is_branch: {}, branch_taken: {},
      // sizeof(input_instr): {}, offsetof(p_address_hook): {}\n",
      //        instr.ip,
      //        first_dest,  // 첫 번째 destination 값이 실제 0인지 확인
      //        instr.p_address_hook,
      //        instr.is_branch,
      //        instr.branch_taken,
      //        sizeof(input_instr),
      //        offsetof(input_instr, p_address_hook)
      //     );

      //     // 🚨 destination_memory의 내용을 전부 출력해보자.
      //     fmt::print("[DEBUG] Full destination_memory contents: ");
      //     for (const auto& addr : instr.destination_memory) {
      //         fmt::print("{:#x} ", addr);
      //     }
      //     fmt::print("\n");
      // }

      return instr;
    });

    // Set branch targets
    set_branch_targets(std::begin(instr_buffer), std::end(instr_buffer));
  }

  auto retval = instr_buffer.front();
  // static int debug_counter_temp =0 ;
  //       debug_counter_temp +=1;
  //       if(debug_counter_temp % 1000 == 0 && retval.p_address_hook != 0xfffffff){
  // fmt::print("[DEBUG] Returning Instruction - IP: {:#x}, VA: {:#x}, PA: {:#x}\n",
  //   retval.ip,
  //   retval.source_memory.empty() ? 0ull : retval.source_memory.front(),
  //   retval.p_address_hook);
  // }

  instr_buffer.pop_front();

  return retval;
}

std::string get_fptr_cmd(std::string_view fname);
} // namespace champsim

champsim::tracereader get_tracereader(std::string fname, uint8_t cpu, bool is_cloudsuite, bool repeat);

#endif
