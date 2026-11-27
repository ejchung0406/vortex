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
#include <algorithm>
#include <dram_memory_adapter.h>

#include "mem_block_pool.h"
#include "constants.h"
#include "types.h"
#include "debug.h"
#include "VX_config.h"

using namespace vortex;

class Memory::Impl {
private:
	using Adapter = DramMemoryAdapter<MemRsp>;
	Memory* simobject_;
	Config config_;
	MemCrossBar::Ptr mem_xbar_;
	Adapter adapter_;
	std::vector<bool> presented_;
	RAM* ram_;
	Memory::PreSendHook pre_send_hook_;
	mutable PerfStats perf_stats_;

public:
	Impl(Memory* simobject, const Config& config)
		: simobject_(simobject)
		, config_(config)
		, adapter_(config.dram)
		, presented_(config.dram.num_channels, false)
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
		char sname[100];
		snprintf(sname, 100, "%s-xbar", simobject->name().c_str());
		mem_xbar_ = MemCrossBar::Create(sname, ArbiterType::RoundRobin, config.num_ports, config.dram.num_channels,
			[dram = config.dram](const MemCrossBar::ReqType& req) {
			return Adapter::physical_port(dram, req.addr);
		}, config.num_ports > 1, config.num_ports > 1 || config.dram.num_channels > 1, 1);
		for (uint32_t i = 0; i < config.num_ports; ++i) {
			if (config.num_ports > 1) {
				simobject_->mem_req_in[i].bind(&mem_xbar_->ReqIn[i]);
			}
			mem_xbar_->RspOut[i].bind(&simobject_->mem_rsp_out[i]);
		}
		if (config.num_ports > 1) {
			for (auto& pin : mem_xbar_->ReqOut) {
				pin.set_registered_ready(true);
			}
		}
	}

	~Impl() {}

	const PerfStats& perf_stats() const {
		perf_stats_.bank_stalls = mem_xbar_ ? mem_xbar_->collisions() : 0;
		return perf_stats_;
	}

	void reset() {
		adapter_.reset();
		std::fill(presented_.begin(), presented_.end(), false);
	}

	void tick() {
		for (uint32_t i = 0; i < config_.dram.num_channels; ++i) {
			auto& out = mem_xbar_ ? mem_xbar_->RspIn.at(i) : simobject_->mem_rsp_out.at(i);
			// RspIn presents the physical pin to the crossbar. Its one slot
			// remains the adapter's offer until the crossbar takes it.
			if (presented_[i] && out.size() == 0) {
				adapter_.pop_response(i);
				presented_[i] = false;
			}
		}
		const bool single_source = config_.num_ports == 1;
		uint32_t active_pin = config_.dram.num_channels;
		if (single_source && !simobject_->mem_req_in[0].empty()) {
			active_pin = Adapter::physical_port(config_.dram, simobject_->mem_req_in[0].peek().addr);
		}
		auto request_pin = [&](uint32_t pin) -> SimChannel<MemReq>& {
			if (single_source) {
				return simobject_->mem_req_in[0];
			}
			return mem_xbar_ ? mem_xbar_->ReqOut[pin] : simobject_->mem_req_in[pin];
		};
		adapter_.accept_requests([&](uint32_t pin, uint64_t& address) {
			if (single_source && pin != active_pin) {
				return false;
			}
			auto& in = request_pin(pin);
			if (in.empty()) {
				return false;
			}
			address = in.peek().addr;
			__assert(Adapter::physical_port(config_.dram, address) == pin, "request arrived on the wrong physical memory port");
			return true;
		}, [&](uint32_t i, uint64_t address) {
			auto& req_in = request_pin(i);
			const auto& mem_req = req_in.peek();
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
				adapter_.read(i, address, MemRsp(mem_req.tag, mem_req.hart_id, mem_req.uuid, rsp_data));
			}

			DT(3, simobject_->name() << " mem-req" << i << ": " << mem_req);
			req_in.pop();
		});
		adapter_.tick();
		for (uint32_t i = 0; i < config_.dram.num_channels; ++i) {
			const auto* rsp = adapter_.response(i);
			auto& out = mem_xbar_ ? mem_xbar_->RspIn.at(i) : simobject_->mem_rsp_out.at(i);
			if (!presented_[i] && rsp && out.try_send(*rsp, 0)) {
				DT(3, simobject_->name() << " mem-rsp" << i << ": " << *rsp);
				presented_[i] = true;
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
