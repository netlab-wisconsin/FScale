#include "switch.h"

#if defined(FSCALE_DIRECTORY_EVALUATION)
#else
#include <array>
#endif
#include <algorithm>
#if defined(FSCALE_DIRECTORY_EVALUATION)
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
#include <deque>
#else
#include <cstring>
#include <deque>
#endif
#include <iterator>
#if defined(FSCALE_DIRECTORY_EVALUATION)
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
#include <vector>
#else
#include <limits>
#include <numeric>
#include <string>
#include <vector>
#endif

#include <fmt/core.h>
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
#include <fmt/format.h>
#endif

#if defined(FSCALE_DIRECTORY_EVALUATION)
#include "champsim.h"
#endif
#include "dram_controller.h"
#include "util/span.h"

#ifdef OPERATION_INTENSITY_PROFILING_MODE
extern DirectoryOpStats ch0_dir_stats;
#endif
extern uint64_t global_sim_cycle;               // by_mj
#if defined(FSCALE_DIRECTORY_EVALUATION)
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)

#ifdef SWITCH_BOTTLENECK_DEBUG
namespace {

constexpr std::size_t SWITCH_EGRESS_QUEUE_SIZE = 16;
constexpr uint64_t SWITCH_EGRESS_LINK_LATENCY = 0;
// constexpr uint64_t SWITCH_EGRESS_LINK_LATENCY = 270; //70ns egress 25 EA 25 retimer 25
constexpr uint32_t SWITCH_EGRESS_DIR_STALL_MAX_ROUNDS = 256;
constexpr uint64_t SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY = 648;
constexpr uint64_t SWITCH_EGRESS_Q_FULL_ROUND_TRIP_PENALTY = 648;

struct switch_egress_entry {
  champsim::channel::request_type pkt;
  champsim::channel* uplink;
  uint32_t channel_id;
  uint64_t enqueue_cycle;
  uint64_t ready_cycle;
  uint32_t dir_stall_rounds;
};

std::vector<std::deque<switch_egress_entry>> g_switch_egress_q_per_port_gfd{};
std::vector<std::deque<switch_egress_entry>> g_switch_egress_q_per_gfd{};
uint64_t g_switch_egress_enqueue_ok = 0;
uint64_t g_switch_egress_enqueue_full = 0;
uint64_t g_switch_egress_dequeue_ok = 0;
uint64_t g_switch_egress_stall_dir_full = 0;
uint64_t g_switch_egress_stall_rq_full = 0;
uint64_t g_switch_egress_wait_cycles = 0;
uint64_t g_switch_egress_force_after_dir_stall = 0;
uint64_t g_switch_egress_global_penalty_broadcast = 0;
std::array<bool, DRAM_CHANNELS> g_prev_dir_full{};
std::array<bool, DRAM_CHANNELS> g_prev_egress_q_full{};
uint64_t g_switch_egress_gfd_full_events = 0;
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_port_full_count{};

void ensure_egress_q_layout()
{
  if (!g_switch_egress_q_per_gfd.empty())
    return;

  g_switch_egress_q_per_gfd.assign(DRAM_CHANNELS, {});
  g_prev_dir_full.fill(false);
  g_prev_egress_q_full.fill(false);
}

std::size_t egress_q_total_occupancy()
{
  std::size_t total = 0;
  for (const auto& q : g_switch_egress_q_per_gfd)
    total += q.size();
  return total;
}

std::size_t egress_q_total_capacity()
{
  return g_switch_egress_q_per_gfd.size() * SWITCH_EGRESS_QUEUE_SIZE;
}

void broadcast_gfd_full_penalty(uint32_t gfd, uint64_t now_cycle)
{
  auto& q = g_switch_egress_q_per_gfd[gfd];
  for (auto& entry : q) {
    const auto base = std::max(entry.ready_cycle, now_cycle);
    entry.ready_cycle = base + SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY;
  }
}

std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_attempt_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_success_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_fail_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_dir_full_streak{};

void broadcast_dir_full_penalty_to_all_egress_entries(uint64_t now_cycle)
{
  for (auto& q : g_switch_egress_q_per_gfd) {
    for (auto& entry : q) {
      const auto base = std::max(entry.ready_cycle, now_cycle);
      entry.ready_cycle = base + SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY;
    }
  }
}

double queue_occ_ratio(const DRAM_CHANNEL::queue_type& q)
{
  if (q.empty())
    return 0.0;

  const auto used = std::count_if(std::begin(q), std::end(q), [](const auto& pkt) { return pkt.has_value(); });
  return static_cast<double>(used) / static_cast<double>(q.size());
}

double rq_fail_ratio(uint32_t ch)
{
  const auto attempts = g_dbg_rq_attempt_total[ch];
  if (attempts == 0)
    return 0.0;

  return static_cast<double>(g_dbg_rq_fail_total[ch]) / static_cast<double>(attempts);
}

} // namespace
#endif
#else
extern std::vector<uint64_t> g_cpu_instr_count;

inline bool is_target_app_cpu(int cpu)
{
#ifdef SINGLE_TARGET_CPU
  return cpu == SINGLE_TARGET_CPU;
#else
  return cpu >= 0 && cpu < static_cast<int>(NUM_CPUS) && (cpu % 2 == 0);
#endif
}

#if defined(CMS_FREEZE) || defined(CMS_PIFO)
namespace {

static constexpr int NUM_CPU = 16;
static constexpr int NUM_EGRESS = 22;

static constexpr int CMS_D = 3;
static constexpr int CMS_W = 64;

#ifndef CMS_CONTROL_INTERVAL
#define CMS_CONTROL_INTERVAL 10000
#endif
#ifndef CMS_HOLD_TIME
#define CMS_HOLD_TIME 100000
#endif
#ifndef CMS_BLOCK_REQUIRE_FULL_PRESSURE
#define CMS_BLOCK_REQUIRE_FULL_PRESSURE 1
#endif
#ifndef CMS_BLOCK_MIN_SCORE
#define CMS_BLOCK_MIN_SCORE 1
#endif

static constexpr uint64_t CONTROL_INTERVAL = CMS_CONTROL_INTERVAL;
static constexpr uint64_t HOLD_TIME = CMS_HOLD_TIME;

struct CountMinSketch {
  uint32_t table[CMS_D][CMS_W] = {};

  inline uint32_t hash(int r, uint64_t key) const
  {
    uint64_t x = key + 0x9e3779b97f4a7c15ULL * static_cast<uint64_t>(r + 1);
    x ^= (x >> 30);
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= (x >> 27);
    x *= 0x94d049bb133111ebULL;
    x ^= (x >> 31);
    return static_cast<uint32_t>(x % CMS_W);
  }

  inline void update(uint64_t key)
  {
    for (int r = 0; r < CMS_D; r++)
      table[r][hash(r, key)]++;
  }

  inline uint32_t estimate(uint64_t key) const
  {
    uint32_t v = std::numeric_limits<uint32_t>::max();
    for (int r = 0; r < CMS_D; r++)
      v = std::min(v, table[r][hash(r, key)]);
    return v;
  }

  inline void clear() { std::memset(table, 0, sizeof(table)); }
};

inline uint64_t make_key(int cpu, int egress)
{
  return static_cast<uint64_t>(cpu) * static_cast<uint64_t>(NUM_EGRESS) + static_cast<uint64_t>(egress);
}

CountMinSketch attempt_cms;
CountMinSketch full_cms;

bool blocked_cpu[NUM_CPU] = {false};
uint64_t unblock_cycle[NUM_CPU] = {0};

uint64_t last_control_cycle = 0;
uint64_t g_cms_control_events = 0;
uint64_t g_cms_block_assignments = 0;
uint64_t g_cms_freeze_skip_count = 0;
uint64_t g_cms_blocked_cpu_cycles = 0;
uint64_t g_cms_blocked_cpu_max = 0;
uint64_t g_cms_target_victim_bypass = 0;
int g_cms_last_hot_egress = -1;
int g_cms_last_victim_cpu = -1;
uint64_t g_cms_last_pressure = 0;
uint64_t g_cms_last_victim_score = 0;

inline uint64_t get_rank(int cpu_id, uint64_t base_rank)
{
#ifdef CMS_PIFO
  if (cpu_id >= 0 && cpu_id < NUM_CPU && blocked_cpu[cpu_id] && global_sim_cycle < unblock_cycle[cpu_id])
    return base_rank + 1000;
#endif
  return base_rank;
}

inline uint64_t cms_congestion_score(int cpu, int egress)
{
  const uint64_t attempt = attempt_cms.estimate(make_key(cpu, egress));
  const uint64_t full = full_cms.estimate(make_key(cpu, egress));
  return attempt + 4 * full;
}

} // namespace
#endif

