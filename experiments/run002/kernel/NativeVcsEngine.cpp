// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <lock.h>
#include "NativeVcsEngine.h"
#ifdef N150_DESKTOP_SESSION
#include <boot_item.h>
#include "NativeVcsPark.h"
#endif
#include "NativeCache.h"

namespace n150_media {
#ifdef N150_DESKTOP_SESSION
status_t NativeVcsBinding::start(NativeVcsBacking& b,const VcsColdOwner& cold,VcsHcpLease* hcp)
{
	size_t bytes=0;
	const void* item=get_boot_item(RENKU_VCS_GRANT_ITEM,&bytes);
	if (!item || bytes!=sizeof(n150_vcs_grant)) return B_NOT_SUPPORTED;
	n150_vcs_grant gate{};
	memcpy(&gate,item,sizeof(gate));
	auto lease=fHardware.prepare(b,cold,gate);
	lease.hcp=hcp!=nullptr;
	return lease.cookie ? fProvider.attach(b,lease,hcp):B_NOT_ALLOWED;
}
status_t NativeVcsBinding::stop()
{
	return fProvider.detach();
}
#endif
namespace {
mutex sLock;
struct Guard {
	Guard() { mutex_lock(&sLock); }
	~Guard() { mutex_unlock(&sLock); }
};
VcsOwner sOwner{};
bool sSuspended=false;
uint64_t sLastEpoch=0,sSerial=0;
#ifdef N150_DESKTOP_SESSION
VcsContinuation* sChain=nullptr;
#endif
enum class State { Empty, Reserved, Issued, Visible, Lost };
struct Context {
	State state;
	VideoTag tag;
	AvcLayout layout;
	AvcMemory memory;
	status_t error;
	unsigned count,selected;
	// Receipt for the last submitted frame. It can only be used as a
	// reference in State::Visible after successful retirement and sync.
	uint32_t poc;
	uint16_t number,pps;
	uint8_t frameBits;
	bool weighted;
	bool follows(const AvcIdrQueue::Frame& f) const
	{
		if (!f.reference) return true;
		return layout.lowDelay && state==State::Visible && tag.target==f.reference
			&& f.reference!=f.target && slots[selected].visible==tag.sequence
			&& f.referenceNum==number && f.referencePoc==poc && f.pps==pps
			&& f.frameBits==frameBits && f.weightedPred==weighted;
	}
	struct Slot { uint32_t target; uint64_t visible; } slots[RENKU_VLD_MAX_TARGETS];

	unsigned find(uint32_t target) const
	{
		for (unsigned i=0;i<count;++i) if (slots[i].target==target) return i;
		return count;
	}

