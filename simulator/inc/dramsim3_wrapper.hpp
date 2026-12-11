#ifndef __DRAMSIM3__H
#define __DRAMSIM3__H

#include "champsim_constants.h"

// External variables
extern uint64_t global_sim_cycle;

// Define constants BEFORE any other includes that might need them
// #ifndef NUM_CPUS
// // #define NUM_CPUS 1
// #endif

// #ifndef LOG2_BLOCK_SIZE
// #define LOG2_BLOCK_SIZE 6
// #endif

// #ifndef DRAM_WQ_SIZE  
// #define DRAM_WQ_SIZE 2
// #endif

// #ifndef DRAM_RQ_SIZE
// #define DRAM_RQ_SIZE 2
// #endif

// #ifndef DRAM_CHANNELS
// #define DRAM_CHANNELS 1
// #endif

#include "operable.h"
#include "dramsim3.h"
#include <fmt/core.h>

#include <vector>
#include <limits>
#include <iostream>
#include <functional>
#include <unordered_map>

namespace dramsim3 {
    class MemorySystem;
};

extern uint8_t all_warmup_complete;

// Simple packet structure for DRAMSim3 wrapper
struct DRAMPacket {
    uint64_t address = 0;
    uint64_t event_cycle = 0;
    bool is_write = false;
    
    DRAMPacket() = default;
    DRAMPacket(uint64_t addr, bool write = false) : address(addr), is_write(write) {}
};

// Simple packet validation functions
bool is_packet_valid_dram(const DRAMPacket& packet) {
    return packet.address != 0;
}

bool is_packet_addr_equal_dram(const DRAMPacket& packet, uint64_t addr, int shift) {
    return (packet.address >> shift) == (addr >> shift);
}

class DRAMSim3_DRAM: public champsim::operable
{
public:
    DRAMSim3_DRAM(double freq_scale, const std::string& config_file, const std::string& output_dir):
        champsim::operable(freq_scale) {
            try {
                // Create read and write callback functions
                auto read_callback = [this](uint64_t address, uint64_t latency) {
                    uint64_t finish_cycle = global_sim_cycle;
                    uint64_t sent_cycle = 0;
                    
                    // Find the sent cycle for this address
                    auto it = pending_requests.find(address);
                    if (it != pending_requests.end()) {
                        sent_cycle = it->second;
                        pending_requests.erase(it);  // Remove completed request
                    }
                    
                    // ✅ DRAMSim3 완료 시 해당 요청의 dramsim_finished를 true로 설정
                    mark_request_finished(address);
                    // DRAMSim3 latency는 cycle 단위
                    double tCK = 0.416; // 예시: DDR5 2.4GHz 기준 tCK(ns)
                    // fmt::print("[READ CALLBACK] addr: 0x{:x} | finish_cycle-sent_cycle: {} | latency: {} | dramsim3_cycle(ns): {:.2f} | dramsim_to_champsim_cycle: {:.2f}\n", 
                    //           address, finish_cycle - sent_cycle, latency, dramsim3_cycle, dramsim_to_champsim_cycle);
                    fmt::print("[READ CALLBACK]  finish_cycle-sent_cycle: {} | dramsim3 cycle: {} | champsim ns: {:.1f}\n", 
                               finish_cycle - sent_cycle, latency,  (finish_cycle - sent_cycle) / 3.6);
                               
                };
                
                auto write_callback = [this](uint64_t address, uint64_t latency) {
                    uint64_t finish_cycle = global_sim_cycle;
                    uint64_t sent_cycle = 0;
                    
                    // Find the sent cycle for this address
                    auto it = pending_requests.find(address);
                    if (it != pending_requests.end()) {
                        sent_cycle = it->second;
                        pending_requests.erase(it);  // Remove completed request
                    }
                    
                    // ✅ DRAMSim3 완료 시 해당 요청의 dramsim_finished를 true로 설정
                    mark_request_finished(address);
                    double tCK = 0.416;
                    double dramsim3_cycle = latency * tCK;
                    double dramsim_to_champsim_cycle = dramsim3_cycle / (1000.0 / 3.6);
                    // fmt::print("[WRITE CALLBACK] addr: 0x{:x} | finish_cycle-sent_cycle: {} | latency: {} | dramsim3_cycle(ns): {:.2f} | dramsim_to_champsim_cycle: {:.2f}\n", 
                    //           address, finish_cycle - sent_cycle, latency, dramsim3_cycle, dramsim_to_champsim_cycle);
                    // fmt::print("[WRITE CALLBACK]  finish_cycle-sent_cycle: {} | latency: {} | dramsim3_cycle(ns): {:.2f} | dramsim_to_champsim_cycle: {:.2f}\n", 
                    //            finish_cycle - sent_cycle, latency, dramsim3_cycle, dramsim_to_champsim_cycle);
                    // fmt::print("[WRITE CALLBACK] addr: 0x{:x} | finish_cycle-sent_cycle: {} | latency: {} | dramsim3_cycle(ns): {:.2f} | dramsim_to_champsim_cycle: {:.2f}\n", 
                              // address, finish_cycle - sent_cycle, latency, dramsim3_cycle, dramsim_to_champsim_cycle);

                    // fmt::print("[WRITE CALLBACK]  finish_cycle-sent_cycle: {} | dramsim3 cycle: {} | champsim ns: {:.1f}\n", 
                    //            finish_cycle - sent_cycle, latency,  (finish_cycle - sent_cycle) / 3.6);

                    static double write_latency_sum = 0.0;
                    static int write_latency_count = 0;
                    write_latency_sum += dramsim3_cycle;
                    write_latency_count++;
                    double avg_write_latency = write_latency_sum / write_latency_count;
                    // fmt::print("[WRITE AVG] count: {} | avg_write_latency(ns): {:.2f}\n", write_latency_count, avg_write_latency);
                };
                
                memory_system_ = new dramsim3::MemorySystem(config_file, output_dir, read_callback, write_callback);
                fmt::print("[DEBUG] DRAMSim3_DRAM enabled mode - init complete\n");
            } catch (const std::exception& e) {
                fmt::print("[ERROR] DRAMSim3_DRAM failed to initialize: {}\n", e.what());
                memory_system_ = nullptr;
            }
        }

