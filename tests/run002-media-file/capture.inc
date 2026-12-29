// SPDX-License-Identifier: MIT
// Reuse the VA capture's payloads, tiled CPU fixture and independent
// linear reference. Only file-generated owner/context replace mock IDs.
#include <vector>
namespace fileCapture {
using namespace transport;
NativeVtdImage vtd;
NativeVcsBacking::Pool plan{};
uint64_t root0=0,context=0;
unsigned submitted=0;
const uint8_t* tiles=nullptr;
size_t bytes=0;
VideoTag tag{};
bool finished=false;
const char* trial=getenv("N150_MEDIA_FILE_FAULT");
bool test(const char* x) { return trial && !strcmp(trial,x); }
void fill()
{
	assert(model.signaled && model.issued && !model.pinned && bytes<=plan.hcp.picture);
	const unsigned slot=(submitted-1)%3;
	memcpy(areas[L::Output].cpu+slot*plan.hcp.picture,tiles,bytes);
	areas[L::Mv].cpu[slot*plan.hcp.mv]=submitted;
}
void bind(HevcHcp::Binding x)
{
	pool::enabled=true;
	const auto aw=VtdAw::Three;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	assert(NativeVcsBacking::desktopPlan(true,plan));
	assert(storage.extend(d,maps,0,plan)==B_OK);
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
	active=evicted=true;
	AvcMemory memory{};
	L layout{};
	assert(layout.configure(plan.width,plan.height,true));
	assert(storage.borrowPool(epoch,layout,plan.targets,memory)==B_OK);
	root0=memory.object[L::Tables].iova;
	assert(storage.giveBack(epoch,retired)==B_OK);
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	bootBytes=sizeof(n150_vcs_grant);
	auto l=cold();
	l.prediction=true;
	transport::start(l,x.profile,3840,2160);
	auto limits=make(RENKU_VLD_LIMITS);
	assert(issue(limits)==B_OK && limits.out.profiles==x.profile && !references && !claims);
	auto q=make(RENKU_VLD_BIND);
	auto& b=q.in;
	b.width=x.width;
	b.height=x.height;
	b.profile=x.profile;
	b.count=x.count;
	b.bytes=x.count*4;
	b.address=uintptr_t(x.targets);
	assert(limits.out.owner==b.owner);
	for (unsigned i=0;i<8;++i) {
		auto bad=q;
		auto& z=bad.in;
		switch (i) {
			case 0: ++z.owner; break;
			case 1: ++z.context; break;
			case 2: z.profile=RENKU_AVC_HIGH_IP; break;
			case 3: z.profile=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10; break;
			case 4: ++z.width; break;
			case 5: z.count=2; z.bytes=8; break;
			case 6: z.count=21; z.bytes=84; break;
			case 7: z.address=UINT64_MAX; break;
		}
		assert(issue(bad)!=B_OK && !references && !claims);
	}
	if (test("drift")) {
		--offer.targets;
		query(0,B_NOT_ALLOWED);
		++offer.targets;
		assert(issue(q)==B_FILE_ERROR && !claims);
		finished=true;
		return;
	}
	if (test("claim") || test("enter")) {
		denyClaim=test("claim");
		denyEnter=test("enter");
		assert(issue(q)==B_NOT_ALLOWED && claimed && !references && !model.issued);
		finished=true;
		return;
	}
	assert(issue(q)==B_OK && references==1 && claimed && q.out.context==b.owner+1);
	assert(!gN150VideoEngine.generation(&gN150RenderService));
	context=q.out.context;
	query(RENKU_N150_CODEC_HCP_IP_ONLY);
	fillVideo=fill;
}
void submit(renku_vld_control q,const uint8_t* source,size_t size)
{
	if (finished) return;
	auto& x=q.in;
	x.owner=UINT64_C(9)<<32;
	x.context=context;
	for (unsigned i=0;i<4;++i) {
		auto bad=q;
		if (i==0) ++bad.in.owner;
		if (i==1) ++bad.in.context;
		if (i==2) ++bad.in.sequence;
		if (i==3) bad.in.address=UINT64_MAX;
		assert(issue(bad)!=B_OK && !model.attached);
	}
	if (submitted) {
		auto old=make(RENKU_VLD_WAIT,context);
		old.in.target=tag.target;
		old.in.sequence=tag.sequence;
		assert(issue(old)==B_OK && old.out.result==RENKU_VLD_VISIBLE);
	}
	tiles=source;
	bytes=size;
	const auto now=model.now;
	model={};
	model.now=now;
	model.expectedRoot=root0+(submitted%3)*plan.hcp.tables;
	model.expectedId=++submitted;
	model.expectedSerial=serial+1;
	const auto* parts=reinterpret_cast<const renku_vld_part*>(x.address);
	const auto* pic=reinterpret_cast<const uint8_t*>(parts[0].address);
	model.breadcrumb=((pic[557]&16) ? HevcBatch::idrWords:HevcBatch::pWords)-6;
	auto again=q;
	if (test("copyin")) {
		revokeOnCopy=reinterpret_cast<const void*>(parts[2].address);
		assert(issue(q)==B_NOT_ALLOWED && !model.issued && !granted);
		revokeOnCopy=nullptr;
		submitted=0;
		finished=true;
		return;
	}
	if (test("copyout")) {
		denyCopy=&q;
		assert(issue(q)==B_BAD_DATA && model.issued);
		denyCopy=nullptr;
		assert(issue(again)==B_FILE_ERROR && submitted==1);
		finished=true;
		return;
	}
	assert(issue(q)==B_OK && model.issued && serial==model.expectedSerial);
	assert(issue(again)==B_BUSY);
	if (submitted>1) {
		auto old=make(RENKU_VLD_WAIT,context);
		old.in.target=tag.target;
		old.in.sequence=tag.sequence;
		assert(issue(old)==B_BAD_VALUE);
	}
	tag={x.owner,x.context,x.sequence,x.target};
}
void wait(const uint8_t* reference,size_t size)
{
	if (finished) return;
	auto q=make(RENKU_VLD_WAIT,context);
	q.in.target=tag.target;
	q.in.sequence=tag.sequence;
	if (test("revoke")) {
		granted=false;
		assert(issue(q)==B_NOT_ALLOWED);
		query(0,B_NOT_ALLOWED);
		finished=true;
		return;
	}
	auto read=q;
	read.in.op=RENKU_VLD_READ;
	std::vector<uint8_t> pixels(size+32,0xad);
	read.in.address=uintptr_t(pixels.data()+16);
	read.in.bytes=size;
	assert(issue(read)==B_BUSY);
	auto pending=q;
	assert(issue(pending)==B_OK && pending.out.result==RENKU_VLD_PENDING);
	q.in.timeout_ns=UINT64_MAX;
	assert(issue(q)==B_OK && q.out.result==RENKU_VLD_VISIBLE);
	assert(!model.attached && model.stopped && model.unbinds==1 && !model.pinned);
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	auto overlap=read;
	overlap.in.address=uintptr_t(&overlap);
	assert(issue(overlap)==B_BAD_VALUE);
	auto shortRead=read;
	--shortRead.in.bytes;
	assert(issue(shortRead)==B_BAD_VALUE);
	assert(issue(read)==B_OK && read.out.bytes==size);
	assert(!memcmp(reference,pixels.data()+16,size));
	for (unsigned i=0;i<16;++i) assert(pixels[i]==0xad && pixels[size+16+i]==0xad);
}
void close()
{
	if (test("give")) denyGive=1;
	else if (test("drain")) denyGive=2;
	else if (!finished) {
		auto q=make(RENKU_VLD_UNBIND,context);
		assert(issue(q)==B_OK && !claimed && !references);
		auto limits=make(RENKU_VLD_LIMITS);
		assert(issue(limits)==B_FILE_ERROR && claims==1);
	}
	finish(submitted);
	assert(!model.attached && !model.pinned && storage.releasable());
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	finishGate(false);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
	active=false;
	dropped=true;
	assert(vtd.discard()==B_OK && storage.discard()==B_OK);
	if (trial) printf("PASS render ioctl fault=%s loaded=%u VCS=NOT_RUN\n",trial,submitted);
}
}
void nativeHcpBind(HevcHcp::Binding x) { fileCapture::bind(x); }
void nativeHcpSubmit(renku_vld_control q,const uint8_t* src,size_t size) { fileCapture::submit(q,src,size); }
void nativeHcpWait(const uint8_t* src,size_t size) { fileCapture::wait(src,size); }
void nativeHcpClose() { fileCapture::close(); }