	// All pool offsets are kernel-computed from the checked bind order.
	// The optional L0 apertures are independent from the writable output.
	// An issued P root can reach just the current and preceding slots.
	AvcMemory::Lease span(unsigned id,unsigned slot) const
	{
		auto a=memory.object[id];
		if (id==AvcLayout::Output || id==AvcLayout::Tables
			|| (layout.lowDelay && id==AvcLayout::Mv)) {
			a.bytes=layout.bo[id].bytes;
			a.cpu+=slot*a.bytes;
			a.iova+=slot*a.bytes;
		}
		return a;
	}
	bool validStorage() const
	{
		// Check the complete CPU/IOVA intervals for aliases first, before
		// clearing a single byte or forming an interior pointer.
		auto storage=layout;
		storage.bo[AvcLayout::Tables].bytes*=count;
		storage.bo[AvcLayout::Output].bytes*=count;
		if (layout.lowDelay) storage.bo[AvcLayout::Mv].bytes*=count;
		return memory.valid(storage);
	}
	bool initialize() const
	{
		for (unsigned slot=0;slot<count;++slot) {
			auto vm=memory;
			vm.object[AvcLayout::Tables]=span(AvcLayout::Tables,slot);
			vm.object[AvcLayout::Output]=span(AvcLayout::Output,slot);
			vm.object[AvcLayout::Mv]=span(AvcLayout::Mv,slot);
			if (!vm.initialize(layout)) return false;
		}
		return true;
	}
} s{};

bool owns(uint64_t epoch,const AvcMemory* image=nullptr)
{
	return !sSuspended && !sOwner.hcp && epoch && epoch==sOwner.epoch && sOwner.held(sOwner.cookie,epoch,image);
}
bool valid(uint64_t generation)
{
	return s.state!=State::Lost && s.state!=State::Empty
		&& owns(generation,&s.memory);
}
status_t lose(status_t rc)
{
	if (s.error==B_OK) s.error=rc==B_OK ? B_BAD_DATA:rc;
	s.state=State::Lost;
	return s.error;
}
bool sync(const AvcMemory::Lease& a)
{
	// The platform owner has verified WB cacheability for this whole span.
	for (size_t offset=0;offset<a.bytes;) {
		const size_t remaining=(a.bytes-offset)/4096;
		const size_t n=remaining>128 ? 128:remaining;
		if (!n || !n150_copy::syncPinnedVtdTables(a.cpu+offset,n)) return false;
		offset+=n*4096;
	}
	return true;
}

uint64_t generation(const n150_render_service_info* service)
{
	Guard lock;
	if (service!=&gN150RenderService || s.state==State::Lost
		|| !owns(sOwner.epoch,s.state==State::Empty ? nullptr:&s.memory)) return 0;
	return sOwner.epoch;
}
bool lowDelay(uint64_t g)
{
	Guard lock;
	return sOwner.lowDelay && s.state!=State::Lost && owns(g);
}
status_t bind(uint64_t g,const AvcIdrQueue::Binding& b)
{
	Guard lock;
	if (s.state!=State::Empty) return B_BUSY;
	if (!owns(g)) return B_NOT_ALLOWED;
	auto& l=s.layout;
	if (!b.owner || !b.context || (b.context>>32)!=(b.owner>>32)
		|| !b.count || b.count>RENKU_VLD_MAX_TARGETS || b.previous
		|| !l.configure(b.width,b.height,b.lowDelay)
		|| l.bo[AvcLayout::Tables].bytes>UINT32_MAX/b.count
		|| l.bo[AvcLayout::Mv].bytes>UINT32_MAX/b.count
		|| l.bo[AvcLayout::Output].bytes>UINT32_MAX/b.count) return B_BAD_VALUE;
	for (unsigned i=0;i<b.count;++i) {
		if (!b.targets[i] || b.targets[i]==UINT32_MAX) return B_BAD_VALUE;
		for (unsigned j=0;j<i;++j) if (b.targets[i]==b.targets[j]) return B_BAD_VALUE;
	}
	if ((b.lowDelay && (!sOwner.lowDelay || b.count<2))
		|| (b.count>1 && (sOwner.single || !sOwner.reservePool))) return B_NOT_SUPPORTED;
	s.state=State::Reserved;
	s.tag={b.owner,b.context,0,0};
	s.count=b.count;
	for (unsigned i=0;i<s.count;++i) s.slots[i]={b.targets[i],0};
	const auto rc=s.count==1 ? sOwner.reserve(sOwner.cookie,g,s.layout,s.memory)
		:sOwner.reservePool(sOwner.cookie,g,s.layout,s.count,s.memory);
	if (rc!=B_OK) return lose(rc);
	if (!s.validStorage() || !valid(g) || !s.initialize()) return lose(B_BAD_DATA);
	return valid(g) ? B_OK:lose(B_NOT_ALLOWED);
}
status_t submit(uint64_t g,const AvcIdrQueue::Frame& f,const AvcMfx& state,const uint8_t* nal)
{
	Guard lock;
	if (s.state!=State::Reserved && (sOwner.single || s.state!=State::Visible)) return B_BUSY;
	const unsigned slot=s.find(f.target);
	if (f.owner!=s.tag.owner || f.context!=s.tag.context || slot==s.count
		|| g!=sOwner.epoch) return B_NOT_ALLOWED;
	if (!nal || !f.sequence || f.sequence!=s.tag.sequence+1 || sSerial==UINT64_MAX)
		return B_BAD_VALUE;
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	if (!s.follows(f)) return B_BAD_DATA;
	const unsigned reference=f.reference ? s.selected:s.count;
	if (s.layout.lowDelay && !avcReferenceMap(s.layout,s.memory,s.count,slot,reference,false))
		return lose(B_BAD_DATA);
	auto& bits=s.memory.object[AvcLayout::Nal];
	auto& batch=s.memory.object[AvcLayout::Batch];
	auto& stamp=s.memory.object[AvcLayout::Stamp];
	const uint64_t serial=++sSerial;
	const unsigned words=AvcBatch::encode(s.layout,f,state,serial,
		reinterpret_cast<uint32_t*>(batch.cpu),batch.bytes/4);
	if (!words) return lose(B_BAD_DATA);
	memset(bits.cpu,0,bits.bytes);
	memcpy(bits.cpu,nal,f.bytes);
	memset(stamp.cpu,0,stamp.bytes);
	// Invalidate just this destination. Clear its padding and all shared
	// scratch before reuse. No previously completed target is overwritten.
	s.slots[slot].visible=0;
	for (unsigned i=0;i<AvcLayout::Count;++i) {
		const auto a=s.span(i,slot);
		if (i>=AvcLayout::Output && i<AvcLayout::Stamp) memset(a.cpu,0,a.bytes);
		if (!sync(a)) return lose(B_BAD_DATA);
	}
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	if (s.layout.lowDelay && !avcReferenceMap(s.layout,s.memory,s.count,slot,reference,true))
		return lose(B_BAD_DATA);
	s.selected=slot;
	s.poc=f.displayPoc;
	s.number=f.frameNum;
	s.pps=f.pps;
	s.frameBits=f.frameBits;
	s.weighted=f.weightedPred;
	s.tag={f.owner,f.context,f.sequence,f.target};
	s.state=State::Issued;
	const auto rc=sOwner.publish(sOwner.cookie,g,s.tag,serial,
		s.span(AvcLayout::Tables,slot).iova,s.layout.bo[AvcLayout::Batch].va,words*4);
	if (rc!=B_OK) return lose(rc);
	return valid(g) ? B_OK:lose(B_NOT_ALLOWED);
}
status_t wait(uint64_t g,const VideoTag& tag,uint64_t ns,VideoCompletion& out)
{
	Guard lock;
	if (s.state!=State::Issued || !tag.equals(s.tag) || g!=sOwner.epoch
		|| ns>250000000) return B_BAD_VALUE;
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	VcsRetirement r{};
	const auto rc=sOwner.poll(sOwner.cookie,g,tag,sSerial,ns,r);
	if (rc!=B_OK) return lose(rc);
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	if (!r.tag.equals(tag) || r.serial!=sSerial) return lose(B_BAD_DATA);
	out={tag,RENKU_VLD_PENDING};
	if (!r.complete) return B_OK;
	if (!r.idle || !r.statusRead || r.hcpRoot || r.hasAvp()) return lose(B_BAD_DATA);
	if (r.mfxErrors) {
		out.result=RENKU_VLD_RETIRED_ERROR;
		lose(B_BAD_DATA);
		return B_OK;
	}
	const auto& stamp=s.memory.object[AvcLayout::Stamp];
	if (!sync(stamp) || *reinterpret_cast<const volatile uint64_t*>(stamp.cpu)!=sSerial
		|| !sync(s.span(AvcLayout::Output,s.selected))
		|| (s.layout.lowDelay && !sync(s.span(AvcLayout::Mv,s.selected)))) return lose(B_BAD_DATA);
	if (!valid(g)) return lose(B_NOT_ALLOWED);
#ifdef N150_DESKTOP_SESSION
	if (sChain) {
		const auto* sample=sChain->visible(sSerial);
		if (!sample) return lose(B_BAD_DATA);
#ifdef __HAIKU__
		// Record every test picture and then sparse samples during
		// playback. This is completion, not a decoded-pixel verdict.
		if (tag.sequence<=16 || !(tag.sequence%120))
			dprintf("N150_VCS_SAMPLE gen=%llu file=%lu seq=%llu target=%lu serial=%llu id=%lu csb=%lu "
				"el=%08lx mfx=%08lx conceal=%08lx width=%lu height=%lu\n",
				(unsigned long long)g,(unsigned long)(tag.owner>>32),(unsigned long long)tag.sequence,
				(unsigned long)tag.target,(unsigned long long)sample->serial,(unsigned long)sample->id,
				(unsigned long)sample->cursor,(unsigned long)sample->status,(unsigned long)sample->error,
				(unsigned long)sample->conceal,(unsigned long)s.layout.width,(unsigned long)s.layout.height);
#endif
	}
#endif
	s.slots[s.selected].visible=tag.sequence;
	s.state=State::Visible;
	out.result=RENKU_VLD_VISIBLE;
	return B_OK;
}
status_t view(uint64_t g,const VideoTag& tag,VideoView& out)
{
	Guard lock;
	const unsigned slot=s.find(tag.target);
	if ((s.state!=State::Visible && s.state!=State::Issued) || g!=sOwner.epoch
		|| tag.owner!=s.tag.owner || tag.context!=s.tag.context || slot==s.count
		|| !tag.sequence || s.slots[slot].visible!=tag.sequence) return B_BAD_VALUE;
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	const auto a=s.span(AvcLayout::Output,slot);
	out={tag,a.cpu,a.bytes,size_t(s.layout.pitch)*s.layout.uvRows,s.layout.pitch,true};
	return B_OK;
}
status_t unbind(uint64_t g,uint64_t owner,uint64_t context)
{
	Guard lock;
	// An unsuccessful concurrent bind can never release another context.
	// MediaSession::release also runs after a failed bind.
	if (s.state==State::Empty || owner!=s.tag.owner || context!=s.tag.context) return B_OK;
	if (!g || g!=sOwner.epoch) return B_NOT_ALLOWED;
	const auto rc=sOwner.retireAndDrop(sOwner.cookie,g);
	if (rc!=B_OK) return lose(rc);
	s={};
	return B_OK;
}
status_t moduleOps(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 AVC");
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const bool busy=sOwner.epoch || s.state!=State::Empty;
	mutex_unlock(&sLock);
	if (busy) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
}
status_t attachVcsOwner(const VcsOwner& owner,VcsContinuation* chain)
{
	Guard lock;
	if (sOwner.epoch || s.state!=State::Empty) return B_BUSY;
	if (!owner.cookie || !owner.epoch || owner.epoch<sLastEpoch || !owner.held
		|| (owner.lowDelay && (owner.single || !owner.reservePool))
		|| (owner.hcp ? owner.reserve || owner.reservePool || owner.single || owner.lowDelay:!owner.reserve)
		|| !owner.publish || !owner.poll || !owner.retireAndDrop
		|| !owner.held(owner.cookie,owner.epoch,nullptr)) return B_NOT_ALLOWED;
#ifdef N150_DESKTOP_SESSION
	// A new engine cookie alone cannot reopen a spent generation. Only
	// the exact in-kernel continuation, acknowledged by BCS, can do so.
	if (owner.epoch==sLastEpoch) {
		if (!chain || chain!=sChain || !chain->ready(owner.epoch)
			|| chain->last()!=sSerial || (!owner.lowDelay && !owner.hcp)) return B_NOT_ALLOWED;
	} else if (chain && (chain->last() || !owner.lowDelay || owner.hcp)) return B_NOT_ALLOWED;
	sChain=chain;
#else
	if (chain || owner.epoch==sLastEpoch) return B_NOT_ALLOWED;
#endif
	sOwner=owner;
	sLastEpoch=owner.epoch;
	return B_OK;
}
#ifdef N150_DESKTOP_SESSION
const VcsEviction* VcsContinuation::visibleHcp(void* cookie,uint64_t e,uint64_t serial)
{
	return visibleCodec(cookie,e,serial,false);
}
const VcsEviction* VcsContinuation::visibleAvp(void* cookie,uint64_t e,uint64_t serial)
{
	return visibleCodec(cookie,e,serial,true);
}
const VcsEviction* VcsContinuation::visibleCodec(void* cookie,uint64_t e,uint64_t serial,bool isAvp)
{
	Guard lock;
	if (!hcp || avp!=isAvp || !backing || avp!=backing->avp() || this!=sChain || sSuspended || !e || e!=sOwner.epoch
		|| !sOwner.hcp || !cookie || cookie!=sOwner.cookie || s.state!=State::Empty
		|| serial!=sSerial+1 || !accepts(serial)) return nullptr;
	visibleSerial=sSerial=serial;
	return &observed;
}
bool suspendVcsOwner(void* cookie,uint64_t e,uint64_t serial,bool suspend)
{
	Guard lock;
	if (!e || e!=sOwner.epoch || cookie!=sOwner.cookie || sSuspended==suspend
		|| !sOwner.lowDelay || sOwner.hcp || sOwner.single || !serial || serial!=sSerial
		|| s.state!=State::Empty || !sOwner.held(cookie,e,nullptr)) return false;
	sSuspended=suspend;
	return true;
}
#endif
status_t detachVcsOwner(void* cookie,uint64_t epoch)
{
	Guard lock;
	if (!epoch || cookie!=sOwner.cookie || epoch!=sOwner.epoch) return B_NOT_ALLOWED;
	if (s.state!=State::Empty) return B_BUSY;
	sOwner={};
	sSuspended=false;
	return B_OK;
}
}
n150_media::VideoEngine gN150VideoEngine={
	{RENKU_N150_VCS_IDR,B_KEEP_LOADED,n150_media::moduleOps},
	n150_media::generation,n150_media::bind,n150_media::submit,
	n150_media::wait,n150_media::view,n150_media::unbind,n150_media::lowDelay
};
