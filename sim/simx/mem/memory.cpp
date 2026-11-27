// Copyright © 2019-2023
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <VX_types.h>
#include "memory.h"
#include "stream_xbar.h"
#include <algorithm>
#include <dram_memory_adapter.h>

#include "mem_block_pool.h"
#include "constants.h"
#include "types.h"
#include "debug.h"
#include "VX_config.h"

using namespace vortex;

namespace {

template <typename Packet>
struct RoutedMemoryPacket {
	Packet packet;
	uint32_t source;
};

} // namespace

class Memory::Impl {
private:
	using Adapter = DramMemoryAdapter<RoutedMemoryPacket<MemRsp>>;
	Memory* simobject_;
	Config config_;
	struct ResponsePin {
		Adapter& adapter;
		uint32_t pin;
		bool empty() const { return adapter.response(pin) == nullptr; }
		unsigned size() const { return !empty(); }
		const RoutedMemoryPacket<MemRsp>& peek() const { return *adapter.response(pin); }
		void pop() { adapter.pop_response(pin); }
	};
	struct ResponseRegister {
		ResponseRegister(Memory* owner, uint32_t source)
			: queue(owner, 2), pin(owner->mem_rsp_out.at(source)) {}

		bool try_send(const MemRsp& packet, unsigned delay) {
			const bool first = queue.size() == 0;
			if (!queue.try_send(packet, delay)) {
				return false;
			}
			if (first) {
				// The write to an empty output register drives the pin
				// at that edge, even if its consumer ticks before Memory.
				presented = pin.try_send(packet, delay);
			}
			return true;
		}

		void tick() {
			if (presented && pin.size() == 0) {
				queue.set_registered_ready(pin.popped_this_cycle());
				queue.pop();
				presented = false;
			}
			if (!presented && !queue.empty()) {
				presented = pin.try_send(queue.peek(), 0);
			}
		}

		SimChannel<MemRsp> queue;
		SimChannel<MemRsp>& pin;
		bool presented = false;
	};
	Adapter adapter_;
	std::unique_ptr<StreamXbar<RoutedMemoryPacket<MemReq>>> req_xbar_;
	std::unique_ptr<StreamXbar<MemRsp>> rsp_xbar_;
	std::vector<SimChannel<RoutedMemoryPacket<MemReq>>> req_buffers_;
	std::vector<ResponseRegister> rsp_buffers_;
	std::vector<ResponsePin> rsp_pins_;
	std::vector<bool> presented_;
	RAM* ram_;
	Memory::PreSendHook pre_send_hook_;
	PerfStats perf_stats_;

public:
	Impl(Memory* simobject, const Config& config)
		: simobject_(simobject)
		, config_(config)
		, adapter_(config.dram)
		, presented_(config.num_ports, false)
		, ram_(nullptr)
	{
		if (config.dram.slice_bind) {
			__assert(config.num_ports == config.dram.num_channels && config.num_ports <= 64,
			         "slice binding needs one port per DRAM channel and at most 64 channels");
			for (auto& lane : simobject_->mem_req_in) {
				lane.set_registered_ready(true);
			}
			return;
		}
		if (config.num_ports > 1) {
			req_xbar_ = std::make_unique<StreamXbar<RoutedMemoryPacket<MemReq>>>(simobject, config.num_ports, config.dram.num_channels);
			req_buffers_.reserve(config.dram.num_channels);
			for (uint32_t i = 0; i < config.dram.num_channels; ++i) {
				req_buffers_.emplace_back(simobject, 2);
				req_buffers_.back().set_registered_ready(true);
			}
		}
		if (config.num_ports > 1 || config.dram.num_channels > 1) {
			rsp_xbar_ = std::make_unique<StreamXbar<MemRsp>>(simobject, config.dram.num_channels, config.num_ports);
			for (uint32_t i = 0; i < config.dram.num_channels; ++i) {
				rsp_pins_.push_back({adapter_, i});
			}
			rsp_buffers_.reserve(config.num_ports);
			for (uint32_t i = 0; i < config.num_ports; ++i) {
				rsp_buffers_.emplace_back(simobject, i);
			}
		}
	}

	const PerfStats& perf_stats() const { return perf_stats_; }

	void reset() {
		adapter_.reset();
		perf_stats_ = {};
		if (req_xbar_) {
			req_xbar_->reset();
		}
		if (rsp_xbar_) {
			rsp_xbar_->reset();
			for (auto& out : rsp_buffers_) {
				out.presented = false;
				out.pin.track_pop_cycle();
			}
		}
		std::fill(presented_.begin(), presented_.end(), false);
	}

