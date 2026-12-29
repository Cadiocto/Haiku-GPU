// SPDX-License-Identifier: MIT
// Inject CPU-decoded Tile Y at poll. No device, DMA or gate activation.
#include "NativeHevcEngine.h"
namespace vcs {
using namespace n150_media;
using A=HevcAddresses;
using E=NativeHevcEngine;
#include "control.inc"
struct alignas(4096) Page { uint8_t bytes[4096]; };
static std::vector<Page> pool[32+2*RENKU_VLD_MAX_TARGETS];
static unsigned published,waited,checks,inter,failures,words;
static E* engine;
static E::Memory image;
static VideoTag tag;
static const uint64_t base=UINT64_C(0x7654321000000000);
static bool issued,complete;
enum Fault { None,Denied,BadTable,BadBatch,BadBits,Ready,RootDrift,PacketDrift,PadDrift,EarlyStamp,Publish,Revoked,Poll,Tag,
	Serial,Idle,NoRead,NoStatus,HcpError,Conceal,MfxError,HcpTag,HcpSerial,
	HcpRoot,HcpRead,Eviction,Stamp,Drop,End };
static Fault fault;

static bool held(void* p,uint64_t g,const AvcMemory* mem)
{
	return g==epoch && p==&image && !mem && !(issued && fault==Revoked);
}
static bool pinned(void*,uint64_t,const E::Memory& m)
{
	return fault!=Denied && m.vm.root==image.vm.root && m.vm.cpu==image.vm.cpu;
}
static bool sync(void*,uint64_t,uint8_t* cpu,size_t n)
{
	assert(cpu && n && n%4096==0);
	if ((fault==BadTable && cpu==reinterpret_cast<uint8_t*>(image.vm.cpu))
		|| (fault==BadBatch && cpu==image.cpu[A::Batch])
		|| (fault==BadBits && cpu==image.cpu[A::Nal])) cpu[n==4096 ? 4:0]^=1;
	return true;
}
static bool ready(void*,uint64_t,uint64_t root,uint64_t serial)
{
	assert(!issued && root==image.vm.root && serial==base+tag.sequence);
	if (fault==RootDrift) image.vm.cpu[0]^=1;
	if (fault==PacketDrift) image.cpu[A::Batch][80]^=1;
	if (fault==PadDrift) image.cpu[A::Nal][image.vm.memory[A::Nal].bytes-1]^=1;
	if (fault==EarlyStamp) image.cpu[A::Stamp][7]=1;
	return fault!=Ready;
}
static status_t publish(void*,uint64_t g,const VideoTag& t,uint64_t serial,uint64_t root,
	uint32_t va,uint32_t bytes)
{
	assert(g==epoch && t.equals(tag) && serial==base+t.sequence && root==image.vm.root);
	assert(!issued && va==0x201000 && bytes<=4096);
	issued=true;
	complete=false;
	if (fault==Publish) return B_BAD_DATA;
	if (fault!=None) return B_OK;
	const auto& f=*session->front();
	const auto* b=reinterpret_cast<const uint32_t*>(image.cpu[A::Batch]);
	unsigned at=0;
	const auto consume=[&](const auto& a) {
		assert(!memcmp(b+at,&a,sizeof(a)));
		at+=sizeof(a)/4;
	};
	consume(beginPacket);
	auto mode=G12::HCP_PIPE_MODE_SELECT_CMD{};
	mode.DW1.PrefetchDisable=bits==10;
	consume(mode);
	consume(waitPacket);
	consume(f.surface);
	consume(f.refSurface);
	consume(f.addresses.pipe);
	consume(f.addresses.indirect);
	consume(f.qm);
	consume(f.picture);
	consume(f.slice);
	if (f.refCount) consume(f.ref);
	consume(f.bsd);
	uint32_t trailer[sizeof(endPacket)/4];
	memcpy(trailer,endPacket,sizeof(trailer));
	trailer[6]=f.addresses.spans[A::Stamp].va;
	trailer[8]=serial;
	trailer[9]=serial>>32;
	consume(trailer);
	assert(at*4==bytes);
	for (unsigned i=at;i<1024;++i) assert(!b[i]);
	assert(!memcmp(image.cpu[A::Nal],session->nal(),f.bytes));
	for (unsigned i=f.bytes;i<image.vm.memory[A::Nal].bytes;++i) assert(!image.cpu[A::Nal][i]);
	for (unsigned i=0;i<f.refCount;++i) {
		const auto& r=f.references[i];
		const auto* mv=image.cpu[A::Col0+2*i];
		assert(*reinterpret_cast<const uint64_t*>(mv)==base+r.sequence);
		++inter;
	}
	assert(!*reinterpret_cast<const uint64_t*>(image.cpu[A::Stamp]));
	++published;
	words+=at;
	return B_OK;
}
static status_t poll(void*,uint64_t g,const VideoTag& t,uint64_t serial,uint64_t ns,VcsRetirement& r)
{
	assert(issued && !complete && g==epoch && t.equals(tag) && serial==base+t.sequence);
	if (fault==Poll) return B_BAD_DATA;
	r={t,serial,unsigned(fault==MfxError),ns!=0,ns && fault!=Idle,ns && fault!=NoRead};
	if (!ns) return B_OK;
	if (fault==Tag) ++r.tag.target;
	if (fault==Serial) ++r.serial;
	complete=true;
	if (fault==None) {
		assert(image.vm.memory[A::Output].bytes>=readback::tiles.size());
		memcpy(image.cpu[A::Output],readback::tiles.data(),readback::tiles.size());
	}
	memcpy(image.cpu[A::Mv],&serial,sizeof(serial));
	if (fault==Stamp) serial^=UINT64_C(1)<<32;
	memcpy(image.cpu[A::Stamp],&serial,sizeof(serial));
	return B_OK;
}
static bool status(void*,uint64_t,E::Status& h)
{
	assert(issued && complete);
	h={tag,image.vm.root,base+tag.sequence,unsigned(fault==HcpError),
		unsigned(fault==Conceal),fault!=HcpRead,fault!=Eviction};
	if (fault==HcpTag) ++h.tag.sequence;
	if (fault==HcpRoot) h.root+=4096;
	if (fault==HcpSerial) ++h.serial;
	issued=false;
	return fault!=NoStatus;
}
static status_t release(void*,uint64_t)
{
	if (fault==Drop) return B_BUSY;
	issued=complete=false;
	return B_OK;
}
static E::Owner owner()
{
	return {{&image,epoch,held,nullptr,publish,poll,release},pinned,sync,ready,status,bits==10};
}
static void bind()
{
	engine=new E(*session,owner());
}
static void errors(const renku_vld_control& raw)
{
	for (unsigned i=1;i<End;++i) {
		Queue q(binding,backup,sizeof(backup));
		assert(q.stage(raw,epoch,copyIn)==Result::Staged);
		fault=Fault(i);
		E e(q,owner());
		const auto rc=e.submit(image,base+tag.sequence);
		if (fault<=Revoked) assert(rc!=B_OK);
		else {
			assert(rc==B_OK);
			VideoCompletion out{};
			if (fault==Drop) assert(e.close()==B_BUSY && q.front());
			else if (fault==HcpError || fault==Conceal || fault==MfxError) {
				assert(e.wait(tag,1,out)==B_OK && out.result==RENKU_VLD_RETIRED_ERROR && !q.front());
			} else assert(e.wait(tag,1,out)!=B_OK && q.front());
		}
		assert(e.submit(image,base+tag.sequence+1)==B_BUSY);
		fault=None;
		assert(e.close()==B_OK && !q.front() && !issued);
		++failures;
	}
}
static void submit(const HevcPrivateVm::Image& vm,const renku_vld_control& raw)
{
	const auto& f=*session->front();
	const auto& t=f.ticket;
	tag={t.owner,t.context,t.output.sequence,t.output.target};
	image={};
	image.vm=vm;
	for (unsigned i=0;i<f.addresses.count;++i) {
		const auto& m=vm.memory[i];
		const unsigned id=m.slot==A::none ? i:32+2*m.slot+i%2;
		pool[id].resize(m.bytes/4096);
		image.cpu[i]=pool[id].data()->bytes;
	}
	if (seen==1 && binding.width==128) errors(raw);
	const auto reject=[&](auto& value,auto other) {
		const auto copy=value;
		value=other;
		assert(engine->submit(image,base+tag.sequence)==B_BAD_DATA && !issued);
		value=copy;
		++checks;
	};
	reject(image.cpu[A::Stamp],image.cpu[A::Output]);
	reject(image.cpu[A::Batch],reinterpret_cast<uint8_t*>(vm.cpu));
	reject(image.cpu[A::Deblock],image.cpu[A::Deblock]+1);
	reject(image.cpu[A::Nal],nullptr);
	reject(image.vm.ticket.output.poc,t.output.poc+1);
	for (unsigned i=0;i<2*f.refCount;++i) {
		reject(image.vm.memory[A::Ref0+i].iova,UINT64_C(0x6500000000));
		alignas(4096) static uint8_t other[4096];
		reject(image.cpu[A::Ref0+i],other);
	}
	assert(engine->submit(image,seen==1 ? 0:base+tag.sequence-1)==B_NOT_ALLOWED);
	assert(engine->submit(image,base+tag.sequence)==B_OK && issued);
	assert(engine->submit(image,base+tag.sequence)==B_BUSY);
}
static void wait(const Queue::Ticket& t)
{
	const auto row=binding.width*(bits==10 ? 2:1);
	LinearSurface out{readback::reference.size(),0,row*binding.height,
		binding.width,binding.height,row,row,bits==10};
	std::vector<uint8_t> pixels(out.bytes,0x55);
	const auto read=[&](VideoTag x) { return engine->read(x,out,pixels.data(),pixels.size()); };
	assert(tag.sequence==t.output.sequence && !read(tag));
	VideoCompletion result{};
	auto bad=tag;
	++bad.sequence;
	assert(engine->wait(bad,1,result)==B_BAD_VALUE);
	assert(engine->wait(tag,250000001,result)==B_BAD_VALUE);
	assert(engine->wait(tag,0,result)==B_OK && result.result==RENKU_VLD_PENDING);
	assert(issued && !read(tag) && session->front());
	assert(engine->wait(tag,1,result)==B_OK && result.result==RENKU_VLD_VISIBLE);
	assert(!issued && !session->front() && result.tag.equals(tag));
	assert(engine->wait(tag,1,result)==B_BAD_VALUE && !read(bad));
	out.p010=!out.p010;
	assert(!read(tag));
	out.p010=!out.p010;
	assert(!engine->read(tag,out,image.cpu[A::Ref0],image.vm.memory[A::Ref0].bytes));
	assert(read(tag) && pixels==readback::reference);
	++waited;
}
static void close()
{
	assert(engine->close()==B_OK && engine->close()==B_OK);
	delete engine;
	engine=nullptr;
	assert(published==seen && waited==seen && inter);
	printf("HCP VCS_OWNER frames=%u pending=%u refs=%u DWORD=%u rejects=%u faults=%u"
		" transport=fixture GPU=NOT_RUN\n",published,waited,inter,words,checks,failures);
}
}
