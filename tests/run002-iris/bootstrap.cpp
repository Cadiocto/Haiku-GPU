// SPDX-License-Identifier: MIT
// RAM-only display owner. The production issuer, platform reader, peer,
// validator and port run here. No MMIO or engine completion is emulated.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <sys/wait.h>
#include <unistd.h>
#include <PCI.h>
#include "NativeRcsPicture.h"
#include "NativeRcsIrisSession.h"
#include "Qualified46d4.h"

namespace n150_copy {
namespace {
#define N150_BOOTSTRAP_PCI
#include "measurement-device.inc"
constexpr uint64_t epoch=15;
alignas(4096) uint32_t regs[1024]{};
int64_t now=10000;
unsigned fault=0,spaced=0;
}
class CandidateEngineOwner {
public:
	bool busy=false,pin=false;
	uint32_t serial=0;
	void* executor=nullptr;
	unsigned turns=0,samples=0;
	bool active(uint64_t e) { return e==epoch; }
	bool paused() { return busy; }
	bool peerHeld(uint64_t e,unsigned i) { return i==1 && active(e) && busy; }
	bool pinPeer(uint64_t e,unsigned i) { assert(peerHeld(e,i) && !pin); return pin=true; }
	bool unpinPeer(uint64_t e,unsigned i) { assert(peerHeld(e,i) && pin); pin=false; return true; }
	bool topology(Topology46d4& t) { t={epoch,1,1,1}; return true; }
	bool renderPci(uint64_t e,pci_info& data) {
		assert(peerHeld(e,1));
		data=pci;
		if (fault==1) ++data.revision;
		return true;
	}
	bool ownIris(uint64_t e,void* context,uint32_t s) {
		assert(!executor && active(e) && !busy && s>serial && context);
		if (fault==2) return false;
		executor=context;
		serial=s;
		return true;
	}
	bool isolatedIris(uint64_t e,void* p,uint32_t s) {
		return active(e) && p && p==executor && s && s==serial;
	}
	bool dropIris(uint64_t e,void* p,uint32_t s) {
		assert(!busy && !pin && isolatedIris(e,p,s));
		if (fault==7) return false;
		executor=nullptr;
		return true;
	}
	volatile uint32_t* pausePeer(uint64_t e,unsigned i) {
		assert(!busy && !pin && i==1 && active(e) && executor);
		busy=true;
		return regs;
	}
	bool resumePeer(uint64_t e,unsigned i,const void* =nullptr,const RcsParkReturn* proof=nullptr) {
		assert(!pin && !proof && peerHeld(e,i));
		if (fault==3) return false;
		busy=false;
		++turns;
		return true;
	}
	bool coldInventory(uint64_t e,RenderPower& power,RcsClockSource& rate) {
		assert(!pin && peerHeld(e,1));
		power={0,1,1};
		rate={0,14};
		if (fault==4 && samples) ++power.eu;
		if (fault==5 && samples) rate.rpm=6;
		++samples;
		return true;
	}
	bool renderPower(uint64_t,RenderPower&) { assert(false); return false; }
	NativeRcsBacking* render(uint64_t,GgttSpan&,GgttSpan (&)[4],unsigned&) {
		assert(false); return nullptr;
	}
	NativeRcsIrisBacking* borrowIris(uint64_t,void*,bool (*)(void*,uint64_t,const rcs_file::Ticket&)) {
		assert(false); return nullptr;
	}
	bool returnIris(uint64_t,void*) { assert(false); return false; }
};
}
using namespace n150_copy;
int64_t system_time() {
	const auto us=now++;
	const uint64_t value=uint64_t(us)*(fault==6?24u:192u)/(fault==6?1u:10u);
	regs[0x358/4]=uint32_t(value);
	regs[0x35c/4]=uint32_t(value>>32);
	return us;
}
void delayProbe(unsigned us) { assert(us==11000); now+=us; ++spaced; }
#define RENKU_RUN002_CANDIDATE_ENGINE_OWNER_H
#define snooze delayProbe
#include "NativeIrisIssuer.h"
#undef snooze
namespace {
NativeIrisIssuer source;
NativeRcsIrisPeer peer;
CandidateEngineOwner owner;
using Client=NativeIrisIssuer::Client;
Client expected{7,epoch,54,30};
bool permitted(const Client& w) {
	return w.publisher==expected.publisher && w.team==expected.team
		&& w.epoch==epoch && w.serial==expected.serial;
}
struct Guard { Guard() { assert(!owner.pin); } };
struct Listener {
	RcsFileProvider table{};
	Listener() {
		table.cookie=this;
		table.ready=[](void*,uint64_t){return false;};
		table.identify=[](void*,rcs_file::Device&){return false;};
		table.hardware=[](void*,rcs_file::Hardware&){return false;};
		table.submit=[](void*,const rcs_file::Job&,rcs_file::Ticket&){return rcs_file::Event::Refused;};
		table.observe=[](void*,const rcs_file::Ticket&,int64_t,rcs_file::Ticket&){return rcs_file::Event::Refused;};
		table.releaseCompleted=[](void*,const rcs_file::Ticket&){return false;};
		table.allowClient=[](void*,int32_t,uint64_t,uint32_t){return false;};
		table.clockNs=[](void*)->int64_t {return -1;};
	}
	const RcsFileProvider* provider() { return &table; }
	rcs_file::Event service() { assert(false); return rcs_file::Event::Refused; }
	bool disconnect(uint64_t e,uint32_t s) { return e==epoch && s==expected.serial; }
};
}
int main()
{
	initDevice();
	regs[0x29c/4]=8;
	regs[0x9c/4]=0x300;
	regs[0x234/4]=1;
	auto table=NativeIrisIssuer::table<source>();
	static uint8_t bytes[65536]{};
	memcpy(bytes,iris_control::bytes,sizeof(iris_control::bytes));
	assert(source.qualify(7,bytes));
	assert(table.info.ops(B_MODULE_INIT)==B_OK);
	RcsIrisProgram shader{};
	assert(table.reference(7,shader));
	const auto measure=[] { return source.measureAndDelegate(owner,peer,expected,permitted); };
	assert(measure()==B_NOT_SUPPORTED);
	assert(source.retainBoard(epoch,profile,dmar,scan) && !source.retainBoard(epoch,profile,dmar,scan));
	assert(measure()==B_NOT_SUPPORTED);
	assert(peer.inherit({epoch,1,8,0x300,0,0,1,1},epoch));
	auto other=expected;
	++other.team;
	assert(source.measureAndDelegate(owner,peer,other,permitted)==B_NOT_SUPPORTED);
	Listener listener;
	NativeRcsIrisPort<Guard> port;
	assert(port.reserve([](unsigned){}));
	constexpr unsigned clients=2*6; // compute, draw, texture, triangle, blend, depth
	RcsIrisPeerPolicy grants[clients]{};
	for (unsigned i=0;i<clients;++i) {
		if (!i) for (unsigned mutation=1;mutation<=7;++mutation) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				fault=mutation;
				if (fault==7) ++pci.revision;
				assert(measure()==((fault==3 || fault==7)?B_BUSY:B_NOT_SUPPORTED));
				assert(owner.paused()==(fault==3));
				assert(!table.authorize(7,expected.team,epoch,expected.serial,grants[0]));
				_exit(0);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		const auto& w=expected;
		assert(measure()==B_OK && !owner.busy && !owner.pin && owner.turns==i+1);
		auto& p=grants[i];
		assert(table.authorize(w.publisher,w.team,w.epoch,w.serial,p) && p.contextIsolation
			&& p.timestampHz==19200000 && p.device.minor==128 && p.live(p.cookie,epoch,w.serial));
		assert(measure()==B_NOT_SUPPORTED);
		for (unsigned k=0;k<i;++k)
			assert(grants[k].cookie!=p.cookie && !grants[k].live(grants[k].cookie,epoch,w.serial));
		const RcsIrisPollQueue queue{&owner,[](void*,void (*)(void*),void*)->int32_t {return B_ERROR;}};
		assert(port.bindOwner(listener,queue));
		assert(port.unbindOwner(listener,epoch,w.serial,[&](const RcsIrisReturn& proof) {
			assert(!source.returned(7,w.team+1,proof));
			assert(source.returned(7,w.team,proof) && !source.returned(7,w.team,proof));
		}));
		assert(!p.live(p.cookie,epoch,w.serial) && !owner.executor);
		expected.serial+=2;
		++expected.team;
	}
	assert(measure()==B_NOT_SUPPORTED && spaced==2*clients && owner.samples==2*clients);
	assert(table.info.ops(B_MODULE_UNINIT)==B_OK);
	puts("PASS Iris bootstrap 12 mixed-team opens, 36 clock readings, 7 injected faults, RAM only GPU=NOT_RUN");
}
