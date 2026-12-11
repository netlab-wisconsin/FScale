#ifndef SWITCH_H
#define SWITCH_H

#include <functional>

#include "channel.h"

struct switch_ingress_stats {
  std::size_t rq_moved = 0;
  std::size_t pq_moved = 0;
  std::size_t wq_moved = 0;
};

using switch_accept_fn = std::function<bool(const champsim::channel::request_type&)>;

switch_ingress_stats switch_ingress_drain(champsim::channel& uplink, const switch_accept_fn& on_read_like, const switch_accept_fn& on_write,
                                          int ingress_port);

#endif