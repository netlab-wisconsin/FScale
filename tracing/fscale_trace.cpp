/* Copyright 2023 The ChampSim Contributors */
// SPDX-License-Identifier: Apache-2.0
// Adapted from the FScale experiments' multi-thread ChampSim tracer.
#include "pin.H"
#include "trace_instruction.h"

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <string>

namespace
{
using trace_instr_format_t = input_instr;

static_assert(sizeof(trace_instr_format_t) == 72 && offsetof(trace_instr_format_t, p_address_hook) == 64,
              "Unexpected FScale trace ABI");

KNOB<std::string> KnobOutputFile(KNOB_MODE_WRITEONCE, "pintool", "o", "fscale", "output trace prefix");
KNOB<UINT64> KnobSkipInstructions(KNOB_MODE_WRITEONCE, "pintool", "s", "0", "total instructions to skip");
KNOB<UINT64> KnobTraceInstructions(KNOB_MODE_WRITEONCE, "pintool", "t", "20000", "total instructions to record");
KNOB<INT32> KnobThread(KNOB_MODE_WRITEONCE, "pintool", "thread", "-1", "Pin thread ID to record (-1 for all)");

struct ThreadTrace {
  trace_instr_format_t instruction{};
  std::ofstream file;
};

PIN_LOCK thread_file_lock;
TLS_KEY trace_key = INVALID_TLS_KEY;
std::map<THREADID, std::unique_ptr<ThreadTrace>> thread_files;
std::map<THREADID, unsigned> thread_generations;
std::atomic<bool> finished{false};
UINT64 skipped = 0;
UINT64 recorded = 0;

INT32 Usage()
{
  std::cerr << "This tool creates a register and memory access trace" << std::endl
            << "Specify the output trace file with -o" << std::endl
            << "Specify the number of instructions to skip before tracing with -s" << std::endl
            << "Specify the number of instructions to trace with -t" << std::endl
            << std::endl;

  std::cerr << KNOB_BASE::StringKnobSummary() << std::endl;

  return -1;
}

ThreadTrace* GetThreadTrace(THREADID id)
{
  return static_cast<ThreadTrace*>(PIN_GetThreadData(trace_key, id));
}

void FinishLocked(bool failed = false)
{
  if (finished.exchange(true))
    return;
  for (auto& entry : thread_files) {
    auto& file = entry.second->file;
    if (file.is_open()) {
      file.close();
      failed |= !file.good();
    }
  }

  // Publish the marker only after all thread streams have been closed.
  const auto completed = KnobOutputFile.Value() + ".done";
  const auto temporary = completed + ".partial";
  std::ofstream marker(temporary);
  marker << (failed ? "error" : (recorded ? "ok" : "empty")) << '\n';
  marker.close();
  if (!marker || std::rename(temporary.c_str(), completed.c_str()) != 0)
    std::cerr << "FScale tracer: could not write the trace completion marker\n";
  else if (failed)
    std::cerr << "FScale tracer: could not write a thread trace\n";
  else
    std::cerr << "FScale tracer: captured " << recorded << " instructions\n";
}

void ResetCurrentInstruction(THREADID id, ADDRINT ip)
{
  if (auto* trace = GetThreadTrace(id)) {
    trace->instruction = {};
    trace->instruction.ip = ip;
    trace->instruction.p_address_hook = 0x0fffffff;
  }
}

template <typename T, std::size_t N>
void WriteToSet(T (&operands)[N], T value)
{
  for (auto& slot : operands) {
    if (slot == value)
      return;
    if (!slot) {
      slot = value;
      return;
    }
  }
}

void WriteSourceRegister(THREADID id, UINT32 reg)
{
  if (auto* trace = GetThreadTrace(id))
    WriteToSet(trace->instruction.source_registers, static_cast<unsigned char>(reg));
}

void WriteDestinationRegister(THREADID id, UINT32 reg)
{
  if (auto* trace = GetThreadTrace(id))
    WriteToSet(trace->instruction.destination_registers, static_cast<unsigned char>(reg));
}

void WriteSourceMemory(THREADID id, ADDRINT address)
{
  if (auto* trace = GetThreadTrace(id))
    WriteToSet(trace->instruction.source_memory, static_cast<unsigned long long>(address));
}

void WriteDestinationMemory(THREADID id, ADDRINT address)
{
  if (auto* trace = GetThreadTrace(id))
    WriteToSet(trace->instruction.destination_memory, static_cast<unsigned long long>(address));
}

void WriteCurrentInstruction(THREADID id)
{
  auto* trace = GetThreadTrace(id);
  if (!trace || finished.load(std::memory_order_relaxed))
    return;

  PIN_GetLock(&thread_file_lock, id + 1);
  bool stop = false;
  if (!finished.load()) {
    if (skipped < KnobSkipInstructions.Value()) {
      ++skipped;
    } else {
      trace->file.write(reinterpret_cast<const char*>(&trace->instruction), sizeof(trace_instr_format_t));
      if (trace->file)
        ++recorded;
      if (!trace->file || recorded == KnobTraceInstructions.Value()) {
        FinishLocked(!trace->file);
        stop = true;
      }
    }
  }
  PIN_ReleaseLock(&thread_file_lock);
  if (stop)
    PIN_RemoveInstrumentation();
}

VOID Instruction(INS ins, VOID*)
{
  if (finished.load())
    return;

  INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(ResetCurrentInstruction), IARG_THREAD_ID, IARG_INST_PTR, IARG_END);

