// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cassert>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vortex {

// The native width converter assembles one wide read per source using a beat
// counter. Memory pins can see its beats out of order, with distinct short tags.
template <typename Response>
class SplitReadResponses {
public:
  SplitReadResponses(unsigned beat_bytes, unsigned line_bytes, unsigned sources, unsigned ports)
    : beat_bytes_(beat_bytes), beats_(line_bytes / beat_bytes), sources_(sources), ports_(ports) {
    assert(beats_ > 1 && line_bytes % beat_bytes == 0);
  }

  uint64_t accept(unsigned source, uint64_t byte_addr, unsigned port) {
    assert(source < sources_.size() && port < ports_.size());
    const uint64_t address = byte_addr / beat_bytes_;
    const unsigned offset = address % beats_;
    const Line line(source, address / beats_);
    auto& occurrences = lines_[line];
    // Requests for the same line and beat follow the same physical route,
    // so successive occurrences of that beat identify successive wide reads.
    for (uint64_t id : occurrences) {
      auto& beat = groups_.at(id).data[offset];
      if (!beat) {
        beat.emplace(port);
        return id * beats_ + offset;
      }
    }
    uint64_t id = next_group_++;
    auto& group = groups_.try_emplace(id, line, beats_).first->second;
    group.data[offset].emplace(port);
    occurrences.push_back(id);
    return id * beats_ + offset;
  }

  void complete(uint64_t ticket, Response response) {
    uint64_t id = ticket / beats_;
    auto& group = groups_.at(id);
    const unsigned offset = ticket % beats_;
    auto& beat = group.data.at(offset).value();
    assert(!beat.response);
    beat.response.emplace(std::move(response));
    if (offset == 0 && lines_.at(group.line).front() == id) {
      sources_[group.line.first].ready.push_back(id);
    }
  }

  const Response* offer(unsigned port_id) {
    auto& port = ports_.at(port_id);
    if (!port.selected) {
      for (unsigned i = 0; i < sources_.size(); ++i) {
        unsigned index = (port.next_source + i) % sources_.size();
        const auto& source = sources_[index];
        if (source.ready.empty() || source.in_transit)
          continue;
        const auto& group = groups_.at(source.ready.front());
        const auto& beat = group.data[group.next];
        if (beat && beat->port == port_id && beat->response) {
          port.selected = index;
          break;
        }
      }
    }
    if (!port.selected)
      return nullptr;
    const auto& group = groups_.at(sources_[*port.selected].ready.front());
    return &group.data[group.next]->response.value();
  }

  void accepted(unsigned port_id) {
    auto& port = ports_.at(port_id);
    const unsigned index = port.selected.value();
    assert(!sources_[index].in_transit);
    sources_[index].in_transit = true;
    port.next_source = (index + 1) % sources_.size();
    port.selected.reset();
  }

  // A pin handshake can end in a buffered bank-arbiter subtree. Only the
  // converter's handshake confirms the beat reached its implicit position.
  void delivered(unsigned source_id) {
    auto& source = sources_.at(source_id);
    assert(source.in_transit);
    source.in_transit = false;
    auto& group = groups_.at(source.ready.front());
    if (++group.next < beats_)
      return;
    auto line = lines_.find(group.line);
    auto& occurrences = line->second;
    assert(occurrences.front() == source.ready.front());
    groups_.erase(source.ready.front());
    source.ready.pop_front();
    occurrences.pop_front();
    if (occurrences.empty()) {
      lines_.erase(line);
    } else {
      auto next = occurrences.front();
      const auto& first = groups_.at(next).data.front();
      if (first && first->response)
        source.ready.push_back(next);
    }
  }

  void reset() {
    lines_.clear();
    groups_.clear();
    for (auto& source : sources_)
      source = {};
    for (auto& port : ports_)
      port = {};
    next_group_ = 0;
  }

private:
  using Line = std::pair<unsigned, uint64_t>;
  struct Beat {
    explicit Beat(unsigned port_id) : port(port_id) {}
    unsigned port;
    std::optional<Response> response;
  };
  struct Group {
    Group(Line key, unsigned beats) : line(key), data(beats) {}
    Line line;
    std::vector<std::optional<Beat>> data;
    unsigned next = 0;
  };
  struct Source {
    std::deque<uint64_t> ready;
    bool in_transit = false;
  };
  struct Port {
    std::optional<unsigned> selected;
    unsigned next_source = 0;
  };
  unsigned beat_bytes_, beats_;
  std::vector<Source> sources_;
  std::vector<Port> ports_;
  std::map<Line, std::deque<uint64_t>> lines_;
  std::map<uint64_t, Group> groups_;
  uint64_t next_group_ = 0;
};

} // namespace vortex
