#include "champsim.h"

std::unordered_map<int, std::queue<EvictionMessage>> eviction_queue;

#ifdef NOISY_IDEAL_MODE
std::array<std::queue<EvictionMessage>, DRAM_CHANNELS> invalidation_queue; // Pending invalidation messages for the ideal eviction policy.
#endif