  // The experiment tracer records register and memory operands with branch fields left zero.
  const UINT32 readRegCount = INS_MaxNumRRegs(ins);
  for (UINT32 i = 0; i < readRegCount; ++i) {
    const UINT32 regNum = INS_RegR(ins, i);
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(WriteSourceRegister), IARG_THREAD_ID, IARG_UINT32, regNum, IARG_END);
  }

  const UINT32 writeRegCount = INS_MaxNumWRegs(ins);
  for (UINT32 i = 0; i < writeRegCount; ++i) {
    const UINT32 regNum = INS_RegW(ins, i);
    INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(WriteDestinationRegister), IARG_THREAD_ID, IARG_UINT32, regNum, IARG_END);
  }

  const UINT32 memOperands = INS_MemoryOperandCount(ins);
  for (UINT32 memOp = 0; memOp < memOperands; ++memOp) {
    if (INS_MemoryOperandIsRead(ins, memOp))
      INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(WriteSourceMemory), IARG_THREAD_ID, IARG_MEMORYOP_EA, memOp, IARG_END);
    if (INS_MemoryOperandIsWritten(ins, memOp))
      INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(WriteDestinationMemory), IARG_THREAD_ID, IARG_MEMORYOP_EA, memOp, IARG_END);
  }

  INS_InsertCall(ins, IPOINT_BEFORE, AFUNPTR(WriteCurrentInstruction), IARG_THREAD_ID, IARG_END);
}

VOID ThreadStart(THREADID id, CONTEXT*, INT32, VOID*)
{
  if (KnobThread.Value() >= 0 && id != static_cast<THREADID>(KnobThread.Value()))
    return;

  PIN_GetLock(&thread_file_lock, id + 1);
  ThreadTrace* trace = nullptr;
  if (!finished.load()) {
    const unsigned generation = thread_generations[id]++;
    auto filename = KnobOutputFile.Value() + "_thread_" + std::to_string(id);
    if (generation)
      filename += "_" + std::to_string(generation);
    auto state = std::make_unique<ThreadTrace>();
    state->file.open(filename + ".trace", std::ios_base::binary | std::ios_base::trunc);
    if (state->file) {
      trace = state.get();
      thread_files.emplace(id, std::move(state));
    } else {
      FinishLocked(true);
    }
  }
  PIN_ReleaseLock(&thread_file_lock);

  if (trace && !PIN_SetThreadData(trace_key, trace, id)) {
    PIN_GetLock(&thread_file_lock, id + 1);
    FinishLocked(true);
    PIN_ReleaseLock(&thread_file_lock);
  }
}

VOID ThreadFini(THREADID id, const CONTEXT*, INT32, VOID*)
{
  PIN_GetLock(&thread_file_lock, id + 1);
  const auto entry = thread_files.find(id);
  if (entry != thread_files.end()) {
    auto& file = entry->second->file;
    if (file.is_open()) {
      file.close();
      if (!file.good())
        FinishLocked(true);
    }
    thread_files.erase(entry);
    if (KnobThread.Value() >= 0)
      FinishLocked();
  }
  PIN_ReleaseLock(&thread_file_lock);
}

VOID Fini(INT32, VOID*)
{
  PIN_GetLock(&thread_file_lock, 1);
  FinishLocked();
  PIN_ReleaseLock(&thread_file_lock);
}
} // namespace

int main(int argc, char* argv[])
{
  if (PIN_Init(argc, argv))
    return Usage();

  if (!KnobTraceInstructions.Value() || KnobThread.Value() < -1) {
    std::cerr << "FScale tracer: use a positive instruction count and a thread ID or -1\n";
    return 1;
  }
  PIN_InitLock(&thread_file_lock);
  trace_key = PIN_CreateThreadDataKey(nullptr);
  if (trace_key == INVALID_TLS_KEY) {
    std::cerr << "FScale tracer: could not allocate thread-local storage\n";
    return 1;
  }

  PIN_AddThreadStartFunction(ThreadStart, nullptr);
  PIN_AddThreadFiniFunction(ThreadFini, nullptr);
  INS_AddInstrumentFunction(Instruction, nullptr);
  PIN_AddFiniFunction(Fini, nullptr);

  PIN_StartProgram();
  return 0;
}
