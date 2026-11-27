// SPDX-License-Identifier: Apache-2.0
#include <cstdint>
#include <stdexcept>
#include "split_read_responses.h"

namespace {

struct Beat {
  uint64_t tag;
  uint32_t data;
};

using Split = vortex::SplitReadResponses<Beat>;

void check_absent(Split& split, unsigned port) {
  if (split.offer(port))
    throw std::runtime_error("split response bypassed an incomplete line or a stalled beat");
}

Beat response(unsigned id) {
  return {(uint64_t{1} << 50) + 73 * id, 0xdead0000u + 3 * id};
}

void check_beat(Split& split, unsigned port, unsigned id) {
  auto* beat = split.offer(port);
  auto expected = response(id);
  if (!beat || beat->tag != expected.tag || beat->data != expected.data)
    throw std::runtime_error("split response lost its pin tag, data or beat position");
}

} // namespace

void test_split_read_responses() {
  Split split(32, 64, 2, 2);

  // Two reads of the same line; one pin has already accepted both upper beats.
  auto a1 = split.accept(0, 0x120, 1);
  auto b1 = split.accept(0, 0x120, 1);
  auto a0 = split.accept(0, 0x100, 0);
  auto b0 = split.accept(0, 0x100, 0);
  split.complete(b1, response(3));
  split.complete(b0, response(2));
  split.complete(a1, response(1));
  check_absent(split, 0);
  check_absent(split, 1);

  // Another line on this source can finish first. Pin backpressure holds the
  // offer even when a second source and the older line subsequently complete.
  auto c1 = split.accept(0, 0x1a0, 1);
  auto c0 = split.accept(0, 0x180, 0);
  split.complete(c1, response(5));
  split.complete(c0, response(4));
  check_beat(split, 0, 4);
  auto d1 = split.accept(1, 0x120, 1);
  auto d0 = split.accept(1, 0x100, 0);
  split.complete(d1, response(7));
  split.complete(d0, response(6));
  split.complete(a0, response(0));
  check_beat(split, 0, 4);
  split.accepted(0);

  // The first beat can sit in the bank switch after pin acceptance. Only its
  // own source must wait for delivery at the converter before beat 1 starts.
  check_absent(split, 1);
  check_beat(split, 0, 6);
  split.accepted(0);
  split.delivered(1);
  check_beat(split, 1, 7);
  split.delivered(0);
  check_beat(split, 1, 7);
  split.accepted(1);
  split.delivered(1);
  check_beat(split, 1, 5);
  split.accepted(1);
  check_absent(split, 0);
  split.delivered(0);

  for (unsigned id = 0; id < 4; ++id) {
    auto port = id % 2;
    check_beat(split, port, id);
    split.accepted(port);
    split.delivered(0);
  }
  check_absent(split, 0);
  check_absent(split, 1);

  // Reset also removes partially assembled lines and stalled pin offers.
  split.accept(0, 0x100, 0);
  split.complete(split.accept(1, 0x100, 0), response(8));
  split.complete(split.accept(1, 0x120, 1), response(9));
  check_beat(split, 0, 8);
  split.reset();
  check_absent(split, 0);
  check_absent(split, 1);

  // A limited tag buffer can require an early beat to retire before the
  // producer can even issue the line's last beat.
  split.complete(split.accept(0, 0x100, 0), response(10));
  check_beat(split, 0, 10);
  split.accepted(0);
  split.delivered(0);
  check_absent(split, 1);
  auto last = split.accept(0, 0x120, 1);
  check_absent(split, 1);
  split.complete(last, response(11));
  check_beat(split, 1, 11);
  split.accepted(1);
  split.delivered(0);
  check_absent(split, 1);
}
