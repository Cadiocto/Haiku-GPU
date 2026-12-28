// SPDX-License-Identifier: MIT
// Fake UC window + distinct engine HWSP. Unlike testOwner(), the fixture
// has no observation callback. The production code reads both CSB events.
struct ModelWindow {
	alignas(4096) uint32_t regs[1024]{};
	alignas(4096) uint64_t pages[2][512]{};
	uint64_t* hwsp=pages[0];
	uint64_t epoch=0;
	int64_t time=1;
	unsigned enters=0,parks=0,leaves=0,unbindings=0,cut=0;
	bool gate=false,inPin=false,bcs=false,released=false,denyVisibility=false;
	bool lateRefresh=false,losePark=false,lateEvent=false,damageBeforeLoad=false,loseUnbind=false;
	static ModelWindow& get(void* p) { return *static_cast<ModelWindow*>(p); }
	void reset() {
		assert(!gate && !held && !pinned && !installed);
		memset(regs,0,sizeof(regs));
		hwsp=pages[epoch%2];
		memset(hwsp,0,sizeof(pages[0]));
		for (unsigned i=8;i<20;++i) hwsp[i]=UINT64_MAX;
		regs[0x80/4]=0;
		regs[0x9c/4]=0x200;
		regs[0x29c/4]=8;
		enters=leaves=0;
		released=false;
	}
	uint32_t& tail() { return reinterpret_cast<uint32_t*>(hwsp)[0xbc/4]; }
	void retire(unsigned tag) {
		regs[0x3a0/4]=(tag&1) ? 2 : 0x2002;
		regs[0x234/4]=1;
		regs[0x38/4]=0x10000;
		regs[0x34/4]=regs[0x30/4]=24;
		regs[0x3c/4]=1;
		hwsp[9]=((uint64_t(0x7ff)<<32 | tag)<<15)|1;
		hwsp[10]=(uint64_t(tag)<<47)|(0x7ffu<<15);
		tail()=2;
	}
	RcsKernelBinding binding() {
		return {this,regs,hwsp,{0x60000+4096*(epoch%2),4096},0x41000000+4096*(epoch%2),
			[](void* p)->uint64_t {
				auto& w=get(p);
				if (w.bcs || w.gate) return 0;
				w.gate=true;
				return ++w.epoch;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				return w.epoch==e && w.gate && !w.bcs;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && !w.inPin && pinned && installed && held);
				reenter();
				++w.enters;
				return w.inPin=true;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && w.inPin);
				w.inPin=false;
				return ++w.leaves!=w.cut;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && w.inPin);
				if (w.lateRefresh && w.enters==11) w.hwsp[9]^=1;
				if (w.damageBeforeLoad && w.enters==5) image[3][3]^=2;
				return !w.denyVisibility;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && !w.inPin && pinned && installed && held);
				++w.parks;
				w.regs[0x9c/4]|=0x100;
				if (w.lateEvent) w.hwsp[9]^=1;
				return !w.losePark;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && !w.inPin && w.gate);
				if (w.regs[0x550/4]) {
					assert(pinned && held && installed && (w.regs[0x9c/4]&0x100));
					for (unsigned i=0;i<16;++i) assert(!w.regs[0x510/4+i]);
				}
				w.regs[0x80/4]=0;
				++w.unbindings;
				return !w.loseUnbind;
			},
			[](void* p,uint64_t e) {
				auto& w=get(p);
				assert(w.epoch==e && !w.inPin && w.gate && !held && !pinned && !installed);
				w.gate=false;
				return w.released=true;
			},
			[](void* p) { return get(p).time; },
			[](void* p,uint64_t e,GgttSpan status) {
				auto& w=get(p);
				assert(w.epoch==e && w.gate && !w.inPin && pinned && installed && held);
				reenter();
				if (!w.regs[0x80/4]) w.regs[0x80/4]=status.offset;
				return true;
			}};
	}
};

