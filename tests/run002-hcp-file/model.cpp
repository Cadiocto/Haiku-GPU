// SPDX-License-Identifier: MIT
// Reuse the host register model and its delegated client. This translation
// unit has no FFmpeg or libva headers. Never change a VA request or reply.
#define main runOtherQueueTests
#include "../run002-vcs-owner/main.cpp"
#undef main
#include <cstdarg>
#include <unistd.h>
#include <vector>

namespace {
NativeVtdImage vtd;
NativeVcsBacking::Pool plan{};
HevcStorage layout{};
uint64_t root0;
unsigned depth,width,height,submitted,queries,limits,waits,reads;
bool reading=false;
uint8_t* snapshotBytes=nullptr;
unsigned allocations=0,releases=0;
int original=-1,duplicate=-1;
std::vector<uint8_t> pixels;
const char* caseName;
bool test(const char* x) { return !strcmp(caseName,x); }
void fill()
{
	assert(model.signaled && model.issued && !model.pinned);
	assert(fread(pixels.data(),1,pixels.size(),stdin)==pixels.size());
	const unsigned at=(submitted-1)%3;
	auto* out=areas[L::Output].cpu+at*plan.hcp.picture;
	areas[L::Mv].cpu[at*plan.hcp.mv]=submitted;
	const unsigned pitch=width*(depth==10 ? 2:1);
	for (unsigned p=0;p<2;++p) {
		const auto* src=pixels.data()+p*pitch*height;
		auto* dst=out+p*layout.pitch*layout.uvRows;
		for (unsigned y=0;y<(height>>p);++y) for (unsigned x=0;x<pitch;x+=16) {
			const auto offset=y/32*layout.pitch*32+(x/16)*512+(y%32)*16;
			memcpy(dst+offset,src+y*pitch+x,pitch-x<16 ? pitch-x:16);
		}
	}
}
void openModel()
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
	L avc{};
	assert(avc.configure(plan.width,plan.height,true));
	assert(storage.borrowPool(epoch,avc,plan.targets,memory)==B_OK);
	root0=memory.object[L::Tables].iova;
	assert(storage.giveBack(epoch,retired)==B_OK);
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	bootBytes=sizeof(n150_vcs_grant);
	auto l=cold();
	l.prediction=true;
	const unsigned requested=depth==10 ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
	const unsigned both=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
	transport::start(l,test("profile") ? both^requested:test("both") ? both:requested,3840,2160);
	if (test("empty")) transport::offer.caps.codecs=0;
	fillVideo=fill;
}
}
// Only track the exact-size staging allocation during the render ioctl.
// Other allocations belong to FFmpeg, libva, the model and the decoder.
extern "C" void* __real_malloc(size_t);
extern "C" void __real_free(void*);
extern "C" void* __wrap_malloc(size_t n)
{
	auto* ptr=__real_malloc(n);
	if (reading && n==pixels.size()) {
		assert(ptr && !snapshotBytes && !allocations++);
		snapshotBytes=static_cast<uint8_t*>(ptr);
	}
	return ptr;
}
static void checkErased()
{
	assert(snapshotBytes && !releases);
	for (size_t i=0;i<pixels.size();++i) assert(!snapshotBytes[i]);
}
extern "C" void __wrap_free(void* ptr)
{
	if (ptr && ptr==snapshotBytes) {
		assert(!reading);
		checkErased();
		++releases;
		snapshotBytes=nullptr;
	}
	__real_free(ptr);
}
extern "C" int __real_avpriv_open(const char*,int,...);
extern "C" int __wrap_avpriv_open(const char* path,int flags,...)
{
	if (strcmp(path,"/dev/misc/n150_render")) {
		assert(!(flags&O_CREAT));
		return __real_avpriv_open(path,flags);
	}
	assert(original<0 && flags==O_RDWR);
	original=open("/dev/null",flags);
	assert(original>=0);
	openModel();
	return original;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(original>=0 && fd!=original && fcntl(fd,F_GETFD)==FD_CLOEXEC);
	if (duplicate<0) duplicate=fd;
	assert(fd==duplicate);
	va_list ap;
	va_start(ap,op);
	status_t rc=B_BAD_DATA;
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* c=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*c));
		++queries;
		if (test("revoke") && queries==2) transport::granted=false;
		rc=transport::hooks->control(transport::fd,op,c,sizeof(*c));
		if (rc==B_OK) assert(c->codecs==(test("empty") ? 0u:RENKU_N150_CODEC_HCP_IP_ONLY));
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		const auto& x=q->in;
		if (x.op==RENKU_VLD_LIMITS) ++limits;
		if (x.op==RENKU_VLD_BIND) {
			assert(x.profile==(depth==10 ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN));
			assert(x.count>=3 && x.count<=20 && !transport::claims);
			width=x.width;
			height=x.height;
			assert(HevcStorage::plan(width,height,depth,6,layout));
			pixels.resize(width*height*(depth==10 ? 6:3)/2);
		}
		if (x.op==RENKU_VLD_SUBMIT) {
			assert(x.count==3 && x.profile==(depth==10 ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN));
			const auto now=model.now;
			model={};
			model.now=now;
			model.expectedRoot=root0+(submitted%3)*plan.hcp.tables;
			model.expectedId=++submitted;
			assert(x.sequence==submitted);
			model.expectedSerial=transport::serial+1;
			const auto* parts=reinterpret_cast<const renku_vld_part*>(x.address);
			const auto* pic=reinterpret_cast<const uint8_t*>(parts[0].address);
			model.breadcrumb=((pic[557]&16) ? HevcBatch::idrWords:HevcBatch::pWords)-6;
			if (test("lost")) transport::denyCopy=q;
		}
		if (x.op==RENKU_VLD_WAIT) ++waits;
		reading=x.op==RENKU_VLD_READ;
		if (reading) ++reads;
		rc=transport::issue(*q);
		if (reading) checkErased();
		reading=false;
		transport::denyCopy=nullptr;
		if (x.op==RENKU_VLD_SUBMIT) assert(model.issued);
	}
	va_end(ap);
	return rc==B_OK ? 0:-1;
}

void setupModel(unsigned bits,const char* scenario) { depth=bits; caseName=scenario; }
void compareRow(unsigned plane,unsigned y,const uint8_t* src)
{
	const unsigned row=width*(depth==10 ? 2:1);
	assert(plane<2 && y<(height>>plane));
	assert(!memcmp(src,pixels.data()+(height*plane+y)*row,row));
}
void closeModel(unsigned frames)
{
	assert(original>=0 && duplicate>=0 && fcntl(original,F_GETFD)==-1 && fcntl(duplicate,F_GETFD)==-1);
	assert(queries==((test("empty") || test("ordinary")) ? 1u:test("revoke") ? 2u:3u));
	assert(limits==unsigned(!test("empty") && !test("ordinary") && !test("revoke")));
	assert(submitted==(test("lost") ? 1u:frames) && waits==frames && reads==frames);
	transport::finish(submitted);
	assert(!snapshotBytes && !reading && allocations==unsigned(frames!=0) && releases==allocations);
	if (frames) printf("PASS render readback snapshots=%u released=%u scrubbed=%u bytes=%zu\n",
		allocations,releases,reads,pixels.size());
	assert(!model.attached && !model.pinned && storage.releasable());
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	finishGate(false);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
	active=false;
	dropped=true;
	assert(vtd.discard()==B_OK && storage.discard()==B_OK);
	printf("PASS renku-hcp %s bits=%u %ux%u query=%u submit=%u wait=%u read=%u VCS=NOT_RUN\n",
		caseName,depth,width,height,queries,submitted,waits,reads);
}
