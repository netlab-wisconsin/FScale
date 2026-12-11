// Copyright 2023 The ChampSim Contributors
// SPDX-License-Identifier: Apache-2.0
#include "pin.H"
#include "trace_instruction.h"

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
static_assert(sizeof(input_instr) == 72 && offsetof(input_instr, p_address_hook) == 64,
              "Unexpected FScale trace ABI");

KNOB<std::string> output_path(KNOB_MODE_WRITEONCE, "pintool", "o", "fscale.trace", "output trace file");
KNOB<UINT64> skip(KNOB_MODE_WRITEONCE, "pintool", "s", "0", "instructions to skip on the selected thread");
KNOB<UINT64> count(KNOB_MODE_WRITEONCE, "pintool", "t", "20000", "instructions to record");
KNOB<UINT32> thread(KNOB_MODE_WRITEONCE, "pintool", "thread", "0", "Pin thread ID to record");
constexpr unsigned long long no_mapping = 0x0fffffff;

std::ofstream output;
std::string partial_path;
input_instr instruction{};
bool collecting = false;
std::atomic<bool> finished{false};
UINT64 seen = 0;
UINT64 recorded = 0;

void finish()
{
  if (finished.exchange(true))
    return;
  collecting = false;
  output.close();
  if (!output || !recorded || std::rename(partial_path.c_str(), output_path.Value().c_str()) != 0) {
    std::cerr << "FScale tracer: could not finalize output (check the selected thread and output path)\n";
    return;
  }
  std::cerr << "FScale tracer: captured " << recorded << " instructions\n";
}

void begin_instruction(THREADID id, ADDRINT ip, BOOL branch, BOOL taken)
{
  if (id != thread.Value() || finished || seen++ < skip.Value())
    return;
  instruction = {};
  instruction.ip = ip;
  instruction.is_branch = branch;
  instruction.branch_taken = taken;
  instruction.p_address_hook = no_mapping;
  collecting = true;
}

void write_instruction(THREADID id)
{
  if (id != thread.Value() || !collecting)
    return;
  collecting = false;
  output.write(reinterpret_cast<const char*>(&instruction), sizeof(instruction));
  if (++recorded == count.Value() || !output) {
    finish();
    PIN_RemoveInstrumentation();
  }
}

template <typename T, std::size_t N>
void insert_operand(T (&values)[N], T value)
{
  if (!value)
    return;
  for (auto& slot : values) {
    if (slot == value)
      return;
    if (!slot) {
      slot = value;
      return;
    }
  }
}

void read_register(THREADID id, UINT32 reg)
{
  if (id == thread.Value() && collecting)
    insert_operand(instruction.source_registers, static_cast<unsigned char>(reg));
}

void write_register(THREADID id, UINT32 reg)
{
  if (id == thread.Value() && collecting)
    insert_operand(instruction.destination_registers, static_cast<unsigned char>(reg));
}

void read_memory(THREADID id, ADDRINT address)
{
  if (id == thread.Value() && collecting)
    insert_operand(instruction.source_memory, static_cast<unsigned long long>(address));
}

void write_memory(THREADID id, ADDRINT address)
{
  if (id == thread.Value() && collecting)
    insert_operand(instruction.destination_memory, static_cast<unsigned long long>(address));
}

void instrument(INS ins, VOID*)
{
  if (finished.load())
    return;
  if (INS_IsBranch(ins) || INS_IsCall(ins) || INS_IsRet(ins))
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(begin_instruction), IARG_THREAD_ID, IARG_INST_PTR,
                   IARG_BOOL, TRUE, IARG_BRANCH_TAKEN, IARG_END);
  else
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(begin_instruction), IARG_THREAD_ID, IARG_INST_PTR,
                   IARG_BOOL, FALSE, IARG_BOOL, FALSE, IARG_END);
  for (UINT32 i = 0; i < INS_MaxNumRRegs(ins); ++i)
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(read_register), IARG_THREAD_ID,
                   IARG_UINT32, static_cast<UINT32>(INS_RegR(ins, i)), IARG_END);
  for (UINT32 i = 0; i < INS_MaxNumWRegs(ins); ++i)
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(write_register), IARG_THREAD_ID,
                   IARG_UINT32, static_cast<UINT32>(INS_RegW(ins, i)), IARG_END);
  for (UINT32 i = 0; i < INS_MemoryOperandCount(ins); ++i) {
    if (INS_MemoryOperandIsRead(ins, i))
      INS_InsertPredicatedCall(ins, IPOINT_BEFORE, AFUNPTR(read_memory), IARG_THREAD_ID,
                              IARG_MEMORYOP_EA, i, IARG_END);
    if (INS_MemoryOperandIsWritten(ins, i))
      INS_InsertPredicatedCall(ins, IPOINT_BEFORE, AFUNPTR(write_memory), IARG_THREAD_ID,
                              IARG_MEMORYOP_EA, i, IARG_END);
  }
  INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(write_instruction), IARG_THREAD_ID, IARG_END);
}

void on_fini(INT32, VOID*) { finish(); }
void on_thread_fini(THREADID id, const CONTEXT*, INT32, VOID*)
{
  if (id == thread.Value())
    finish();
}
}  // namespace

int main(int argc, char* argv[])
{
  if (PIN_Init(argc, argv)) {
    std::cerr << KNOB_BASE::StringKnobSummary();
    return 1;
  }
  if (!count.Value()) {
    std::cerr << "FScale tracer: -t must be positive\n";
    return 1;
  }
  partial_path = output_path.Value() + ".partial";
  output.open(partial_path, std::ios::binary);
  if (!output) {
    std::cerr << "FScale tracer: cannot open " << partial_path << '\n';
    return 1;
  }
  INS_AddInstrumentFunction(instrument, nullptr);
  PIN_AddThreadFiniFunction(on_thread_fini, nullptr);
  PIN_AddFiniFunction(on_fini, nullptr);
  PIN_StartProgram();
  return 0;
}