#ifdef SWITCH_BOTTLENECK_DEBUG
namespace {

constexpr std::size_t SWITCH_EGRESS_QUEUE_SIZE = SWITCH_EGRESS_QUEUE_SIZE_CONFIG;
constexpr uint64_t SWITCH_EGRESS_LINK_LATENCY = 0;
// constexpr uint64_t SWITCH_EGRESS_LINK_LATENCY = 270; //70ns egress 25 EA 25 retimer 25
constexpr uint32_t SWITCH_EGRESS_DIR_STALL_MAX_ROUNDS = 256;
constexpr uint64_t SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY = 648;
constexpr uint64_t SWITCH_EGRESS_Q_FULL_ROUND_TRIP_PENALTY = 648;
// Egress service interval (cycles) per downstream port.
// Derived from: flit=256B, link=32GB/s, 1.6GHz -> ~13 cycles serialization time.
constexpr uint32_t SWITCH_EGRESS_SERVICE_INTERVAL = 13;

#ifndef HOSTQ_BG_TOKEN_BUCKET
#define HOSTQ_BG_TOKEN_BUCKET 0
#endif
#ifndef HOSTQ_BG_TOKEN_NUM
#define HOSTQ_BG_TOKEN_NUM 1
#endif
#ifndef HOSTQ_BG_TOKEN_DEN
#define HOSTQ_BG_TOKEN_DEN 65
#endif
#ifndef HOSTQ_BG_TOKEN_BUCKET_CAP_REQ
#define HOSTQ_BG_TOKEN_BUCKET_CAP_REQ 4
#endif
#ifndef HOSTQ_BASELINE_BG_FIRST
#define HOSTQ_BASELINE_BG_FIRST 0
#endif
#ifndef HOSTQ_CMS_SKIP_BLOCKED_BG
#define HOSTQ_CMS_SKIP_BLOCKED_BG 1
#endif
#ifndef CMS_BLOCKED_BG_RQ_RETRY_PENALTY
#define CMS_BLOCKED_BG_RQ_RETRY_PENALTY 0
#endif
#ifndef CMS_BLOCKED_BG_DIR_PRESSURE_PENALTY
#define CMS_BLOCKED_BG_DIR_PRESSURE_PENALTY 0
#endif

struct switch_egress_entry {
  champsim::channel::request_type pkt;
  champsim::channel* uplink;
  uint32_t channel_id;
  uint64_t enqueue_cycle;
  uint64_t ready_cycle;
  uint32_t dir_stall_rounds;
};

std::vector<std::deque<switch_egress_entry>> g_switch_egress_q_per_port_gfd{};
std::vector<std::deque<switch_egress_entry>> g_switch_host_q_per_gfd{};
std::vector<std::deque<switch_egress_entry>> g_switch_egress_q_per_gfd{};
uint64_t g_switch_host_enqueue_ok = 0;
uint64_t g_switch_host_schedule_attempt = 0;
uint64_t g_switch_host_schedule_ok = 0;
uint64_t g_switch_host_wait_cycles = 0;
#if HOSTQ_BG_TOKEN_BUCKET
constexpr uint64_t HOSTQ_BG_TOKEN_SCALE = 1024;
constexpr uint64_t HOSTQ_BG_TOKEN_COST = static_cast<uint64_t>(HOSTQ_BG_TOKEN_DEN) * HOSTQ_BG_TOKEN_SCALE;
constexpr uint64_t HOSTQ_BG_TOKEN_CAPACITY =
    static_cast<uint64_t>(HOSTQ_BG_TOKEN_BUCKET_CAP_REQ) * HOSTQ_BG_TOKEN_COST;
std::array<uint64_t, DRAM_CHANNELS> g_switch_host_bg_tokens{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_host_bg_last_refill_cycle{};
uint64_t g_switch_host_bg_token_consume = 0;
uint64_t g_switch_host_bg_token_defer = 0;
#endif
#ifdef CMS_PIFO
uint64_t g_switch_host_pifo_target_first = 0;
uint64_t g_switch_host_pifo_blocked_bg_defer = 0;
uint64_t g_switch_egress_pifo_target_first = 0;
uint64_t g_switch_egress_pifo_blocked_bg_defer = 0;
#endif
uint64_t g_switch_egress_enqueue_ok = 0;
uint64_t g_switch_egress_enqueue_full = 0;
uint64_t g_switch_egress_dequeue_ok = 0;
uint64_t g_switch_egress_stall_dir_full = 0;
uint64_t g_switch_egress_stall_rq_full = 0;
uint64_t g_switch_egress_wait_cycles = 0;
uint64_t g_switch_egress_target_dequeue_ok = 0;
uint64_t g_switch_egress_target_wait_cycles = 0;
uint64_t g_switch_egress_force_after_dir_stall = 0;
uint64_t g_switch_egress_global_penalty_broadcast = 0;
std::array<bool, DRAM_CHANNELS> g_prev_dir_full{};
std::array<bool, DRAM_CHANNELS> g_prev_egress_q_full{};
uint64_t g_switch_egress_gfd_full_events = 0;
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_port_full_count{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_route_attempt_by_port{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_enqueue_ok_by_port{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_dequeue_ok_by_port{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_wait_cycles_by_port{};
std::array<uint64_t, NUM_CPUS> g_switch_egress_route_attempt_by_cpu{};
std::array<uint64_t, NUM_CPUS> g_switch_egress_enqueue_ok_by_cpu{};
std::array<uint64_t, NUM_CPUS> g_switch_egress_enqueue_full_by_cpu{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_target_route_attempt_by_port{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_target_enqueue_ok_by_port{};
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_target_enqueue_full_by_port{};
std::array<std::array<uint64_t, NUM_CPUS>, DRAM_CHANNELS> g_switch_egress_route_attempt_by_port_cpu{};
std::array<std::array<uint64_t, NUM_CPUS>, DRAM_CHANNELS> g_switch_egress_enqueue_ok_by_port_cpu{};
std::array<std::array<uint64_t, NUM_CPUS>, DRAM_CHANNELS> g_switch_egress_enqueue_full_by_port_cpu{};
// CXL PIFO-style ingress scheduling statistics: per-CPU view inside the window.
std::array<uint64_t, NUM_CPUS> g_cxl_pifo_window_seen_blocked_by_cpu{};
std::array<uint64_t, NUM_CPUS> g_cxl_pifo_window_seen_unblocked_by_cpu{};
std::array<uint64_t, NUM_CPUS> g_cxl_pifo_served_blocked_by_cpu{};
std::array<uint64_t, NUM_CPUS> g_cxl_pifo_served_unblocked_by_cpu{};
// Last cycle when each downstream port successfully attempted a dequeue to DRAM RQ
std::array<uint64_t, DRAM_CHANNELS> g_switch_egress_last_service_cycle{};

void ensure_egress_q_layout()
{
  if (!g_switch_egress_q_per_gfd.empty())
    return;

  g_switch_host_q_per_gfd.assign(DRAM_CHANNELS, {});
  g_switch_egress_q_per_gfd.assign(DRAM_CHANNELS, {});
  g_prev_dir_full.fill(false);
  g_prev_egress_q_full.fill(false);
  g_switch_egress_last_service_cycle.fill(0);
#if HOSTQ_BG_TOKEN_BUCKET
  g_switch_host_bg_tokens.fill(0);
  g_switch_host_bg_last_refill_cycle.fill(0);
#endif
}

std::size_t host_q_total_occupancy()
{
  std::size_t total = 0;
  for (const auto& q : g_switch_host_q_per_gfd)
    total += q.size();
  return total;
}

std::size_t egress_q_total_occupancy()
{
  std::size_t total = 0;
  for (const auto& q : g_switch_egress_q_per_gfd)
    total += q.size();
  return total;
}

std::size_t egress_q_total_capacity()
{
  return g_switch_egress_q_per_gfd.size() * SWITCH_EGRESS_QUEUE_SIZE;
}

void broadcast_gfd_full_penalty(uint32_t gfd, uint64_t now_cycle)
{
  auto& q = g_switch_egress_q_per_gfd[gfd];
  for (auto& entry : q) {
    const auto base = std::max(entry.ready_cycle, now_cycle);
    entry.ready_cycle = base + SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY;
  }
}

#if HOSTQ_BG_TOKEN_BUCKET
bool is_background_app_cpu(uint32_t cpu)
{
  return cpu < static_cast<uint32_t>(NUM_CPUS) && !is_target_app_cpu(static_cast<int>(cpu));
}

void refill_host_bg_tokens(uint32_t gfd)
{
  if (gfd >= g_switch_host_bg_tokens.size())
    return;

  auto& last_refill = g_switch_host_bg_last_refill_cycle[gfd];
  if (last_refill == 0) {
    last_refill = global_sim_cycle;
    return;
  }

  if (global_sim_cycle <= last_refill)
    return;

  const uint64_t elapsed = global_sim_cycle - last_refill;
  const uint64_t refill = elapsed * static_cast<uint64_t>(HOSTQ_BG_TOKEN_NUM) * HOSTQ_BG_TOKEN_SCALE;
  g_switch_host_bg_tokens[gfd] = std::min(HOSTQ_BG_TOKEN_CAPACITY, g_switch_host_bg_tokens[gfd] + refill);
  last_refill = global_sim_cycle;
}

bool host_bg_token_available(const switch_egress_entry& entry, uint32_t gfd)
{
  if (!is_background_app_cpu(entry.pkt.cpu))
    return true;

  if (gfd >= g_switch_host_bg_tokens.size())
    return false;

  return g_switch_host_bg_tokens[gfd] >= HOSTQ_BG_TOKEN_COST;
}

void consume_host_bg_token(const switch_egress_entry& entry, uint32_t gfd)
{
  if (!is_background_app_cpu(entry.pkt.cpu))
    return;

  if (gfd < g_switch_host_bg_tokens.size() && g_switch_host_bg_tokens[gfd] >= HOSTQ_BG_TOKEN_COST) {
    g_switch_host_bg_tokens[gfd] -= HOSTQ_BG_TOKEN_COST;
    ++g_switch_host_bg_token_consume;
  }
}

#endif

#ifdef CMS_PIFO
int host_pifo_rank(const switch_egress_entry& entry)
{
  if (entry.pkt.cpu < NUM_CPUS && is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
    return 0;

  if (entry.pkt.cpu < static_cast<uint32_t>(NUM_CPU) && blocked_cpu[entry.pkt.cpu] && global_sim_cycle < unblock_cycle[entry.pkt.cpu])
    return 2;

  return 1;
}

bool is_blocked_background_entry(const switch_egress_entry& entry)
{
  return entry.pkt.cpu < static_cast<uint32_t>(NUM_CPU) && !is_target_app_cpu(static_cast<int>(entry.pkt.cpu)) &&
         blocked_cpu[entry.pkt.cpu] && global_sim_cycle < unblock_cycle[entry.pkt.cpu];
}

bool host_pifo_skip_entry(const switch_egress_entry& entry)
{
#if HOSTQ_CMS_SKIP_BLOCKED_BG
  return is_blocked_background_entry(entry);
#else
  (void)entry;
  return false;
#endif
}

std::deque<switch_egress_entry>::iterator select_host_entry_for_egress(std::deque<switch_egress_entry>& q, uint32_t gfd)
{
  auto best = q.end();
  int best_rank = std::numeric_limits<int>::max();
  uint64_t best_enqueue_cycle = std::numeric_limits<uint64_t>::max();

  for (auto it = q.begin(); it != q.end(); ++it) {
    if (host_pifo_skip_entry(*it)) {
      ++g_switch_host_pifo_blocked_bg_defer;
      continue;
    }
#if HOSTQ_BG_TOKEN_BUCKET
    if (!host_bg_token_available(*it, gfd))
      continue;
#else
    (void)gfd;
#endif
    const int rank = host_pifo_rank(*it);
    if (best == q.end() || rank < best_rank || (rank == best_rank && it->enqueue_cycle < best_enqueue_cycle)) {
      best = it;
      best_rank = rank;
      best_enqueue_cycle = it->enqueue_cycle;
    }
  }

  return best;
}
#else
std::deque<switch_egress_entry>::iterator select_host_entry_for_egress(std::deque<switch_egress_entry>& q, uint32_t gfd)
{
#if HOSTQ_BG_TOKEN_BUCKET
#if HOSTQ_BASELINE_BG_FIRST
  auto first_target = q.end();
  for (auto it = q.begin(); it != q.end(); ++it) {
    if (!host_bg_token_available(*it, gfd)) {
      if (first_target == q.end() && !is_background_app_cpu(it->pkt.cpu))
        first_target = it;
      continue;
    }

    if (is_background_app_cpu(it->pkt.cpu))
      return it;

    if (first_target == q.end())
      first_target = it;
  }
  return first_target;
#else
  for (auto it = q.begin(); it != q.end(); ++it) {
    if (host_bg_token_available(*it, gfd))
      return it;
  }
  return q.end();
#endif
#else
  (void)gfd;
  return q.begin();
#endif
}
#endif

#ifdef CMS_PIFO
std::deque<switch_egress_entry>::iterator select_egress_entry_for_rq(std::deque<switch_egress_entry>& q)
{
  auto best = q.end();
  int best_rank = std::numeric_limits<int>::max();
  uint64_t best_enqueue_cycle = std::numeric_limits<uint64_t>::max();

  for (auto it = q.begin(); it != q.end(); ++it) {
    if (global_sim_cycle < it->ready_cycle)
      continue;

    const int rank = host_pifo_rank(*it);
    if (best == q.end() || rank < best_rank || (rank == best_rank && it->enqueue_cycle < best_enqueue_cycle)) {
      best = it;
      best_rank = rank;
      best_enqueue_cycle = it->enqueue_cycle;
    }
  }

  return best;
}
#else
std::deque<switch_egress_entry>::iterator select_egress_entry_for_rq(std::deque<switch_egress_entry>& q)
{
  if (q.empty())
    return q.end();

  return q.begin();
}
#endif

std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_attempt_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_success_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_rq_fail_total{};
std::array<uint64_t, DRAM_CHANNELS> g_dbg_dir_full_streak{};

void broadcast_dir_full_penalty_to_all_egress_entries(uint64_t now_cycle)
{
  for (auto& q : g_switch_egress_q_per_gfd) {
    for (auto& entry : q) {
      const auto base = std::max(entry.ready_cycle, now_cycle);
      entry.ready_cycle = base + SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY;
    }
  }
}

double queue_occ_ratio(const DRAM_CHANNEL::queue_type& q)
{
  if (q.empty())
    return 0.0;

  const auto used = std::count_if(std::begin(q), std::end(q), [](const auto& pkt) { return pkt.has_value(); });
  return static_cast<double>(used) / static_cast<double>(q.size());
}

double rq_fail_ratio(uint32_t ch)
{
  const auto attempts = g_dbg_rq_attempt_total[ch];
  if (attempts == 0)
    return 0.0;

  return static_cast<double>(g_dbg_rq_fail_total[ch]) / static_cast<double>(attempts);
}

} // namespace
#endif
#endif

#ifdef SWITCH_CACHE_CONFIG
bool MEMORY_CONTROLLER::switch_cache_lookup(uint32_t channel_id, uint64_t tag, DirectoryEntry& out)
{
  for (auto& e : switch_dir_cache) {
    if (e.valid && e.channel_id == channel_id && e.tag == tag) {
      e.lru_stamp = ++switch_dir_cache_lru_clock;
      out = DirectoryEntry(e.tag, e.state, e.cpu_mask);
      out.set_access_bits(1);
      ++switch_dir_cache_hit;
      return true;
    }
  }

  ++switch_dir_cache_miss;
  return false;
}

void MEMORY_CONTROLLER::switch_cache_upsert(uint32_t channel_id, const DirectoryEntry& entry)
{
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
  // Update existing line first.
#endif
  for (auto& e : switch_dir_cache) {
    if (e.valid && e.channel_id == channel_id && e.tag == entry.tag()) {
      e.state = entry.state();
      e.cpu_mask = entry.cpu_mask();
      e.lru_stamp = ++switch_dir_cache_lru_clock;
      return;
    }
  }

#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
  // Prefer empty slot, otherwise evict global LRU.
#endif
  auto victim_it = std::find_if(std::begin(switch_dir_cache), std::end(switch_dir_cache), [](const auto& e) { return !e.valid; });
  if (victim_it == std::end(switch_dir_cache)) {
#if defined(FSCALE_DIRECTORY_EVALUATION)
    if (SWITCH_CACHE_SIZE == 0)
      return;

    if (switch_dir_cache.size() < SWITCH_CACHE_SIZE) {
      switch_cache_entry new_entry{};
      new_entry.valid = true;
      new_entry.channel_id = channel_id;
      new_entry.tag = entry.tag();
      new_entry.state = entry.state();
      new_entry.cpu_mask = entry.cpu_mask();
      new_entry.lru_stamp = ++switch_dir_cache_lru_clock;
      switch_dir_cache.push_back(new_entry);
      return;
    }
  }

  // switch_with_data mode (saved): plain LRU replacement.
  // if (victim_it == std::end(switch_dir_cache)) {
  //   victim_it = std::min_element(std::begin(switch_dir_cache), std::end(switch_dir_cache),
  //                                [](const auto& a, const auto& b) { return a.lru_stamp < b.lru_stamp; });
  // }

  const bool incoming_is_modified = (entry.state() == MESI_M);
  if (victim_it == std::end(switch_dir_cache)) {
    // M-priority policy:
    // 1) Prefer evicting the oldest non-M entry (S/E/I-like clean states).
    // 2) If incoming entry is non-M and all residents are M, skip admission.
    // 3) If incoming entry is M and all residents are M, fall back to global LRU.
    victim_it = std::min_element(
        std::begin(switch_dir_cache), std::end(switch_dir_cache),
        [](const auto& a, const auto& b) {
          const bool a_non_m = a.state != MESI_M;
          const bool b_non_m = b.state != MESI_M;
          if (a_non_m != b_non_m)
            return a_non_m;
          return a.lru_stamp < b.lru_stamp;
        });

    if (!incoming_is_modified && victim_it != std::end(switch_dir_cache) && victim_it->state == MESI_M)
      return;
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
    if (SWITCH_CACHE_SIZE == 0)
      return;

    if (switch_dir_cache.size() < SWITCH_CACHE_SIZE) {
      switch_cache_entry new_entry{};
      new_entry.valid = true;
      new_entry.channel_id = channel_id;
      new_entry.tag = entry.tag();
      new_entry.state = entry.state();
      new_entry.cpu_mask = entry.cpu_mask();
      new_entry.lru_stamp = ++switch_dir_cache_lru_clock;
      switch_dir_cache.push_back(new_entry);
      return;
    }
  }

  const bool incoming_is_modified = (entry.state() == MESI_M);
  if (victim_it == std::end(switch_dir_cache)) {
    // M-priority policy:
    // 1) Prefer evicting the oldest non-M entry.
    // 2) If incoming entry is non-M and all residents are M, skip admission.
    // 3) If incoming entry is M and all residents are M, fall back to global LRU.
    victim_it = std::min_element(
        std::begin(switch_dir_cache), std::end(switch_dir_cache),
        [](const auto& a, const auto& b) {
          const bool a_non_m = a.state != MESI_M;
          const bool b_non_m = b.state != MESI_M;
          if (a_non_m != b_non_m)
            return a_non_m;
          return a.lru_stamp < b.lru_stamp;
        });

    if (!incoming_is_modified && victim_it != std::end(switch_dir_cache) && victim_it->state == MESI_M)
      return;
#else
    victim_it = std::min_element(std::begin(switch_dir_cache), std::end(switch_dir_cache),
                                 [](const auto& a, const auto& b) { return a.lru_stamp < b.lru_stamp; });
#endif
  }

  victim_it->valid = true;
  victim_it->channel_id = channel_id;
  victim_it->tag = entry.tag();
  victim_it->state = entry.state();
  victim_it->cpu_mask = entry.cpu_mask();
  victim_it->lru_stamp = ++switch_dir_cache_lru_clock;
}

void MEMORY_CONTROLLER::switch_cache_invalidate(uint32_t channel_id, uint64_t tag)
{
  for (auto& e : switch_dir_cache) {
    if (e.valid && e.channel_id == channel_id && e.tag == tag) {
      e.valid = false;
      return;
    }
  }
}

uint64_t MEMORY_CONTROLLER::switch_cache_scaled_penalty(uint64_t base_penalty, bool cache_hit) const
{
  return cache_hit ? (base_penalty / 2) : base_penalty;
}
#endif

#if defined(FSCALE_DIRECTORY_EVALUATION)
#if defined(SWITCH_MULTI_TENANT_DEBUG) || defined(SWITCH_MULTI_TENANT_PROFILE)
namespace {

bool is_noncoh(uint64_t address)
{
  return (address >= MIX_TRACE_NONCOH_ADDR_START && address <= MIX_TRACE_NONCOH_ADDR_END);
}

uint64_t g_switch_ingress_seq_c = 0;
uint64_t g_switch_ingress_seq_n = 0;

} // namespace
#endif

#endif
switch_ingress_stats switch_ingress_drain(champsim::channel& uplink, const switch_accept_fn& on_read_like, const switch_accept_fn& on_write,
                                          int ingress_port)
{
#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef SWITCH_MULTI_TENANT_DEBUG
  static int ingress_cn_debug_budget = 20000;
  static int ingress_cn_packet_debug_budget = 50000;
#endif

  switch_ingress_stats stats;
  auto rq_before = uplink.RQ.size();
  auto pq_before = uplink.PQ.size();
  auto wq_before = uplink.WQ.size();

#ifdef SWITCH_MULTI_TENANT_DEBUG
  auto log_sent_packet = [&](const champsim::channel::request_type& pkt, const char* qname) {
    const bool is_n = is_noncoh(pkt.address);
    const uint64_t class_seq = is_n ? ++g_switch_ingress_seq_n : ++g_switch_ingress_seq_c;

    if (ingress_cn_packet_debug_budget > 0) {
      --ingress_cn_packet_debug_budget;
      // fmt::print(
      //     "[SWITCH-INGRESS-CN-PKT] send_gcyc={} port={} q={} class={}#{} instr_id={} addr={:#x} vaddr={:#x} ip={:#x} type={}\n",
      //     global_sim_cycle, ingress_port, qname, (is_n ? "N" : "C"), class_seq, pkt.instr_id, pkt.address, pkt.v_address, pkt.ip,
      //     static_cast<unsigned>(pkt.type));
    }
  };
#endif

#ifdef SWITCH_MULTI_TENANT_DEBUG
  std::size_t input_n = 0;
  std::size_t input_c = 0;
  std::size_t moved_n = 0;
  std::size_t moved_c = 0;
#else
  (void)ingress_port;
#endif

  for (auto q : {std::ref(uplink.RQ), std::ref(uplink.PQ)}) {
    auto [begin, end] = champsim::get_span_p(std::cbegin(q.get()), std::cend(q.get()), on_read_like);
    auto moved = static_cast<std::size_t>(std::distance(begin, end));

#ifdef SWITCH_MULTI_TENANT_DEBUG
    const char* qname = (&q.get() == &uplink.RQ) ? "RQ" : "PQ";

    for (auto it = std::cbegin(q.get()); it != std::cend(q.get()); ++it) {
      if (is_noncoh(it->address))
        ++input_n;
      else
        ++input_c;
    }
    for (auto it = begin; it != end; ++it) {
      if (is_noncoh(it->address))
        ++moved_n;
      else
        ++moved_c;

      log_sent_packet(*it, qname);
    }
#endif
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
  switch_ingress_stats stats;
  (void)ingress_port;

  // Avoid ingress HOL blocking: try each packet and remove only those accepted.
  for (auto q : {std::ref(uplink.RQ), std::ref(uplink.PQ)}) {
    std::size_t moved = 0;
    for (auto it = q.get().begin(); it != q.get().end();) {
      if (on_read_like(*it)) {
        it = q.get().erase(it);
        ++moved;
      } else {
        ++it;
      }
    }
#else
  switch_ingress_stats stats;
  (void)ingress_port;

  // CXL PIFO queue model at ingress: schedule within a finite window, reorder by CPU heaviness.
  static constexpr std::size_t CXL_PIFO_WINDOW_SIZE = 64;

  for (auto q_ref : {std::ref(uplink.RQ), std::ref(uplink.PQ)}) {
    auto& q = q_ref.get();
    std::size_t moved = 0;

    if (!q.empty()) {
      const std::size_t window = std::min<std::size_t>(q.size(), CXL_PIFO_WINDOW_SIZE);

      // Within the window, prioritize light senders over heavy senders (as marked by CMS).
      std::deque<champsim::channel::request_type> light;
      std::deque<champsim::channel::request_type> heavy;

      for (std::size_t i = 0; i < window; ++i) {
        const auto& pkt = q[i];
        bool is_heavy = false;

#if defined(CMS_FREEZE) || defined(CMS_PIFO)
        if (pkt.cpu < static_cast<uint32_t>(NUM_CPU) && blocked_cpu[pkt.cpu] && global_sim_cycle < unblock_cycle[pkt.cpu])
          is_heavy = true;
#endif

#ifdef SWITCH_BOTTLENECK_DEBUG
        if (pkt.cpu < NUM_CPUS) {
          if (is_heavy)
            ++g_cxl_pifo_window_seen_blocked_by_cpu[pkt.cpu];
          else
            ++g_cxl_pifo_window_seen_unblocked_by_cpu[pkt.cpu];
        }
#endif

        if (is_heavy)
          heavy.push_back(pkt);
        else
          light.push_back(pkt);
      }

      // Rewrite only the window region: light senders first, then heavy senders.
      std::size_t idx = 0;
      for (auto& pkt : light)
        q[idx++] = pkt;
      for (auto& pkt : heavy)
        q[idx++] = pkt;

      // Drain only up to the window; the rest stay for future scheduling epochs.
      std::size_t processed = 0;
      for (auto it = q.begin(); it != q.end() && processed < window;) {
        if (on_read_like(*it)) {
#ifdef SWITCH_BOTTLENECK_DEBUG
          if (it->cpu < NUM_CPUS) {
            bool is_heavy_here = false;
#if defined(CMS_FREEZE) || defined(CMS_PIFO)
            if (blocked_cpu[it->cpu] && global_sim_cycle < unblock_cycle[it->cpu])
              is_heavy_here = true;
#endif
            if (is_heavy_here)
              ++g_cxl_pifo_served_blocked_by_cpu[it->cpu];
            else
              ++g_cxl_pifo_served_unblocked_by_cpu[it->cpu];
          }
#endif
          it = q.erase(it);
          ++moved;
        } else {
          ++it;
        }
        ++processed;
      }
    }
#endif

#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
    if (&q.get() == &uplink.RQ)
#else
    if (&q == &uplink.RQ)
#endif
      stats.rq_moved = moved;
    else
      stats.pq_moved = moved;
#if defined(FSCALE_DIRECTORY_EVALUATION)

    q.get().erase(begin, end);
#endif
  }

#if defined(FSCALE_DIRECTORY_EVALUATION)
  auto [wq_begin, wq_end] = champsim::get_span_p(std::cbegin(uplink.WQ), std::cend(uplink.WQ), on_write);
  stats.wq_moved = static_cast<std::size_t>(std::distance(wq_begin, wq_end));

#ifdef SWITCH_MULTI_TENANT_DEBUG
  for (auto it = std::cbegin(uplink.WQ); it != std::cend(uplink.WQ); ++it) {
    if (is_noncoh(it->address))
      ++input_n;
    else
      ++input_c;
  }
  for (auto it = wq_begin; it != wq_end; ++it) {
    if (is_noncoh(it->address))
      ++moved_n;
    else
      ++moved_c;

    log_sent_packet(*it, "WQ");
  }
#endif

  uplink.WQ.erase(wq_begin, wq_end);

#ifdef SWITCH_MULTI_TENANT_DEBUG
  if (ingress_cn_debug_budget > 0 && (input_n + input_c) > 0) {
    const bool stall = (rq_before > stats.rq_moved) || (pq_before > stats.pq_moved) || (wq_before > stats.wq_moved);
    --ingress_cn_debug_budget;
    // fmt::print("[SWITCH-INGRESS-CN] gcyc={} port={} in(C/N)={}/{} moved(C/N)={}/{} RQ {}/{} PQ {}/{} WQ {}/{}{}\n", global_sim_cycle,
    //            ingress_port, input_c, input_n, moved_c, moved_n, stats.rq_moved, rq_before, stats.pq_moved, pq_before, stats.wq_moved,
    //            wq_before, stall ? " STALL" : "");
  }
#endif
#else
  for (auto it = uplink.WQ.begin(); it != uplink.WQ.end();) {
    if (on_write(*it)) {
      it = uplink.WQ.erase(it);
      ++stats.wq_moved;
    } else {
      ++it;
    }
  }
#endif

  return stats;
}

void MEMORY_CONTROLLER::initiate_requests()
{
#if defined(FSCALE_DIRECTORY_EVALUATION)
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
#ifdef SWITCH_BOTTLENECK_DEBUG
  ensure_egress_q_layout();
#endif

#else
#if defined(CMS_FREEZE) || defined(CMS_PIFO)
  if (!warmup) {
    uint64_t blocked_now = 0;
    for (int c = 0; c < NUM_CPU; c++) {
      if (blocked_cpu[c] && global_sim_cycle >= unblock_cycle[c])
        blocked_cpu[c] = false;

      if (blocked_cpu[c] && global_sim_cycle < unblock_cycle[c])
        ++blocked_now;
    }

    g_cms_blocked_cpu_cycles += blocked_now;
    g_cms_blocked_cpu_max = std::max(g_cms_blocked_cpu_max, blocked_now);

    if (global_sim_cycle - last_control_cycle >= CONTROL_INTERVAL) {
      last_control_cycle = global_sim_cycle;
      ++g_cms_control_events;

      uint64_t best_port_pressure = 0;
      int hot_egress = 0;

      for (int e = 0; e < NUM_EGRESS; e++) {
        uint64_t pressure = 0;
        for (int c = 0; c < NUM_CPU; c++)
          pressure += full_cms.estimate(make_key(c, e));

        if (pressure > best_port_pressure) {
          best_port_pressure = pressure;
          hot_egress = e;
        }
      }

      uint64_t best_score = 0;
      int victim_cpu = -1;

      for (int c = 0; c < NUM_CPU; c++) {
#ifdef CMS_PIFO
        if (is_target_app_cpu(c))
          continue;
#endif

        const uint64_t score = cms_congestion_score(c, hot_egress);

        if (score > best_score) {
          best_score = score;
          victim_cpu = c;
        }
      }

      const bool score_ok = (best_score >= static_cast<uint64_t>(CMS_BLOCK_MIN_SCORE));
      const bool pressure_ok = CMS_BLOCK_REQUIRE_FULL_PRESSURE ? (best_port_pressure > 0) : true;

      if (victim_cpu >= 0 && score_ok && pressure_ok) {
        blocked_cpu[victim_cpu] = true;
        unblock_cycle[victim_cpu] = global_sim_cycle + HOLD_TIME;
        ++g_cms_block_assignments;
      }

      g_cms_last_hot_egress = hot_egress;
      g_cms_last_victim_cpu = victim_cpu;
      g_cms_last_pressure = best_port_pressure;
      g_cms_last_victim_score = best_score;

      fmt::print("[CMS] hot_egress={} victim_cpu={} pressure={}\n", hot_egress, victim_cpu, best_port_pressure);

      attempt_cms.clear();
      full_cms.clear();
    }
  }
#endif

#ifdef SWITCH_BOTTLENECK_DEBUG
  ensure_egress_q_layout();
#endif

#endif
  // Three-stage flow per packet: ingress -> routing -> egress.
  auto ingress = [](champsim::channel* ul, const switch_accept_fn& on_read_like, const switch_accept_fn& on_write, int ingress_port) {
    return switch_ingress_drain(*ul, on_read_like, on_write, ingress_port);
  };

#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
  std::vector<std::size_t> port_order(queues.size());
  std::iota(port_order.begin(), port_order.end(), 0);

#ifdef CMS_PIFO
  if (!warmup) {
    std::stable_sort(port_order.begin(), port_order.end(), [](std::size_t a, std::size_t b) {
      const uint64_t rank_a = get_rank(static_cast<int>(a), a);
      const uint64_t rank_b = get_rank(static_cast<int>(b), b);
      if (rank_a != rank_b)
        return rank_a < rank_b;
      return a < b;
    });
  }
#endif

#endif
  //사실 여기부터 egress임.
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
  for (std::size_t port = 0; port < queues.size(); ++port) {
#else
  for (const auto port : port_order) {
#if defined(CMS_FREEZE) || defined(CMS_PIFO)
    const int cpu_id = static_cast<int>(port);
    if (!warmup && cpu_id >= 0 && cpu_id < NUM_CPU && blocked_cpu[cpu_id] && global_sim_cycle >= unblock_cycle[cpu_id])
      blocked_cpu[cpu_id] = false;
#endif

#ifdef CMS_FREEZE
    if (!warmup && cpu_id >= 0 && cpu_id < NUM_CPU && blocked_cpu[cpu_id] && global_sim_cycle < unblock_cycle[cpu_id])
    {
      ++g_cms_freeze_skip_count;
      continue;
    }
#endif

#endif
    auto ul = queues[port];

#if defined(FSCALE_DIRECTORY_EVALUATION)
        auto routing = [this](const auto& pkt) { return this->dram_get_channel(pkt.address); };
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
    auto routing = [this](const auto& pkt) { return this->dram_get_channel(pkt.address); };
#else
    auto routing = [this](const auto& pkt) { return this->dram_get_channel(pkt.address, pkt.cpu); };
#endif

    ingress(
        ul,
#if defined(FSCALE_DIRECTORY_EVALUATION)
        [this, ul, &routing](const auto& pkt) { return this->add_rq(pkt, ul, routing(pkt)); },
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
        [this, ul, &routing](const auto& pkt) {
          const auto channel_id = routing(pkt);

#ifdef SWITCH_BOTTLENECK_DEBUG
          if (!warmup) {
            auto& egress_q = g_switch_egress_q_per_gfd[channel_id];
            if (egress_q.size() < SWITCH_EGRESS_QUEUE_SIZE) {
              const uint64_t ready_cycle = global_sim_cycle + SWITCH_EGRESS_LINK_LATENCY;
              egress_q.push_back({pkt, ul, channel_id, global_sim_cycle, ready_cycle, 0});
              ++g_switch_egress_enqueue_ok;
              return true;
            } else {
              ++g_switch_egress_enqueue_full;
              ++g_switch_egress_port_full_count[channel_id];
              return false;
            }
          }

          return this->add_rq(pkt, ul, channel_id);
#else
          return this->add_rq(pkt, ul, channel_id);
#endif
        },
#else
        [this, ul, &routing](const auto& pkt) {
          const auto channel_id = routing(pkt);

#ifdef SWITCH_BOTTLENECK_DEBUG
          if (!warmup) {
            auto& host_q = g_switch_host_q_per_gfd[channel_id];
            host_q.push_back({pkt, ul, channel_id, global_sim_cycle, global_sim_cycle, 0});
            ++g_switch_host_enqueue_ok;
            return true;
          }

          return this->add_rq(pkt, ul, channel_id);
#else
          return this->add_rq(pkt, ul, channel_id);
#endif
        },
#endif
        [this, &routing](const auto& pkt) { return this->add_wq(pkt, routing(pkt)); },
        static_cast<int>(port));
  }
#if defined(FSCALE_DIRECTORY_EVALUATION)
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)

#ifdef SWITCH_BOTTLENECK_DEBUG
  if (!warmup) {
  // Egress model: front entry becomes eligible after fixed link latency and then moves to RQ.
  for (uint32_t gfd = 0; gfd < DRAM_CHANNELS; ++gfd) {
    auto& egress_q = g_switch_egress_q_per_gfd[gfd];
    if (egress_q.empty())
      continue;

    auto& entry = egress_q.front();

    if (global_sim_cycle < entry.ready_cycle) {
      continue;
    }

    if (!this->add_rq(entry.pkt, entry.uplink, entry.channel_id)) {
      ++g_switch_egress_stall_rq_full;
      continue;
    }

    ++g_switch_egress_dequeue_ok;
    g_switch_egress_wait_cycles += (global_sim_cycle >= entry.enqueue_cycle) ? (global_sim_cycle - entry.enqueue_cycle) : 0;
    egress_q.pop_front();
  }

  static uint64_t last_debug_cycle = 0;
  if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
    last_debug_cycle = global_sim_cycle;

    fmt::print("=====[SWITCH_DEBUG] Per-Channel Status (Cycle: {}): =====\n", global_sim_cycle);

    const auto total_occ = egress_q_total_occupancy();
    const auto total_cap = egress_q_total_capacity();
    const auto egress_occ = (total_cap == 0) ? 0.0 : (static_cast<double>(total_occ) / static_cast<double>(total_cap));
    std::array<uint64_t, NUM_CPUS> queued_by_cpu{};
    for (const auto& q : g_switch_egress_q_per_gfd) {
      for (const auto& entry : q) {
        if (entry.pkt.cpu < NUM_CPUS)
          ++queued_by_cpu[entry.pkt.cpu];
      }
    }

    fmt::print("  EGRESS_Q(total_downstream_ports={}): occ={}/{} ({:.2f}%) enq_ok={} enq_full={} deq_ok={} stall_dir_full={} stall_rq_full={} avg_wait={:.2f} cyc\n",
               DRAM_CHANNELS, total_occ, total_cap, egress_occ * 100.0, g_switch_egress_enqueue_ok, g_switch_egress_enqueue_full,
               g_switch_egress_dequeue_ok, g_switch_egress_stall_dir_full, g_switch_egress_stall_rq_full,
               (g_switch_egress_dequeue_ok > 0) ? (static_cast<double>(g_switch_egress_wait_cycles) / static_cast<double>(g_switch_egress_dequeue_ok)) : 0.0);
    fmt::print("  EGRESS_Q: dir_stall_max_rounds={} forced_after_stall={} dir_full_broadcast_penalty={} (+{} cyc)\n", SWITCH_EGRESS_DIR_STALL_MAX_ROUNDS,
               g_switch_egress_force_after_dir_stall, g_switch_egress_global_penalty_broadcast, SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY);
    fmt::print("  EGRESS_Q: gfd_cap={} gfd_full_events={} gfd_full_penalty={} cyc\n", SWITCH_EGRESS_QUEUE_SIZE, g_switch_egress_gfd_full_events,
           SWITCH_EGRESS_Q_FULL_ROUND_TRIP_PENALTY);

    fmt::print("  EGRESS_Q CPU Share:");
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      const double share = (total_occ == 0) ? 0.0 : (100.0 * static_cast<double>(queued_by_cpu[cpu]) / static_cast<double>(total_occ));
      fmt::print(" cpu{}={:.1f}%({})", cpu, share, queued_by_cpu[cpu]);
    }
    fmt::print("\n");

    for (uint32_t gfd = 0; gfd < DRAM_CHANNELS; ++gfd) {
      std::array<uint64_t, NUM_CPUS> port_cpu_share{};
      const auto& q = g_switch_egress_q_per_gfd[gfd];
      for (const auto& entry : q) {
        if (entry.pkt.cpu < NUM_CPUS)
          ++port_cpu_share[entry.pkt.cpu];
      }

      const auto port_occ = q.size();
      const auto port_occ_pct = 100.0 * static_cast<double>(port_occ) / static_cast<double>(SWITCH_EGRESS_QUEUE_SIZE);
      const auto dir_entries = channel_tables[gfd].size();
      const bool dir_full = (dir_entries >= TABLE_ENTRY_COUNT);
      if (dir_full)
        ++g_dbg_dir_full_streak[gfd];
      else
        g_dbg_dir_full_streak[gfd] = 0;

      fmt::print("  EGRESS_Q DOWNSTREAM_PORT {}: occ={}/{} ({:.2f}%) dir_entries={} dir_full={} full_streak={} full_count={}\n", gfd, port_occ,
             SWITCH_EGRESS_QUEUE_SIZE, port_occ_pct, dir_entries, dir_full ? 1 : 0, g_dbg_dir_full_streak[gfd],
             g_switch_egress_port_full_count[gfd]);

      // fmt::print("    CPU Share:");
      // for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      //   const double share = (port_occ == 0) ? 0.0 : (100.0 * static_cast<double>(port_cpu_share[cpu]) / static_cast<double>(port_occ));
      //   fmt::print(" cpu{}={:.1f}%({})", cpu, share, port_cpu_share[cpu]);
      // }
      // fmt::print("\n");
    }

    fmt::print(" Total DRAM Accesses: {}\n", total_dram_access);
    fmt::print("=============================================\n");
  }
  }
#endif
#else

#ifdef SWITCH_BOTTLENECK_DEBUG
  if (!warmup) {
  // Host-side PIFO queue: requests are routed into a per-egress host queue
  // first, then scheduled into the finite egress queue by CMS-derived rank.
  for (uint32_t gfd = 0; gfd < DRAM_CHANNELS; ++gfd) {
    auto& host_q = g_switch_host_q_per_gfd[gfd];
    if (host_q.empty())
      continue;

#if HOSTQ_BG_TOKEN_BUCKET
    refill_host_bg_tokens(gfd);
#endif

    auto host_it = select_host_entry_for_egress(host_q, gfd);
    if (host_it == host_q.end())
#if HOSTQ_BG_TOKEN_BUCKET
    {
      ++g_switch_host_bg_token_defer;
      continue;
    }
#else
      continue;
#endif

    auto& entry = *host_it;
    auto& egress_q = g_switch_egress_q_per_gfd[gfd];
    ++g_switch_host_schedule_attempt;
    ++g_switch_egress_route_attempt_by_port[gfd];
    if (entry.pkt.cpu < NUM_CPUS) {
      ++g_switch_egress_route_attempt_by_cpu[entry.pkt.cpu];
      ++g_switch_egress_route_attempt_by_port_cpu[gfd][entry.pkt.cpu];
      if (is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
        ++g_switch_egress_target_route_attempt_by_port[gfd];
    }

#if defined(CMS_FREEZE) || defined(CMS_PIFO)
    if (entry.pkt.cpu < static_cast<uint32_t>(NUM_CPU) && gfd < static_cast<uint32_t>(NUM_EGRESS))
      attempt_cms.update(make_key(static_cast<int>(entry.pkt.cpu), static_cast<int>(gfd)));
#endif

    if (egress_q.size() < SWITCH_EGRESS_QUEUE_SIZE) {
#ifdef CMS_PIFO
      if (host_it != host_q.begin()) {
        if (entry.pkt.cpu < NUM_CPUS && is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
          ++g_switch_host_pifo_target_first;
        const auto& front_entry = host_q.front();
        if (front_entry.pkt.cpu < static_cast<uint32_t>(NUM_CPU) && !is_target_app_cpu(static_cast<int>(front_entry.pkt.cpu)) &&
            blocked_cpu[front_entry.pkt.cpu] && global_sim_cycle < unblock_cycle[front_entry.pkt.cpu])
          ++g_switch_host_pifo_blocked_bg_defer;
      }
#endif
      const uint64_t host_wait_cycles = (global_sim_cycle >= entry.enqueue_cycle) ? (global_sim_cycle - entry.enqueue_cycle) : 0;
      g_switch_host_wait_cycles += host_wait_cycles;
      const uint64_t ready_cycle = global_sim_cycle + SWITCH_EGRESS_LINK_LATENCY;
      egress_q.push_back({entry.pkt, entry.uplink, entry.channel_id, global_sim_cycle, ready_cycle, 0});
#if HOSTQ_BG_TOKEN_BUCKET
      consume_host_bg_token(entry, gfd);
#endif
      ++g_switch_host_schedule_ok;
      ++g_switch_egress_enqueue_ok;
      ++g_switch_egress_enqueue_ok_by_port[gfd];
      if (entry.pkt.cpu < NUM_CPUS) {
        ++g_switch_egress_enqueue_ok_by_cpu[entry.pkt.cpu];
        ++g_switch_egress_enqueue_ok_by_port_cpu[gfd][entry.pkt.cpu];
        if (is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
          ++g_switch_egress_target_enqueue_ok_by_port[gfd];
      }
      host_q.erase(host_it);
    } else {
      ++g_switch_egress_enqueue_full;
      ++g_switch_egress_port_full_count[gfd];
      if (entry.pkt.cpu < NUM_CPUS) {
        ++g_switch_egress_enqueue_full_by_cpu[entry.pkt.cpu];
        ++g_switch_egress_enqueue_full_by_port_cpu[gfd][entry.pkt.cpu];
        if (is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
          ++g_switch_egress_target_enqueue_full_by_port[gfd];
      }

#if defined(CMS_FREEZE) || defined(CMS_PIFO)
      if (entry.pkt.cpu < static_cast<uint32_t>(NUM_CPU) && gfd < static_cast<uint32_t>(NUM_EGRESS))
        full_cms.update(make_key(static_cast<int>(entry.pkt.cpu), static_cast<int>(gfd)));
#endif
    }
  }

  // Egress model: front entry becomes eligible after fixed link latency and then moves to RQ.
  for (uint32_t gfd = 0; gfd < DRAM_CHANNELS; ++gfd) {
    auto& egress_q = g_switch_egress_q_per_gfd[gfd];
    if (egress_q.empty())
      continue;

    // Enforce per-port service interval: at most one dequeue every
    // SWITCH_EGRESS_SERVICE_INTERVAL cycles to model finite link bandwidth.
    if (global_sim_cycle < g_switch_egress_last_service_cycle[gfd] + SWITCH_EGRESS_SERVICE_INTERVAL)
      continue;

    auto entry_it = select_egress_entry_for_rq(egress_q);
    if (entry_it == egress_q.end())
      continue;

    auto& entry = *entry_it;
    if (global_sim_cycle < entry.ready_cycle) {
      continue;
    }

#ifdef CMS_PIFO
    if (entry_it != egress_q.begin()) {
      if (entry.pkt.cpu < NUM_CPUS && is_target_app_cpu(static_cast<int>(entry.pkt.cpu)))
        ++g_switch_egress_pifo_target_first;
      for (auto it = egress_q.begin(); it != entry_it; ++it) {
        if (it->pkt.cpu < static_cast<uint32_t>(NUM_CPU) && !is_target_app_cpu(static_cast<int>(it->pkt.cpu)) &&
            blocked_cpu[it->pkt.cpu] && global_sim_cycle < unblock_cycle[it->pkt.cpu])
          ++g_switch_egress_pifo_blocked_bg_defer;
      }
    }
#endif

#ifdef CMS_PIFO
    if (CMS_BLOCKED_BG_DIR_PRESSURE_PENALTY > 0 && is_blocked_background_entry(entry) && entry.channel_id < DRAM_CHANNELS &&
        channel_tables[entry.channel_id].size() >= TABLE_ENTRY_COUNT) {
      const auto base = std::max(entry.ready_cycle, global_sim_cycle);
      entry.ready_cycle = base + CMS_BLOCKED_BG_DIR_PRESSURE_PENALTY;
      ++g_switch_egress_stall_dir_full;
      g_switch_egress_last_service_cycle[gfd] = global_sim_cycle;
      continue;
    }
#endif

    if (!this->add_rq(entry.pkt, entry.uplink, entry.channel_id)) {
      ++g_switch_egress_stall_rq_full;
#ifdef CMS_PIFO
      if (CMS_BLOCKED_BG_RQ_RETRY_PENALTY > 0 && is_blocked_background_entry(entry)) {
        const auto base = std::max(entry.ready_cycle, global_sim_cycle);
        entry.ready_cycle = base + CMS_BLOCKED_BG_RQ_RETRY_PENALTY;
      }
#endif
      // Even if DRAM RQ is full, we still consumed link service opportunity.
      g_switch_egress_last_service_cycle[gfd] = global_sim_cycle;
      continue;
    }

    ++g_switch_egress_dequeue_ok;
    g_switch_egress_last_service_cycle[gfd] = global_sim_cycle;
    const uint64_t wait_cycles = (global_sim_cycle >= entry.enqueue_cycle) ? (global_sim_cycle - entry.enqueue_cycle) : 0;
    g_switch_egress_wait_cycles += wait_cycles;
    if (entry.pkt.cpu < NUM_CPUS && is_target_app_cpu(static_cast<int>(entry.pkt.cpu))) {
      ++g_switch_egress_target_dequeue_ok;
      g_switch_egress_target_wait_cycles += wait_cycles;
    }
    ++g_switch_egress_dequeue_ok_by_port[gfd];
    g_switch_egress_wait_cycles_by_port[gfd] += wait_cycles;
    egress_q.erase(entry_it);
  }

  static uint64_t last_debug_cycle = 0;
  if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
    last_debug_cycle = global_sim_cycle;

    fmt::print("=====[SWITCH_DEBUG] Per-Channel Status (Cycle: {}): =====\n", global_sim_cycle);

    const auto total_occ = egress_q_total_occupancy();
    const auto total_cap = egress_q_total_capacity();
    const auto host_occ = host_q_total_occupancy();
    const auto egress_occ = (total_cap == 0) ? 0.0 : (static_cast<double>(total_occ) / static_cast<double>(total_cap));
    const double host_avg_wait = (g_switch_host_schedule_ok > 0)
                               ? (static_cast<double>(g_switch_host_wait_cycles) / static_cast<double>(g_switch_host_schedule_ok))
                               : 0.0;
    const double egress_avg_wait = (g_switch_egress_dequeue_ok > 0)
                                 ? (static_cast<double>(g_switch_egress_wait_cycles) / static_cast<double>(g_switch_egress_dequeue_ok))
                                 : 0.0;
    const double target_egress_avg_wait = (g_switch_egress_target_dequeue_ok > 0)
                                        ? (static_cast<double>(g_switch_egress_target_wait_cycles) /
                                           static_cast<double>(g_switch_egress_target_dequeue_ok))
                                        : 0.0;
    std::array<uint64_t, NUM_CPUS> queued_by_cpu{};
    for (const auto& q : g_switch_egress_q_per_gfd) {
      for (const auto& entry : q) {
        if (entry.pkt.cpu < NUM_CPUS)
          ++queued_by_cpu[entry.pkt.cpu];
      }
    }

    std::array<double, NUM_CPUS> ipc_by_cpu{};
    long double sum_ipc = 0.0L;
    long double sum_ipc_sq = 0.0L;
    long double inv_ipc_sum = 0.0L;
    uint32_t nonzero_ipc_cpu = 0;
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      const uint64_t instr = (cpu < g_cpu_instr_count.size()) ? g_cpu_instr_count[cpu] : 0;
      const double ipc = (global_sim_cycle > 0) ? (static_cast<double>(instr) / static_cast<double>(global_sim_cycle)) : 0.0;
      ipc_by_cpu[cpu] = ipc;
      sum_ipc += ipc;
      sum_ipc_sq += static_cast<long double>(ipc) * static_cast<long double>(ipc);
      if (ipc > 0.0) {
        inv_ipc_sum += (1.0L / static_cast<long double>(ipc));
        ++nonzero_ipc_cpu;
      }
    }
    const double avg_ipc = static_cast<double>(sum_ipc / static_cast<long double>(NUM_CPUS));
    const double jain_fairness = (sum_ipc_sq > 0.0L)
                               ? static_cast<double>((sum_ipc * sum_ipc) / (static_cast<long double>(NUM_CPUS) * sum_ipc_sq))
                               : 0.0;
    const double harmonic_ipc = (inv_ipc_sum > 0.0L && nonzero_ipc_cpu > 0)
                              ? static_cast<double>(static_cast<long double>(nonzero_ipc_cpu) / inv_ipc_sum)
                              : 0.0;
    long double target_ipc_sum = 0.0L;
    uint64_t target_cpu_count = 0;
    uint64_t target_route_attempt = 0;
    uint64_t target_enqueue_ok = 0;
    uint64_t target_enqueue_full = 0;
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      if (!is_target_app_cpu(static_cast<int>(cpu)))
        continue;
      target_ipc_sum += ipc_by_cpu[cpu];
      ++target_cpu_count;
      target_route_attempt += g_switch_egress_route_attempt_by_cpu[cpu];
      target_enqueue_ok += g_switch_egress_enqueue_ok_by_cpu[cpu];
      target_enqueue_full += g_switch_egress_enqueue_full_by_cpu[cpu];
    }
    const double target_set_ipc = (target_cpu_count == 0) ? 0.0 : static_cast<double>(target_ipc_sum / target_cpu_count);

    fmt::print("  EGRESS_Q(total_downstream_ports={}): occ={}/{} ({:.2f}%) enq_ok={} enq_full={} deq_ok={} stall_dir_full={} stall_rq_full={} avg_wait={:.2f} cyc target_deq_ok={} target_avg_wait={:.2f} cyc\n",
               DRAM_CHANNELS, total_occ, total_cap, egress_occ * 100.0, g_switch_egress_enqueue_ok, g_switch_egress_enqueue_full,
               g_switch_egress_dequeue_ok, g_switch_egress_stall_dir_full, g_switch_egress_stall_rq_full, egress_avg_wait,
               g_switch_egress_target_dequeue_ok, target_egress_avg_wait);
    fmt::print("  HOST_Q(total_downstream_ports={}): occ={} enq_ok={} sched_attempt={} sched_ok={} avg_wait={:.2f} cyc",
               DRAM_CHANNELS, host_occ, g_switch_host_enqueue_ok, g_switch_host_schedule_attempt, g_switch_host_schedule_ok, host_avg_wait);
#if HOSTQ_BG_TOKEN_BUCKET
    fmt::print(" bg_token_rate={}/{} bg_token_cap_req={} bg_token_consume={} bg_token_defer={}", HOSTQ_BG_TOKEN_NUM, HOSTQ_BG_TOKEN_DEN,
               HOSTQ_BG_TOKEN_BUCKET_CAP_REQ, g_switch_host_bg_token_consume, g_switch_host_bg_token_defer);
#endif
#ifdef CMS_PIFO
    fmt::print(" pifo_target_first={} pifo_blocked_bg_defer={} egress_pifo_target_first={} egress_pifo_blocked_bg_defer={}",
               g_switch_host_pifo_target_first, g_switch_host_pifo_blocked_bg_defer, g_switch_egress_pifo_target_first,
               g_switch_egress_pifo_blocked_bg_defer);
#endif
    fmt::print("\n");
    fmt::print("  EGRESS_Q: dir_stall_max_rounds={} forced_after_stall={} dir_full_broadcast_penalty={} (+{} cyc)\n", SWITCH_EGRESS_DIR_STALL_MAX_ROUNDS,
               g_switch_egress_force_after_dir_stall, g_switch_egress_global_penalty_broadcast, SWITCH_EGRESS_DIR_FULL_ROUND_TRIP_PENALTY);
    fmt::print("  EGRESS_Q: gfd_cap={} gfd_full_events={} gfd_full_penalty={} cyc\n", SWITCH_EGRESS_QUEUE_SIZE, g_switch_egress_gfd_full_events,
           SWITCH_EGRESS_Q_FULL_ROUND_TRIP_PENALTY);

    const double target_fail_rate = (target_route_attempt == 0)
                                  ? 0.0
                                  : (100.0 * static_cast<double>(target_enqueue_full) / static_cast<double>(target_route_attempt));
    const double target_success_rate = 100.0 - target_fail_rate;
    fmt::print("  TARGET_SET_IPC: cpus=target avg_ipc={:.4f}\n", target_set_ipc);
    fmt::print("  SYSTEM_METRIC: sum_ipc={:.4f} avg_ipc={:.4f} harmonic_ipc={:.4f} jain_fairness={:.4f}\n", static_cast<double>(sum_ipc),
               avg_ipc, harmonic_ipc, jain_fairness);
    fmt::print("  TARGET_SET_ROUTING: cpus=target attempts={} enq_ok={} enq_full={} success_rate={:.2f}% fail_rate={:.2f}%\n",
               target_route_attempt, target_enqueue_ok, target_enqueue_full, target_success_rate, target_fail_rate);

    fmt::print("  PER_CPU_IPC:");
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu)
      fmt::print(" cpu{}={:.4f}", cpu, ipc_by_cpu[cpu]);
    fmt::print("\n");

    fmt::print("  EGRESS_Q CPU Share:");
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      const double share = (total_occ == 0) ? 0.0 : (100.0 * static_cast<double>(queued_by_cpu[cpu]) / static_cast<double>(total_occ));
      fmt::print(" cpu{}={:.1f}%({})", cpu, share, queued_by_cpu[cpu]);
    }
    fmt::print("\n");

    uint32_t hotspot_port = 0;
    double hotspot_fail_rate = -1.0;

    std::string egress_port_lines;
    std::string target_port_lines;
    std::string per_cpu_port_lines;

    for (uint32_t gfd = 0; gfd < DRAM_CHANNELS; ++gfd) {
      std::array<uint64_t, NUM_CPUS> port_cpu_share{};
      const auto& q = g_switch_egress_q_per_gfd[gfd];
      for (const auto& entry : q) {
        if (entry.pkt.cpu < NUM_CPUS)
          ++port_cpu_share[entry.pkt.cpu];
      }

      const auto port_occ = q.size();
      const auto port_occ_pct = 100.0 * static_cast<double>(port_occ) / static_cast<double>(SWITCH_EGRESS_QUEUE_SIZE);
      const auto dir_entries = channel_tables[gfd].size();
      const bool dir_full = (dir_entries >= TABLE_ENTRY_COUNT);
      if (dir_full)
        ++g_dbg_dir_full_streak[gfd];
      else
        g_dbg_dir_full_streak[gfd] = 0;

      const uint64_t port_attempt = g_switch_egress_route_attempt_by_port[gfd];
      const uint64_t port_ok = g_switch_egress_enqueue_ok_by_port[gfd];
      const uint64_t port_full = g_switch_egress_port_full_count[gfd];
      const double port_fail_rate = (port_attempt == 0)
                                  ? 0.0
                                  : (100.0 * static_cast<double>(port_full) / static_cast<double>(port_attempt));
      const double port_success_rate = (port_attempt == 0)
                                     ? 0.0
                                     : (100.0 * static_cast<double>(port_ok) / static_cast<double>(port_attempt));
      const double port_avg_wait = (g_switch_egress_dequeue_ok_by_port[gfd] == 0)
                                 ? 0.0
                                 : (static_cast<double>(g_switch_egress_wait_cycles_by_port[gfd]) /
                                    static_cast<double>(g_switch_egress_dequeue_ok_by_port[gfd]));
      if (port_fail_rate > hotspot_fail_rate) {
        hotspot_fail_rate = port_fail_rate;
        hotspot_port = gfd;
      }

      egress_port_lines += fmt::format(
          "  EGRESS_Q DOWNSTREAM_PORT {}: full_count={} route_attempt={} enq_ok={} success_rate={:.2f}% fail_rate={:.2f}% avg_wait={:.2f} cyc\n",
          gfd, g_switch_egress_port_full_count[gfd], port_attempt, port_ok, port_success_rate, port_fail_rate, port_avg_wait);

      uint64_t target_occ = 0;
      for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
        if (is_target_app_cpu(static_cast<int>(cpu)))
          target_occ += port_cpu_share[cpu];
      }
      const double target_occ_pct = (port_occ == 0)
                                  ? 0.0
                                  : (100.0 * static_cast<double>(target_occ) / static_cast<double>(port_occ));
      const uint64_t target_port_attempt = g_switch_egress_target_route_attempt_by_port[gfd];
      const uint64_t target_port_ok = g_switch_egress_target_enqueue_ok_by_port[gfd];
      const uint64_t target_port_full = g_switch_egress_target_enqueue_full_by_port[gfd];
      const double target_port_fail_rate = (target_port_attempt == 0)
                                         ? 0.0
                                         : (100.0 * static_cast<double>(target_port_full) / static_cast<double>(target_port_attempt));
      const double target_port_success_rate = 100.0 - target_port_fail_rate;
        target_port_lines += fmt::format(
          "  TARGET_SET_METRIC DOWNSTREAM_PORT {}: cpus=target occ={:.1f}%({}/{}) route_attempt={} enq_ok={} enq_full={} success_rate={:.2f}% fail_rate={:.2f}%\n",
          gfd, target_occ_pct, target_occ, port_occ, target_port_attempt, target_port_ok,
          target_port_full, target_port_success_rate, target_port_fail_rate);

      per_cpu_port_lines += fmt::format("  PER_CPU_METRIC DOWNSTREAM_PORT {}:", gfd);
      for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
        const uint64_t cpu_attempt = g_switch_egress_route_attempt_by_port_cpu[gfd][cpu];
        const uint64_t cpu_ok = g_switch_egress_enqueue_ok_by_port_cpu[gfd][cpu];
        const uint64_t cpu_full = g_switch_egress_enqueue_full_by_port_cpu[gfd][cpu];
        const char* fail_state = (cpu_full > 0) ? "FULL_FAIL" : "OK_ONLY";
        per_cpu_port_lines += fmt::format(" cpu{}(att={},ok={},full={},state={})", cpu, cpu_attempt, cpu_ok, cpu_full, fail_state);
      }
      per_cpu_port_lines += "\n";

      // fmt::print("    CPU Share:");
      // for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      //   const double share = (port_occ == 0) ? 0.0 : (100.0 * static_cast<double>(port_cpu_share[cpu]) / static_cast<double>(port_occ));
      //   fmt::print(" cpu{}={:.1f}%({})", cpu, share, port_cpu_share[cpu]);
      // }
      // fmt::print("\n");
    }

    fmt::print("  EGRESS_Q PER_PORT:\n");
    fmt::print("{}", egress_port_lines);
    fmt::print("  TARGET_SET_METRIC PER_PORT:\n");
    fmt::print("{}", target_port_lines);
    fmt::print("  PER_CPU_METRIC PER_PORT:\n");
    fmt::print("{}", per_cpu_port_lines);

#if defined(CMS_FREEZE) || defined(CMS_PIFO)
    uint64_t blocked_now = 0;
    std::string blocked_cpu_list;
    for (int c = 0; c < NUM_CPU; ++c) {
      if (blocked_cpu[c] && global_sim_cycle < unblock_cycle[c]) {
        ++blocked_now;
        blocked_cpu_list += fmt::format(" cpu{}(until={})", c, unblock_cycle[c]);
      }
    }
#ifdef CMS_PIFO
    fmt::print("  CMS_MODE: CMS_PIFO (host/egress-queue PIFO, blocked background skip)\n");
#elif defined(CMS_FREEZE)
    fmt::print("  CMS_MODE: CMS_FREEZE (hard-throttle)\n");
#endif
    fmt::print("  CMS_MONITOR: controls={} block_assignments={} blocked_now={} blocked_cpu_cycles={} blocked_cpu_max={} target_victim_bypass={} last_hot_egress={} last_victim_cpu={} last_pressure={} last_score={} freeze_skips={}\n",
               g_cms_control_events, g_cms_block_assignments, blocked_now, g_cms_blocked_cpu_cycles, g_cms_blocked_cpu_max,
           g_cms_target_victim_bypass,
           g_cms_last_hot_egress, g_cms_last_victim_cpu, g_cms_last_pressure, g_cms_last_victim_score, g_cms_freeze_skip_count);
    if (!blocked_cpu_list.empty())
      fmt::print("  CMS_BLOCKED_CPUS:{}\n", blocked_cpu_list);

    // CXL PIFO ingress window statistics per CPU.
    fmt::print("  CXL_PIFO_INGRESS_WINDOW_STATS (per CPU):\n");
    for (std::size_t cpu = 0; cpu < NUM_CPUS; ++cpu) {
      fmt::print("    cpu{}: win_seen_blocked={} win_seen_unblocked={} served_blocked={} served_unblocked={}\n",
                 cpu,
                 g_cxl_pifo_window_seen_blocked_by_cpu[cpu],
                 g_cxl_pifo_window_seen_unblocked_by_cpu[cpu],
                 g_cxl_pifo_served_blocked_by_cpu[cpu],
                 g_cxl_pifo_served_unblocked_by_cpu[cpu]);
    }
#endif

    fmt::print("  HOTSPOT_PORT: port={} fail_rate={:.2f}%\n", hotspot_port, hotspot_fail_rate);

    fmt::print(" Total DRAM Accesses: {}\n", total_dram_access);
    fmt::print("=============================================\n");
  }
  }
#endif
#endif
}

//This is switch Egress
bool MEMORY_CONTROLLER::add_rq(const request_type& packet, champsim::channel* ul, uint32_t channel_id)
{
  if (packet.address == 0) {
    fmt::print("[ERROR] `add_rq()` received packet with p_address_hook == 0x0! v_addr: {:#x}\n", packet.v_address);
  }

#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef SWITCH_MULTI_TENANT_PROFILE
  static std::array<uint64_t, DRAM_CHANNELS> rq_success_by_ch{};
  static std::array<uint64_t, DRAM_CHANNELS> rq_fail_by_ch{};
  static std::array<uint64_t, DRAM_CHANNELS> rq_n_success_by_ch{};
  static std::array<uint64_t, DRAM_CHANNELS> rq_n_fail_by_ch{};
  static std::array<uint64_t, DRAM_CHANNELS> rq_acc_success_by_ch{};
  static std::array<uint64_t, DRAM_CHANNELS> rq_n_acc_success_by_ch{};
  static std::array<double, DRAM_CHANNELS> rq_tp_mavg_by_ch{};
  static std::array<double, DRAM_CHANNELS> rq_n_tp_mavg_by_ch{};
  static std::array<bool, DRAM_CHANNELS> rq_tp_mavg_initialized{};
  static uint64_t rq_profile_start_gcyc = 0;
  static uint64_t rq_profile_global_start_gcyc = 0;
  static uint64_t rq_profile_last_print_gcyc = 0;
  if (rq_profile_start_gcyc == 0)
    rq_profile_start_gcyc = global_sim_cycle;
  if (rq_profile_global_start_gcyc == 0)
    rq_profile_global_start_gcyc = global_sim_cycle;
#else
  (void)ul;
#endif

#endif
  const uint32_t effective_channel_id = channel_id;
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else

#ifdef SWITCH_BOTTLENECK_DEBUG
  ++g_dbg_rq_attempt_total[effective_channel_id];
#endif
#endif

#ifdef OPERATION_INTENSITY_PROFILING_MODE
  if (!warmup && effective_channel_id == 0) {
    ch0_dir_stats.msg_H_to_S++;
  }
#endif

  auto& channel = channels[effective_channel_id];

  if (auto rq_it = std::find_if_not(std::begin(channel.RQ), std::end(channel.RQ), [](const auto& pkt) { return pkt.has_value(); });
      rq_it != std::end(channel.RQ)) {
    *rq_it = DRAM_CHANNEL::request_type{packet};
    rq_it->value().forward_checked = false;
    rq_it->value().event_cycle = current_cycle;

#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef SWITCH_MULTI_TENANT_PROFILE
    if (!warmup) {
      ++rq_success_by_ch[effective_channel_id];
      ++rq_acc_success_by_ch[effective_channel_id];
      if (is_noncoh(packet.address))
        ++rq_n_success_by_ch[effective_channel_id];
      if (is_noncoh(packet.address))
        ++rq_n_acc_success_by_ch[effective_channel_id];

      if (global_sim_cycle >= rq_profile_last_print_gcyc + DEBUG_PRINT_INTERVAL) {
        rq_profile_last_print_gcyc = global_sim_cycle;
        const uint64_t observed_cycles_sampling = (global_sim_cycle >= rq_profile_start_gcyc) ? (global_sim_cycle - rq_profile_start_gcyc + 1) : 1;
        const uint64_t observed_cycles_total =
            (global_sim_cycle >= rq_profile_global_start_gcyc) ? (global_sim_cycle - rq_profile_global_start_gcyc + 1) : 1;
        const double observed_sec_sampling = static_cast<double>(observed_cycles_sampling) / 3.6e9;
        const double observed_sec_total = static_cast<double>(observed_cycles_total) / 3.6e9;
        constexpr double mavg_alpha = 0.2;

        fmt::print("[SWITCH-PROFILE-RQ-THROUGHPUT] gcyc={} samp_cyc={} acc_cyc={} samp_sec={:.9f} acc_sec={:.9f}\n", global_sim_cycle,
                   observed_cycles_sampling, observed_cycles_total, observed_sec_sampling, observed_sec_total);
        for (int ch = 0; ch < DRAM_CHANNELS; ++ch) {
          const double tp_sampling = (observed_sec_sampling > 0.0) ? (static_cast<double>(rq_success_by_ch[ch]) / observed_sec_sampling) : 0.0;
          const double tp_accumulative = (observed_sec_total > 0.0) ? (static_cast<double>(rq_acc_success_by_ch[ch]) / observed_sec_total) : 0.0;
          const double tp_n_sampling = (observed_sec_sampling > 0.0) ? (static_cast<double>(rq_n_success_by_ch[ch]) / observed_sec_sampling) : 0.0;
          const double tp_n_accumulative = (observed_sec_total > 0.0) ? (static_cast<double>(rq_n_acc_success_by_ch[ch]) / observed_sec_total) : 0.0;

          if (!rq_tp_mavg_initialized[ch]) {
            rq_tp_mavg_by_ch[ch] = tp_sampling;
            rq_n_tp_mavg_by_ch[ch] = tp_n_sampling;
            rq_tp_mavg_initialized[ch] = true;
          } else {
            rq_tp_mavg_by_ch[ch] = (mavg_alpha * tp_sampling) + ((1.0 - mavg_alpha) * rq_tp_mavg_by_ch[ch]);
            rq_n_tp_mavg_by_ch[ch] = (mavg_alpha * tp_n_sampling) + ((1.0 - mavg_alpha) * rq_n_tp_mavg_by_ch[ch]);
          }

          const double dir_acc_occ_pct = (static_cast<std::size_t>(ch) < occupancy_vec.size()) ? occupancy_vec[ch] : 0.0;
          const uint64_t num_n = rq_n_acc_success_by_ch[ch];
          const uint64_t num_c = rq_acc_success_by_ch[ch] - num_n;
          const uint64_t dir_acc_cnt = access_count[ch];
          const uint64_t dir_miss_cnt = miss_count[ch];
          const bool dir_full = (channel_tables[ch].size() >= TABLE_ENTRY_COUNT);
          const uint64_t dir_full_acc_cnt = dir_full ? dir_acc_cnt : 0;

          fmt::print(
            "  ch={} tp_sps={:.3f} tp_aps={:.3f} tp_mas={:.3f} ntp_sps={:.3f} ntp_aps={:.3f} ntp_mas={:.3f} "
            "s={} f={} ns={} nf={} num_c={} num_n={} dir_occ_pct={:.2f} "
            "dir_full={} dir_acc_cnt={} dir_miss_cnt={} dir_full_acc_cnt={}\n",
              ch, tp_sampling, tp_accumulative, rq_tp_mavg_by_ch[ch], tp_n_sampling, tp_n_accumulative, rq_n_tp_mavg_by_ch[ch], rq_success_by_ch[ch],
              rq_fail_by_ch[ch], rq_n_success_by_ch[ch], rq_n_fail_by_ch[ch], num_c, num_n, dir_acc_occ_pct, dir_full ? 1 : 0, dir_acc_cnt,
              dir_miss_cnt, dir_full_acc_cnt);
        }

        // Keep throughput as per-debug-window metric, not cumulative.
        rq_success_by_ch.fill(0);
        rq_fail_by_ch.fill(0);
        rq_n_success_by_ch.fill(0);
        rq_n_fail_by_ch.fill(0);
        rq_profile_start_gcyc = global_sim_cycle + 1;
      }
    }
#endif

#endif
    if (packet.response_requested)
      rq_it->value().to_return = {&ul->returned};
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else

#ifdef SWITCH_BOTTLENECK_DEBUG
    ++g_dbg_rq_success_total[effective_channel_id];
#endif
#endif

    return true;
  }

#if defined(FSCALE_DIRECTORY_EVALUATION)
#ifdef SWITCH_MULTI_TENANT_PROFILE
  if (!warmup) {
    ++rq_fail_by_ch[effective_channel_id];
    if (is_noncoh(packet.address))
      ++rq_n_fail_by_ch[effective_channel_id];
  }
#endif
#else
#ifdef SWITCH_BOTTLENECK_DEBUG
  ++g_dbg_rq_fail_total[effective_channel_id];
#endif
#endif
#if defined(FSCALE_DIRECTORY_EVALUATION)
#else

  ++channel.sim_stats.RQ_FULL;
#endif

  return false;
}

//This is switch Egress
bool MEMORY_CONTROLLER::add_wq(const request_type& packet, uint32_t channel_id)
{
  const uint32_t effective_channel_id = channel_id;

#ifdef OPERATION_INTENSITY_PROFILING_MODE
  if (!warmup && effective_channel_id == 0) {
    ch0_dir_stats.msg_H_to_S++;
  }
#endif

  auto& channel = channels[effective_channel_id];

  // search for the empty index
  if (auto wq_it = std::find_if_not(std::begin(channel.WQ), std::end(channel.WQ), [](const auto& pkt) { return pkt.has_value(); });
      wq_it != std::end(channel.WQ)) {
    *wq_it = DRAM_CHANNEL::request_type{packet};
    wq_it->value().forward_checked = false;
    wq_it->value().event_cycle = current_cycle;

    return true;
  }

  ++channel.sim_stats.WQ_FULL;
  return false;
}


//This is Switch Routing Logic.
uint32_t MEMORY_CONTROLLER::dram_get_channel(uint64_t address)
{
#if defined(FSCALE_DIRECTORY_EVALUATION) || defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else
  return dram_get_channel(address, NUM_CPUS);
}

uint32_t MEMORY_CONTROLLER::dram_get_channel(uint64_t address, uint32_t cpu)
{
#endif
  uint32_t channel = get_dram_channel_id(address);
#if defined(FSCALE_DIRECTORY_EVALUATION)

#ifdef SWITCH_MULTI_TENANT_PROFILE
  const bool noncoh = is_noncoh(address);
#endif

#ifdef SWITCH_MULTI_TENANT_PROFILE
// #if DRAM_CHANNELS > 21
  // if (noncoh) {
  //   // N: ch2 twice, then ch1 once -> 2:1 split (ch2:ch1)
  //   const uint64_t idx = (n_rr++) % 3u;
  //   channel = (idx < 2u) ? 2u : 1u;
  // } else {
  //   // C: ch0 twice, then ch1 once -> 2:1 split (ch0:ch1)
  //   const uint64_t idx = (c_rr++) % 3u;
  //   channel = (idx < 2u) ? 0u : 1u;
  // }

  if (noncoh) {
    static uint64_t n_to_ch1_rr = 0;
    const uint64_t idx = (n_to_ch1_rr++) % 5u;
    // channel = (idx == 0u) ? 1u : 2u;
    channel = (idx == 0u) ? 1u : get_dram_channel_id(address);
  } else {
    static uint64_t c_to_ch1_rr = 0;
    const uint64_t idx = (c_to_ch1_rr++) % 5u;
    // channel = (idx == 0u) ? 1u : 0u;
    channel = (idx == 0u) ? 1u : get_dram_channel_id(address);
  }

  // if (noncoh) {
  //   channel = 2u;
  // } else {
  //       channel = 0u;

  // }


// #else
//   // Keep experiment runnable even when channel 21 does not exist.
//   static uint64_t c_rr = 0;
//   static uint64_t n_rr = 0;
//   if (noncoh) {
//     uint32_t n_major = (DRAM_CHANNELS > 2) ? 2u : ((DRAM_CHANNELS > 1) ? 1u : 0u);
//     uint32_t n_minor = (DRAM_CHANNELS > 1) ? 1u : 0u;
//     const uint64_t idx = (n_rr++) % 3u;
//     channel = (idx < 2u) ? n_major : n_minor;
//   } else {
//     uint32_t c0 = 0u;
//     uint32_t c1 = (DRAM_CHANNELS > 1) ? 1u : 0u;
//     const uint64_t idx = (c_rr++) % 3u;
//     channel = (idx < 2u) ? c0 : c1;
//   }
// #endif
#endif

#ifdef SWITCH_MULTI_TENANT_DEBUG
  static int routing_cn_debug_budget = 50000;
  if (routing_cn_debug_budget > 0) {
    --routing_cn_debug_budget;
    // fmt::print("[SWITCH-ROUTING-CN] gcyc={} addr={:#x} class={} -> ch={}\n", global_sim_cycle, address,
    //            noncoh ? "N" : "C", channel);
  }
#endif
#elif defined(FSCALE_SWITCH_CACHE_EVALUATION)
#else

  if (!warmup) {
    if (cpu < NUM_CPUS) {
      // fmt::print("[SWITCH_ROUTING_TRACE] cyc={} cpu={} addr={:#x} -> ch={}\n", global_sim_cycle, cpu, address, channel);
    } else {
      // fmt::print("[SWITCH_ROUTING_TRACE] cyc={} cpu=SYS(raw={}) addr={:#x} -> ch={}\n", global_sim_cycle, cpu, address, channel);
    }
  }
#endif

  // ✅ 접근 카운트 증가
  tracking_table[channel].access_count++;
  total_dram_access++; // ✅ 전체 DRAM 접근 수 증가
#if defined(FSCALE_DIRECTORY_EVALUATION)

  static uint64_t last_debug_cycle = 0;

  // ✅ 주기적으로 출력 (선택)
  if (global_sim_cycle >= last_debug_cycle + DEBUG_PRINT_INTERVAL) {
    last_debug_cycle = global_sim_cycle;

    fmt::print("=====[RECORD_TABLE] Access Counts per Channel (Cycle: {}): =====\n", global_sim_cycle);
    for (int i = 0; i < DRAM_CHANNELS; ++i)
      fmt::print("  GFD {}: {} accesses\n", i, tracking_table[i].access_count);
    fmt::print(" Total DRAM Accesses: {}\n", total_dram_access);
    fmt::print("=============================================\n");
  }
#endif

#ifdef OPERATION_INTENSITY_PROFILING_MODE
  static uint64_t last_debug_lookup_count = 0;
  if (ch0_dir_stats.lookup_count >= last_debug_lookup_count + 200) {
    last_debug_lookup_count = ch0_dir_stats.lookup_count;
    if (ch0_dir_stats.lookup_count > 0) {
      double avg_cycles_per_op = (double)ch0_dir_stats.cumulative_total_cycles / ch0_dir_stats.lookup_count;
      uint64_t stall_cycle = ch0_dir_stats.msg_D_to_S * ROUND_TRIP_PENALTY;
      fmt::print("[OI_LOOKUP_PROFILING CH0] Cycle {}: Lookups={} | Avg Cy/Op={:.2f} | Occupancy={:.1f}% | #msg_H_to_S: {} | #msg_S_to_D: {} | #msg_D_to_S: {} "
                 "| #msg_S_to_H: {} | stall_cycle: {}\n",
                 global_sim_cycle, ch0_dir_stats.lookup_count, avg_cycles_per_op, ch0_dir_stats.current_occupancy, ch0_dir_stats.msg_H_to_S,
                 ch0_dir_stats.msg_S_to_D, ch0_dir_stats.msg_D_to_S, ch0_dir_stats.msg_S_to_H, stall_cycle);
    }
  }
#endif

  return channel;
}