    ~DRAMSim3_DRAM() {
        if (memory_system_) {
            delete memory_system_;
            memory_system_ = nullptr;
            fmt::print("[DEBUG] DRAMSim3_DRAM destroyed\n");
        }
    }

    // DRAMSim3 interface for directory miss handling
    bool add_request(uint64_t address, bool is_write = false) {
        if (memory_system_) {
            // DRAMSim3 API 호출 전에 큐 상태 확인
            if (memory_system_->WillAcceptTransaction(address, is_write)) {
                // Record the sent cycle for this request
                pending_requests[address] = global_sim_cycle;
                
                bool success = memory_system_->AddTransaction(address, is_write);
                // fmt::print("[DEBUG] DRAMSim3 AddTransaction: addr=0x{:x} write={} success={} sent_cycle: {}\n", 
                //           address, is_write, success, global_sim_cycle);
                return success;
            } else {
                fmt::print("[DEBUG] DRAMSim3 queue full - cannot accept transaction for addr: 0x{:x} cycle: {}\n", address, global_sim_cycle);
                // fmt::print("[DEBUG] DRAMSim3 queue status - checking internal state\n");
                return false;
            }
        } else {
            fmt::print("[DEBUG] DRAMSim3 not initialized - ignoring request for addr: 0x{:x}\n", address);
            return false;
        }
    }

    // 큐 상태 확인 함수 추가
    void print_queue_status() {
        if (memory_system_) {
            fmt::print("[DEBUG] DRAMSim3 Queue Status Check\n");
            // DRAMSim3 내부 상태는 직접 접근할 수 없으므로 WillAcceptTransaction으로 간접 확인
            bool can_accept_read = memory_system_->WillAcceptTransaction(0x1000, false);
            bool can_accept_write = memory_system_->WillAcceptTransaction(0x1000, true);
            fmt::print("[DEBUG] Can accept read: {} | Can accept write: {}\n", can_accept_read, can_accept_write);
        }
    }

    long operate() {
        if (memory_system_) {
            // DRAMSim3 클럭 진행
            memory_system_->ClockTick();
            // fmt::print("[DEBUG] DRAMSim3 ClockTick at global_sim_cycle: {}\n", global_sim_cycle);
            // print_queue_status();
            return 0;
        } else {
            // DRAMSim3가 초기화되지 않은 경우
            return 0;
        }
    }

    void PrintStats() { 
        if (memory_system_) {
            fmt::print("[DEBUG] DRAMSim3 Statistics:\n");
            memory_system_->PrintStats();
        } else {
            fmt::print("[DEBUG] DRAMSim3 not initialized - no stats to print\n");
        }
    }

    // ✅ DRAMSim3 요청 완료 시 dramsim_finished 플래그 설정
    void mark_request_finished(uint64_t address) {
        // 전역 함수를 통해 DRAM controller의 dramsim_finished 플래그 설정
        extern void set_dramsim_finished_for_address(uint64_t address);
        set_dramsim_finished_for_address(address);
        
        // fmt::print("[DEBUG] DRAMSim3 marked request finished for addr: 0x{:x} cycle: {}\n", address, global_sim_cycle);
    }

protected:
    dramsim3::MemorySystem* memory_system_;
    std::vector<DRAMPacket> WQ;
    std::vector<DRAMPacket> RQ;
    
    // Track pending requests to measure latency
    std::unordered_map<uint64_t, uint64_t> pending_requests; // address -> sent_cycle
};

#endif