void testExeclist(const RcsResources& resources)
{
	using Result=RcsExeclist::Result;
	ModelWindow w;
	RcsExeclist queue;
	execlist=&queue;
	for (unsigned i=0;i<4;++i) {
		w.reset();
		const unsigned tag=i+1;
		RcsBoTicket key{};
		uint32_t output[1024];
		for (auto& pixel:output) pixel=0x89710011;
		const auto retained=[&] {
			for (auto pixel:output) assert(pixel==0x89710011);
			assert(!queue.close() && w.gate && held && pinned && installed && !w.inPin);
		};
		{
			Lab lab;
			const auto bo=lab.allocate();
			assert(lab.write(bo,i)==B_OK);
			n150_buffer_cpu_lease token{{N150_LAB_MAP_VERSION,0,bo,0,0,0,0,0},0};
			assert(lab.hooks->control(lab.session,N150_LAB_CPU_MAP,&token.view,sizeof(token.view))==B_OK);
			assert(lab.hooks->control(lab.session,N150_LAB_CPU_PUBLISH,&token,sizeof(token))==B_OK);
			key={bo,token.serial,offset,tag+211,0xab010432+i};
			const RcsVertexSource src{lab.session,n150_lab_copy_vertex};
			auto start=[&] { return queue.submit(w.binding(),resources,src,key,i,100); };
			auto noBinding=w.binding();
			noBinding.bindStatus=nullptr;
			assert(queue.submit(noBinding,resources,src,key,i,100)==Result::Rejected && !w.gate);
			isolate([&] {
				auto denied=w.binding();
				denied.bindStatus=[](void* p,uint64_t e,GgttSpan status) {
					auto& d=ModelWindow::get(p);
					assert(d.epoch==e && pinned && held && installed);
					d.regs[0x80/4]=status.offset;
					return false;
				};
				assert(queue.submit(denied,resources,src,key,i,100)==Result::Rejected);
				assert(!w.regs[0x550/4] && w.gate && installed && held && pinned);
				assert(queue.close() && w.released && !installed && !held && !pinned);
			});
			w.bcs=true;
			assert(start()==Result::Busy && !w.gate && !held);
			w.bcs=false;
			isolate([&] {
				auto bad=resources;
				bad.profile.rpcsQualified=false;
				assert(queue.submit(w.binding(),bad,src,key,i,100)==Result::Rejected);
				assert(queue.close() && !pinned && !held && !w.gate && w.released);
			});
			for (unsigned fault=0;fault<11;++fault) isolate([&] {
				switch (fault) {
					case 0: w.hwsp[9]=0; break;
					case 1: w.regs[0x80/4]^=4096; break;
					case 2: w.regs[0x510/4+15]=1; break;
					case 3: w.regs[0x3a0/4]=2; break;
					case 4: w.damageBeforeLoad=true; break;
					case 5: w.regs[0x29c/4]=0; break;
					default: w.cut=fault-5; break;
				}
				assert(start()==Result::Quarantine);
				assert(w.regs[0x550/4]==(fault==10));
				retained();
			});
			assert(start()==Result::Waiting && start()==Result::Busy);
			assert(w.enters==5 && w.leaves==5 && w.regs[0x550/4]==1);
			assert(w.regs[0x510/4]==0x2011d && w.regs[0x514/4]==tag*32);
			assert(lab.hooks->control(lab.session,N150_LAB_CPU_RELEASE,&token,sizeof(token))==B_OK);
			assert(lab.drop(bo)==B_OK);
		}
		simulateFrame(i,key);
		assert(queue.poll(output)==Result::Waiting); // Pixels alone.
		w.tail()=1;
		assert(queue.poll(output)==Result::Waiting); // Tail first.
		w.hwsp[9]=((uint64_t(0x7ff)<<32 | tag)<<15)|1;
		assert(queue.poll(output)==Result::Waiting); // Promoted, still active.
		isolate([&] {
			w.tail()=0;
			assert(queue.poll(output)==Result::Quarantine);
			retained();
		});
		w.retire(tag);
		assert(queue.poll(w.regs)==Result::Rejected);
		void* statusPage=w.hwsp;
		assert(queue.poll(*static_cast<uint32_t(*)[1024]>(statusPage))==Result::Rejected);
		isolate([&] {
			// A late HWSP modification during the final readback must
			// not let the already matched target escape to the caller.
			w.lateRefresh=true;
			assert(queue.poll(output)==Result::Quarantine && w.enters==11);
			retained();
		});
		for (unsigned fault=0;fault<20;++fault) isolate([&] {
			switch (fault) {
				case 0: w.hwsp[9]^=3u<<3; break; // BCS class
				case 1: w.hwsp[10]^=1u<<6; break; // wrong instance
				case 2: w.hwsp[10]^=1ULL<<47; break;
				case 3: w.hwsp[10]^=1ULL<<32; break;
				case 4: w.hwsp[10]^=1ULL<<58; break;
				case 5: w.hwsp[11]=0; break;
				case 6: w.tail()=3; break;
				case 7: w.regs[0x514/4]^=32; break;
				case 8: w.losePark=true; break;
				case 9: w.lateEvent=true; break;
				case 10: w.regs[0xb8/4]=1; break;
				case 11: w.regs[0xd0/4]=4; break;
				case 12: w.denyVisibility=true; break;
				case 13: w.bcs=true; break;
				case 14: w.hwsp[10]|=UINT32_MAX; break;
				case 15: w.regs[0x3a0/4]=0; break;
				case 16: w.regs[0x30/4]=16; break;
				case 17: w.regs[0x38/4]=0x30000; break;
				case 18: image[kRcsReceiptPage][0]^=1; break;
				case 19: image[kRcsReceiptPage][1]^=1; break;
			}
			if (fault>=14) {
				assert(queue.poll(output)==Result::Waiting);
				w.time=100;
			}
			assert(queue.poll(output)==Result::Quarantine);
			retained();
		});
		isolate([&] {
			image[kRcsTargetPage][0]^=1;
			assert(queue.poll(output)==Result::Mismatch);
			for (auto pixel:output) assert(pixel==0x89710011);
			assert(queue.close() && !held && !pinned && !installed);
		});
		assert(queue.poll(output)==Result::Verified && w.parks==tag);
		assert(!memcmp(output,image[kRcsTargetPage],sizeof(output)));
		for (unsigned fault=0;fault<3;++fault) isolate([&] {
			if (!fault) w.hwsp[10]^=1;
			else if (fault==1) w.loseUnbind=true;
			else w.regs[0x234/4]^=1;
			assert(!queue.close() && !queue.close() && w.gate && installed && held && pinned);
		});
		isolate([&] {
			leaseChecks=0;
			interruptAt=4;
			change=5;
			assert(!queue.close() && !queue.close() && w.gate && installed && held && pinned);
		});
		denyDrop=true;
		assert(!queue.close() && w.unbindings==tag && w.gate && !installed && held && pinned);
		denyDrop=false;
		assert(queue.close() && w.unbindings==tag && w.released && !pinned && !held);
	}
	execlist=nullptr;
	puts("PASS MODEL RCS0 ELSQ: 4 BufferLab draws, alternating HWSP, 8 bind refusals, 20 posted stores, 8 HWSP events, "
		"4096 pixels, 44 publication faults, 88 poll faults, 8 output aliases, 4 mismatches, "
		"12 detach faults, 4 late PTE changes, 4 DMA retries, synthetic registers and pixels, hw=0");
}
