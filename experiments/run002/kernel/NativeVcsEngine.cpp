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
status_t NativeVcsBinding::start(NativeVcsBacking& b,const VcsColdOwner& cold)
{
	size_t bytes=0;
	const void* item=get_boot_item(RENKU_VCS_GRANT_ITEM,&bytes);
	if (!item || bytes!=sizeof(n150_vcs_grant)) return B_NOT_SUPPORTED;
	n150_vcs_grant gate{};
	memcpy(&gate,item,sizeof(gate));
	const auto lease=fHardware.prepare(b,cold,gate);
	return lease.cookie ? fProvider.attach(b,lease):B_NOT_ALLOWED;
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
uint64_t sLastEpoch=0,sSerial=0;
enum class State { Empty, Reserved, Issued, Visible, Lost };
struct Context {
	State state;
	VideoTag tag;
	AvcLayout layout;
	AvcMemory memory;
	status_t error;
} s{};

bool owns(uint64_t epoch,const AvcMemory* image=nullptr)
{
	return epoch && epoch==sOwner.epoch && sOwner.held(sOwner.cookie,epoch,image);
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
status_t bind(uint64_t g,const AvcIdrQueue::Binding& b)
{
	Guard lock;
	if (s.state!=State::Empty) return B_BUSY;
	if (!owns(g)) return B_NOT_ALLOWED;
	AvcLayout l{};
	if (!b.owner || !b.context || (b.context>>32)!=(b.owner>>32)
		|| b.count!=1 || !b.targets[0] || b.targets[0]==UINT32_MAX
		|| b.previous || !l.configure(b.width,b.height)) return B_BAD_VALUE;
	s.state=State::Reserved;
	s.tag={b.owner,b.context,0,b.targets[0]};
	s.layout=l;
	const auto rc=sOwner.reserve(sOwner.cookie,g,s.layout,s.memory);
	if (rc!=B_OK) return lose(rc);
	if (!s.memory.valid(l) || !valid(g) || !s.memory.initialize(l)) return lose(B_BAD_DATA);
	return valid(g) ? B_OK:lose(B_NOT_ALLOWED);
}
status_t submit(uint64_t g,const AvcIdrQueue::Frame& f,const AvcMfx& state,const uint8_t* nal)
{
	Guard lock;
	if (s.state!=State::Reserved && (sOwner.single || s.state!=State::Visible)) return B_BUSY;
	if (f.owner!=s.tag.owner || f.context!=s.tag.context || f.target!=s.tag.target
		|| g!=sOwner.epoch) return B_NOT_ALLOWED;
	if (!nal || !f.sequence || f.sequence!=s.tag.sequence+1 || sSerial==UINT64_MAX)
		return B_BAD_VALUE;
	if (!valid(g)) return lose(B_NOT_ALLOWED);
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
	// Clear all writable private surfaces before reuse so a truncated
	// decode cannot return the preceding frame or a previous owner's data.
	for (unsigned i=AvcLayout::Output;i<AvcLayout::Stamp;++i) {
		const auto& a=s.memory.object[i];
		memset(a.cpu,0,a.bytes);
	}
	for (const auto& a:s.memory.object) if (!sync(a)) return lose(B_BAD_DATA);
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	s.tag.sequence=f.sequence;
	s.state=State::Issued;
	const auto rc=sOwner.publish(sOwner.cookie,g,s.tag,serial,
		s.memory.object[AvcLayout::Tables].iova,s.layout.bo[AvcLayout::Batch].va,words*4);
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
	if (!r.idle || !r.statusRead) return lose(B_BAD_DATA);
	if (r.mfxErrors) {
		out.result=RENKU_VLD_RETIRED_ERROR;
		lose(B_BAD_DATA);
		return B_OK;
	}
	const auto& stamp=s.memory.object[AvcLayout::Stamp];
	if (!sync(stamp) || *reinterpret_cast<const volatile uint64_t*>(stamp.cpu)!=sSerial
		|| !sync(s.memory.object[AvcLayout::Output])) return lose(B_BAD_DATA);
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	s.state=State::Visible;
	out.result=RENKU_VLD_VISIBLE;
	return B_OK;
}
status_t view(uint64_t g,const VideoTag& tag,VideoView& out)
{
	Guard lock;
	if (s.state!=State::Visible || !tag.equals(s.tag) || g!=sOwner.epoch) return B_BAD_VALUE;
	if (!valid(g)) return lose(B_NOT_ALLOWED);
	const auto& a=s.memory.object[AvcLayout::Output];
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
		mutex_init(&sLock,"n150 AVC IDR");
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
status_t attachVcsOwner(const VcsOwner& owner)
{
	Guard lock;
	if (sOwner.epoch || s.state!=State::Empty) return B_BUSY;
	if (!owner.cookie || !owner.epoch || owner.epoch<=sLastEpoch || !owner.held
		|| !owner.reserve || !owner.publish || !owner.poll || !owner.retireAndDrop
		|| !owner.held(owner.cookie,owner.epoch,nullptr)) return B_NOT_ALLOWED;
	sOwner=owner;
	sLastEpoch=owner.epoch;
	return B_OK;
}
status_t detachVcsOwner(void* cookie,uint64_t epoch)
{
	Guard lock;
	if (!epoch || cookie!=sOwner.cookie || epoch!=sOwner.epoch) return B_NOT_ALLOWED;
	if (s.state!=State::Empty) return B_BUSY;
	sOwner={};
	return B_OK;
}
}
n150_media::VideoEngine gN150VideoEngine={
	{RENKU_N150_VCS_IDR,B_KEEP_LOADED,n150_media::moduleOps},
	n150_media::generation,n150_media::bind,n150_media::submit,
	n150_media::wait,n150_media::view,n150_media::unbind
};
