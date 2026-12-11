// eviction_message.cpp
#include "champsim.h"

// 큐와 뮤텍스 초기화
// std::queue<EvictionMessage> eviction_queue;

// champsim.cc나 main 초기화 부분에 eviction_queue 배열 초기화
// std::array<std::queue<EvictionMessage>, DRAM_CHANNELS> eviction_queue;
std::unordered_map<int, std::queue<EvictionMessage>> eviction_queue;

#ifdef NOISY_IDEAL_MODE
std::array<std::queue<EvictionMessage>, DRAM_CHANNELS> invalidation_queue; // NOISY_IDEAL_MODE용 invalidation queue 정의
#endif