	void tick() {
		if (rsp_buffers_.empty()) {
			for (uint32_t i = 0; i < config_.num_ports; ++i) {
				if (presented_[i] && simobject_->mem_rsp_out[i].size() == 0) {
					adapter_.pop_response(i);
					presented_[i] = false;
				}
			}
		} else {
			for (auto& out : rsp_buffers_) {
				out.tick();
			}
			rsp_xbar_->tick(rsp_pins_, rsp_buffers_,
				[](uint32_t, const auto&) { return true; },
				[](const auto& rsp) { return rsp.source; },
				[&](uint32_t pin, const auto& rsp) {
					__unused(pin, rsp);
					DT(3, simobject_->name() << " mem-rsp" << pin << ": " << rsp.packet);
				},
				[](uint32_t, const auto& rsp) { return rsp.packet; });
		}
		if (req_xbar_) {
			req_xbar_->tick(simobject_->mem_req_in, req_buffers_,
				[](uint32_t, const auto&) { return true; },
				[&](const MemReq& req) { return Adapter::physical_port(config_.dram, req.addr); },
				[](uint32_t, const auto&) {},
				[](uint32_t source, const MemReq& req) { return RoutedMemoryPacket<MemReq>{req, source}; });
			perf_stats_.bank_stalls += req_xbar_->collisions();
		}
		auto direct_source = [&](uint32_t pin) { return config_.num_ports == 1 ? 0u : pin; };
		adapter_.accept_requests([&](uint32_t pin, uint64_t& address) {
			if (req_buffers_.empty()) {
				auto& input = simobject_->mem_req_in[direct_source(pin)];
				if (input.empty()) {
					return false;
				}
				address = input.peek().addr;
				return Adapter::physical_port(config_.dram, address) == pin;
			}
			if (req_buffers_[pin].empty()) {
				return false;
			}
			address = req_buffers_[pin].peek().packet.addr;
			return true;
		}, [&](uint32_t i, uint64_t address) {
			const auto source = req_buffers_.empty() ? direct_source(i) : req_buffers_[i].peek().source;
			const auto& mem_req = req_buffers_.empty() ? simobject_->mem_req_in[source].peek() : req_buffers_[i].peek().packet;
			std::shared_ptr<mem_block_t> rsp_data;
			if (ram_) {
				uint64_t line_addr = address & ~uint64_t(VX_CFG_MEM_BLOCK_SIZE - 1);
				// Cache fills/writebacks are simulator-internal traffic and
				// don't carry the kernel's intent (e.g. a write-back cache
				// reads a write-only buffer to fill the line on write-miss,
				// since memory buses lack per-region read/write permissions).
				// Suppress ACL for the duration; ACL still guards upload/download.
				ram_->enable_acl(false);
				if (mem_req.is_write()) {
					// Apply byte-enabled write to RAM at request arrival.
					// IO_COUT-range bytes are tapped to the print buffer and
					// not stored in RAM.
					if (mem_req.data) {
						for (uint32_t b = 0; b < VX_CFG_MEM_BLOCK_SIZE; ++b) {
							if (mem_req.byteen & (1ull << b)) {
								uint8_t value = (*mem_req.data)[b];
								ram_->write(&value, line_addr + b, 1);
							}
						}
					}
				} else {
					// Capture the line at request time; response carries it back.
					rsp_data = make_mem_block();
					ram_->read(rsp_data->data(), line_addr, VX_CFG_MEM_BLOCK_SIZE);
				}
				ram_->enable_acl(true);
			}

			if (pre_send_hook_) {
				pre_send_hook_(mem_req);
			}

			if (mem_req.is_write()) {
				adapter_.write(address);
			} else {
				adapter_.read(i, address, {MemRsp(mem_req.tag, mem_req.hart_id, mem_req.uuid, rsp_data), source});
			}

			DT(3, simobject_->name() << " mem-req" << i << ": " << mem_req);
			if (req_buffers_.empty()) {
				simobject_->mem_req_in[source].pop();
			} else {
				req_buffers_[i].pop();
			}
		});
		adapter_.tick();
		if (rsp_buffers_.empty()) {
			for (uint32_t i = 0; i < config_.num_ports; ++i) {
				const auto* rsp = adapter_.response(i);
				if (!presented_[i] && rsp) {
					presented_[i] = simobject_->mem_rsp_out[i].try_send(rsp->packet, 0);
					if (presented_[i]) {
						DT(3, simobject_->name() << " mem-rsp" << i << ": " << rsp->packet);
					}
				}
			}
		}
	}

	void attach_ram(RAM* ram) {
		ram_ = ram;
	}

	void set_pre_send_hook(Memory::PreSendHook hook) {
		pre_send_hook_ = std::move(hook);
	}
};

///////////////////////////////////////////////////////////////////////////////

Memory::Memory(const SimContext& ctx, const char* name, const Config& config)
	: SimObject<Memory>(ctx, name)
	, mem_req_in(config.num_ports, this)
	, mem_rsp_out(config.num_ports, this)
	, impl_(new Impl(this, config))
{}

Memory::~Memory() {
  delete impl_;
}

void Memory::on_reset() {
  impl_->reset();
}

void Memory::on_tick() {
  impl_->tick();
}

void Memory::attach_ram(RAM* ram) {
  impl_->attach_ram(ram);
}

void Memory::set_pre_send_hook(PreSendHook hook) {
  impl_->set_pre_send_hook(std::move(hook));
}

const Memory::PerfStats &Memory::perf_stats() const {
	return impl_->perf_stats();
}
