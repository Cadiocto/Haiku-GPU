// SPDX-License-Identifier: MIT
#include "../run002_job-fixture.inc"
#include "N150TiledRenderer.h"
#include "N150RenderAdapter.h"
#include "NativeRenderService.h"
#include <Drivers.h>
#include <team.h>
#include <cstdarg>
#include <cstdlib>
#include <fcntl.h>
#include <limits>
#include <vector>
#ifdef TL16_DESKTOP
#include "../run002-m2-desktop/meter.h"
#endif

using namespace n150_render;
void testDesktopDrawing(bool&,bool&,bool&,const unsigned&,const unsigned&,const unsigned&);
void testRotatedScroll(bool&,bool&,const unsigned&);
namespace {
constexpr int kFd=51;
device_hooks* hooks=nullptr;
void* session=nullptr;
unsigned references=0,opens=0,closes=0,allocations=0,deletes=0,attempts=0;
unsigned skipTile=0,corruptRead=0;
bool denySecond=false,blocked=false,failFree=false,waiting=false;
bool loseCopyAck=false,unknownCopy=false;
unsigned loseAt=0,deniedAllocations=0;
bool denySnapshot=false;
team_id currentTeam=53;
uint8_t* areas[2]{};
uint64_t handles[2]{};

status_t executeBlt(uint64_t client,const n150_render_blt* request,
	const void* source,void* destination)
{
	assert(session && references==1 && g && g->job && !blocked);
	++attempts;
	g->blt=g->nativeColorFill=true;
	g->done=false;
	auto& job=*g->job;
	auto& r=g->bltRequest;
	memcpy(&r,request,sizeof(r));
	const auto prepared=job.prepareBlt(client,r,source,destination);
	if (prepared==JobStatus::Exhausted) return B_BUSY;
	assert(prepared==JobStatus::Ready);
	const auto& ring=g->ring;
	const bool copy=r.operation==N150_RENDER_BLT_COPY;
	assert(ring[12]==(copy ? 0x50800008u:0x54300005u));
	assert((ring[13]&0xffff)==r.destinationPitch && ring[15]==(r.height<<16|r.width));
	assert(ring[16]==kCopyDestination.va+r.destinationOffset && !ring[17]);
	if (copy) assert(ring[19]==r.sourcePitch && ring[20]==kCopySource.va+r.sourceOffset && !ring[21]);
	else assert(ring[18]==r.color);
	assert(job.submit(client,g->ticks+90000)==JobStatus::Submitted);
	mockCompletion(false,skipTile!=attempts,skipTile!=attempts);
	Check check{};
	const auto result=job.poll(check);
	assert(!job.hasBorrowedSurface() && !g->ggtt && !g->area && !g->lease);
	if (skipTile==attempts) {
		assert(result==JobStatus::Mismatch);
		return B_BAD_DATA;
	}
	assert(result==JobStatus::Verified);
	return B_OK;
}
status_t query(uint32_t* state,int32_t* status)
{
	*state=blocked ? N150_RENDER_BACKEND_BLOCKED
		: waiting ? N150_RENDER_BACKEND_NOT_STARTED:N150_RENDER_BACKEND_READY;
	*status=blocked ? B_BUSY:B_OK;
	return B_OK;
}
n150_render_service_info service{{RENKU_N150_RENDER_SERVICE,0,nullptr},executeBlt,query};
}

area_id create_surface_area(const char*,void** p,unsigned,size_t n,unsigned,unsigned)
{
	assert(n==N150_RENDER_SURFACE_BYTES);
	for (int i=0;i<2;++i) {
		if (areas[i]) continue;
		if (i && denySecond) return B_NO_MEMORY;
		*p=areas[i]=new uint8_t[n];
		++allocations;
		return 71+i;
	}
	return B_BUSY;
}
status_t delete_surface_area(area_id id)
{
	assert(id>=71 && id<=72 && areas[id-71]);
	if (failFree) { failFree=false; return B_BUSY; }
	delete[] areas[id-71];
	areas[id-71]=nullptr;
	++deletes;
	return B_OK;
}
status_t get_module(const char* name,module_info** out)
{
	assert(!strcmp(name,RENKU_N150_RENDER_SERVICE));
	*out=&service.info;
	++references;
	return B_OK;
}
status_t put_module(const char* name)
{
	assert(references && !strcmp(name,RENKU_N150_RENDER_SERVICE));
	--references;
	return B_OK;
}
team_id team_get_current_team_id() { return currentTeam; }
status_t user_memcpy(void* dst,const void* src,size_t size) { memcpy(dst,src,size); return B_OK; }

extern "C" void* __real_malloc(size_t);
extern "C" void* __wrap_malloc(size_t n)
{
	// The ioctl driver allocates a fixed-size command for every control.
	if (!denySnapshot || n==sizeof(n150_render_command)) return __real_malloc(n);
	++deniedAllocations;
	return nullptr;
}

extern "C" int __wrap_open(const char* name,int flags,...)
{
	assert(!session && !strcmp(name,RENKU_N150_RENDER_DEVICE) && flags==O_RDWR);
	hooks=find_device(name+5);
	assert(hooks && hooks->open(name+5,flags,&session)==B_OK);
	++opens;
	return kFd;
}
extern "C" int __wrap_close(int fd)
{
	assert(fd==kFd && session && hooks->close(session)==B_OK);
	assert(hooks->free(session)==B_OK);
	session=nullptr;
	++closes;
	return 0;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==kFd && session && op==N150_RENDER_CONTROL);
	va_list args;
	va_start(args,op);
	auto* c=va_arg(args,n150_render_command*);
	const size_t size=va_arg(args,size_t);
	va_end(args);
	if (unknownCopy) assert(c->operation==N150_RENDER_FREE);
#ifdef TL16_DESKTOP
	m2meter::Sample measurement(*c);
#endif
	const auto result=hooks->control(session,op,c,size);
	if (result==B_OK && (loseCopyAck || (loseAt && attempts==loseAt))
		&& c->operation==N150_RENDER_COPY) {
		loseCopyAck=false;
		unknownCopy=true;
		return -1;
	}
	if (result==B_OK && c->operation==N150_RENDER_ALLOC)
		handles[areas[1]!=nullptr]=c->destination;
	if (result==B_OK && corruptRead && c->operation==N150_RENDER_READ
		&& c->destination==handles[corruptRead-1] && c->offset==N150_RENDER_CHUNK) {
		c->data[N150_RENDER_CHUNK-1]^=1;
		corruptRead=0;
	}
	return result==B_OK ? 0:-1;
}

namespace {
using Bytes=std::vector<uint8_t>;
constexpr uint32_t width=151,height=91,pitch=width*4+9;
Surface view(Bytes& p) { return {p.data(),p.size(),width,height,pitch}; }
Bytes pattern()
{
	Bytes pixels(height*pitch+17);
	for (size_t i=0;i<pixels.size();++i) pixels[i]=uint8_t((i*97)^(i>>3));
	return pixels;
}
// Deliberately independent per-pixel clipping. Snapshot before every scroll.
void reference(Surface d,int dx,int dy,Surface s,Rect r,uint8_t alpha)
{
	const Bytes before(s.pixels,s.pixels+s.bytes);
	for (int y=0;y<int(d.height);++y) for (int x=0;x<int(d.width);++x) {
		const int i=x-dx,j=y-dy;
		if (i<0 || j<0 || uint32_t(i)>=r.width || uint32_t(j)>=r.height) continue;
		const int a=r.x+i,b=r.y+j;
		if (a<0 || b<0 || a>=int(s.width) || b>=int(s.height)) continue;
		auto* dst=d.pixels+y*d.pitch+x*4;
		const auto* src=before.data()+b*s.pitch+a*4;
		if (alpha==255) memcpy(dst,src,4);
		else if (alpha) {
			for (int c=0;c<3;++c) dst[c]=uint8_t((dst[c]*(255-alpha)+src[c]*alpha+127)/255);
			dst[3]=0xff;
		}
	}
}
void clean()
{
	assert(!session && !areas[0] && !areas[1] && !references && opens==closes && allocations==deletes);
}

void scrollMatrix()
{
	// Nine shifts per dimension include both sides of each 64x32 tile
	// boundary. Check the entire odd-pitched allocation, including padding.
	unsigned ok=0,lost=0;
	const Rect all{0,0,width,height};
	for (int dx:{-65,-64,-63,-1,0,1,63,64,65}) {
		for (int dy:{-33,-32,-31,-1,0,1,31,32,33}) {
			const unsigned w=width-unsigned(std::abs(dx)),h=height-unsigned(std::abs(dy));
			const unsigned tiles=((w+63)/64)*((h+31)/32);
			Bytes expected=pattern();
			reference(view(expected),dx,dy,view(expected),all,255);
			for (unsigned fault=0;fault<=tiles;++fault) {
				Bytes actual=pattern();
				TiledRenderer renderer;
				assert(renderer.open());
				const auto start=attempts;
				loseAt=fault ? start+fault:0;
				denySnapshot=true;
				assert(renderer.copy(view(actual),dx,dy,view(actual),all));
				denySnapshot=false;
				const auto& c=renderer.counts();
				assert(!deniedAllocations && actual==expected);
				assert(attempts==start+(fault ? fault:tiles));
				assert(c.verifiedTiles==(fault ? fault-1:tiles));
				assert(c.verifiedTiles+c.cpuTiles==tiles && c.verifiedPixels+c.cpuPixels==w*h);
				assert(c.backendFailures==bool(fault) && unknownCopy==bool(fault));
				assert(renderer.active()==!fault && renderer.close());
				unknownCopy=false;
				loseAt=0;
				clean();
				if (fault) ++lost;
				else ++ok;
			}
		}
	}
	assert(ok==81 && lost==441 && attempts==1962 && g->writes==5*attempts);
	// Positive control for the allocation guard. Non-pixel aliases must
	// still snapshot the original bytes or leave the destination untouched.
	Bytes actual=pattern();
	TiledRenderer renderer;
	assert(renderer.open());
	Surface alias=view(actual);
	alias.pixels+=3; alias.bytes-=3;
	denySnapshot=true;
	assert(!renderer.copy(view(actual),1,1,alias,all));
	denySnapshot=false;
	assert(deniedAllocations==1 && actual==pattern() && attempts==1962 && renderer.close());
	clean();
	puts("PASS TL14 host scroll 81 shifts, 441 lost acknowledgements, 1962 model loads,"
		" exact pixels and padding, no full snapshot or replay, alias allocation failure atomic");
}

void clients()
{
	const char* name=RENKU_N150_RENDER_DEVICE+5;
	auto* const io=find_device(name);
	void* a=nullptr;
	void* b=nullptr;
	assert(io && io->open(name,O_RDONLY,&a)==B_NOT_ALLOWED && !a);
	assert(io->open(name,O_RDWR,&a)==B_OK && io->open(name,O_RDWR,&b)==B_OK && a!=b);
	n150_render_command c{};
	const auto run=[&](void* client) {
		return io->control(client,N150_RENDER_CONTROL,&c,sizeof(c));
	};
	const auto allocate=[&](void* client) {
		c={};
		c.version=N150_RENDER_VERSION;
		c.operation=N150_RENDER_ALLOC;
		c.size=N150_RENDER_SURFACE_BYTES;
		c.blt={1,0,1,64,32,0,256,0,0,0,N150_RENDER_SURFACE_BYTES,0,0};
		assert(run(client)==B_OK);
		return c.destination;
	};
	const auto first=allocate(a),second=allocate(b);
	assert(first && second && first!=second && references==2);
	c={}; c.version=N150_RENDER_VERSION; c.operation=N150_RENDER_READ;
	c.size=4; c.destination=first;
	assert(run(b)==B_ENTRY_NOT_FOUND);
	++currentTeam;
	assert(run(a)==B_NOT_ALLOWED);
	--currentTeam;
	assert(run(a)==B_OK);
	assert(io->close(a)==B_OK && run(a)==B_FILE_ERROR && io->free(a)==B_OK);
	c.destination=second;
	assert(run(b)==B_OK);
	assert(io->open(name,O_RDWR,&a)==B_OK && allocate(a)!=first);
	c={}; c.version=N150_RENDER_VERSION; c.operation=N150_RENDER_FREE; c.destination=first;
	assert(run(a)==B_ENTRY_NOT_FOUND);
	assert(io->close(a)==B_OK && io->free(a)==B_OK);
	assert(io->close(b)==B_OK && io->free(b)==B_OK);
	clean();
}
}

#ifdef TL16_DESKTOP
#include "../run002-m2-desktop/faults.inc"
#endif

int main(int argc,char** argv)
{
	Fake fake;
	g=&fake;
	CopyJob job(platform());
	g->job=&job;
#ifdef TL16_DESKTOP
	if (argc==2 && !strcmp(argv[1],"--m2-faults")) {
		m2Faults();
		return 0;
	}
	if (argc==4 && !strcmp(argv[1],"--m2-bench")) {
		extern void m2Bench(const char*,const char*);
		m2Bench(argv[2],argv[3]);
		assert(g->writes==5*attempts && g->deletes==attempts && attempts==m2meter::total.blits);
		clean();
		return 0;
	}
	if (argc==2 && !strcmp(argv[1],"--m2-desktop")) {
		extern void m2_run_desktop();
		m2_run_desktop();
		assert(g->writes==5*attempts && g->deletes==attempts);
		clean();
		printf("PASS tiled model LOADs=%u\n",attempts);
		return 0;
	}
#endif
	if (argc==2 && !strcmp(argv[1],"--rotated-scroll")) {
		testRotatedScroll(loseCopyAck,unknownCopy,attempts);
		clean();
		return 0;
	}
	if (argc==2 && !strcmp(argv[1],"--scroll")) {
		scrollMatrix();
		return 0;
	}
	assert(argc==1);
	const Rect region{-3,4,154,89};
	{
		TiledRenderer renderer;
		assert(renderer.open() && renderer.open() && opens==1 && allocations==2);
		Bytes actual=pattern(),expected=actual;
		for (int dx:{-26,0,9}) for (int dy:{-15,0,17}) {
			reference(view(expected),dx,dy,view(expected),region,255);
			assert(renderer.copy(view(actual),dx,dy,view(actual),region));
			assert(actual==expected && renderer.active());
		}
		// Different origins, dimensions and pitches in a common allocation.
		Surface sub{actual.data()+7,actual.size()-7,141,87,pitch-5};
		Surface subReference=sub; subReference.pixels=expected.data()+7;
		reference(view(expected),4,-3,subReference,region,255);
		assert(renderer.copy(view(actual),4,-3,sub,region) && actual==expected);
		const auto before=renderer.counts();
		for (const int alpha:{0,1,127,254}) {
			reference(view(expected),7,3,view(expected),region,uint8_t(alpha));
			assert(renderer.composite(view(actual),7,3,view(actual),region,uint8_t(alpha)));
			assert(actual==expected);
		}
		assert(renderer.counts().verifiedTiles==before.verifiedTiles && renderer.counts().cpuTiles>0);
		const uint32_t color=0xff556677;
		assert(renderer.fill(view(actual),{-5,3,140,110},color));
		for (uint32_t y=3;y<height;++y) for (uint32_t x=0;x<135;++x)
			memcpy(expected.data()+y*pitch+x*4,&color,4);
		assert(actual==expected && allocations==2 && !renderer.counts().backendFailures);
		const auto count=attempts;
		assert(renderer.fill(view(actual),{INT32_MIN,INT32_MIN,1,1},color));
		auto bad=view(actual); bad.bytes=1;
		assert(!renderer.copy(bad,0,0,view(actual),region));
		bad=view(actual); bad.pitch=UINT32_MAX;
		assert(!renderer.fill(bad,region,color));
		assert(actual==expected && attempts==count);
		assert(renderer.close() && renderer.close() && !renderer.open());
		assert(!renderer.fill(view(actual),region,color));
	}
	clean();
	// Service mismatch on a middle tile, then independent source/destination
	// corruption at readback. A disabled session never resubmits that tile.
	for (unsigned fault=0;fault<3;++fault) {
		Bytes actual=pattern(),expected=actual;
		TiledRenderer renderer;
		assert(renderer.open());
		const auto start=attempts;
		if (!fault) skipTile=start+3;
		else corruptRead=fault;
		reference(view(expected),9,7,view(expected),region,255);
		assert(renderer.copy(view(actual),9,7,view(actual),region));
		assert(!session && !renderer.active() && !renderer.open() && actual==expected);
		assert(attempts==start+(fault ? 1:3) && renderer.counts().verifiedTiles==(fault ? 0u:2u));
		assert(renderer.counts().backendFailures==1 && renderer.counts().cpuTiles>0);
		assert(renderer.close());
		clean();
	}
	// Simulate a lost ioctl acknowledgement after the driver accepted
	// the command. Do not query or read either private surface again.
	{
		Bytes actual=pattern(),expected=actual;
		TiledRenderer renderer;
		assert(renderer.open());
		loseCopyAck=true;
		const auto start=attempts;
		for (int dx:{-26,0,9}) for (int dy:{-15,0,17}) {
			Surface s=view(actual),ref=view(expected);
			// Offset the alias by a non-pixel amount, with equal pitch.
			s.pixels+=3; s.bytes-=3;
			ref.pixels+=3; ref.bytes-=3;
			reference(view(expected),dx,dy,ref,region,255);
			assert(renderer.copy(view(actual),dx,dy,s,region));
			assert(actual==expected && unknownCopy && !renderer.active());
		}
		assert(attempts==start+1 && renderer.counts().backendFailures==1);
		assert(!renderer.counts().verifiedTiles && renderer.close());
		unknownCopy=false;
		clean();
		puts("PASS TL12 lost Copy acknowledgement, no read or retry, 9 exact CPU scrolls");
	}
	for (unsigned fault=0;fault<3;++fault) {
		TiledRenderer renderer;
		denySecond=fault==0;
		blocked=fault==1;
		assert(renderer.open()==(fault==2));
		if (fault==2) failFree=true;
		else {
			Bytes actual=pattern();
			assert(renderer.fill(view(actual),{0,0,1,1},0) && renderer.counts().cpuPixels==1);
			assert(renderer.counts().verifiedTiles==0 && !renderer.open());
		}
		assert(renderer.close()==(fault!=2));
		assert(renderer.close()==(fault!=2));
		clean();
	}
	// The real adapter presents only an entirely verified clipped bitmap.
	{
		Bytes actual=pattern(),expected=actual;
		const rgb_color color{0x11,0x33,0x55,0xff};
		const uint32_t pixel=0xff113355;
		const auto fill=[&](uint32_t w,uint32_t h,BRect rect) {
			return n150_try_offscreen_solid_fill(actual.data(),actual.size(),w,h,pitch,B_RGB32,rect,color);
		};
		const auto prior=opens;
		assert(!fill(width,height,{0,0,std::numeric_limits<float>::infinity(),1}));
		assert(!fill(width,height,{-1,0,10,1}) && opens==prior);
		assert(fill(64,32,{8,1,11,8}));
		for (unsigned y=1;y<=8;++y) for (unsigned x=8;x<=11;++x)
			memcpy(expected.data()+y*pitch+x*4,&pixel,4);
		assert(actual==expected);
		const BRect area{3,5,148,88};
		skipTile=attempts+3;
		assert(!fill(width,height,area) && actual==expected && attempts==skipTile);
		failFree=true;
		assert(!fill(width,height,area) && actual==expected);
		assert(fill(width,height,area));
		for (unsigned y=5;y<=88;++y) for (unsigned x=3;x<=148;++x)
			memcpy(expected.data()+y*pitch+x*4,&pixel,4);
		assert(actual==expected);
		clean();
	}
	// BitmapDrawingEngine::CopyRect returns the independently clipped
	// destination, while only the intersection of valid pixels moves.
	{
		Bytes actual=pattern(),expected=actual;
		BRect touched{};
		const BRect source{-4,-3,152,92};
		const auto copy=[&](BRect src,int x,int y,size_t bytes) {
			return n150_try_offscreen_copy(actual.data(),bytes,width,height,pitch,
				B_RGB32,src,x,y,touched);
		};
		const auto prior=opens;
		assert(!copy(source,INT32_MIN,1,actual.size()));
		assert(!copy(source,10,5,(height-1)*pitch+width*4-1));
		assert(!copy({0.25f,1,4,8},1,1,actual.size()));
		assert(!copy({0,1,std::numeric_limits<float>::infinity(),8},1,1,actual.size()));
		assert(!copy(source,0,0,actual.size()) && opens==prior && actual==expected);
		for (int x:{-13,0,11}) for (int y:{-9,0,7}) {
			if (!x && !y) continue;
			reference(view(expected),x-4,y-3,view(expected),{-4,-3,157,96},255);
			assert(copy(source,x,y,actual.size()) && expected==actual);
			assert(touched.left==(x>4 ? x-4:0) && touched.top==(y>3 ? y-3:0));
			assert(touched.right==(x<-2 ? x+152:150) && touched.bottom==(y<-2 ? y+92:90));
			clean();
		}
		for (unsigned fault=0;fault<5;++fault) {
			touched={11,12,13,14};
			if (fault==0) skipTile=attempts+4;
			if (fault==1 || fault==2) corruptRead=fault;
			if (fault==3) failFree=true;
			if (fault==4) blocked=true;
			assert(!copy(source,3,7,actual.size()) && actual==expected);
			assert(touched.left==11 && touched.top==12 && touched.right==13 && touched.bottom==14);
			blocked=false;
			clean();
		}
		puts("PASS TL10 offscreen copy, 8 clipping/overlap cases, 5 atomic CPU fallbacks");
	}
	// Exercise the queue through the real render-v1 driver with a modeled
	// backend. Hold one client across frames and lose readback on a Copy.
	{
		Bytes logical(1920*1200*4),front(logical.size(),0xda);
		Surface src{logical.data(),logical.size(),1920,1200,7680};
		Surface dst{front.data(),front.size(),1200,1920,4800};
		DesktopQueue queue;
		DesktopQueue::Ticket ticket;
		DesktopQueue::Receipt receipt{};
		const auto start=attempts,prior=opens,slots=allocations;
		assert(queue.open() && queue.active());
		for (unsigned i=0;i<12;++i) {
			const uint32_t color=0xff539100+i;
			assert(queue.begin(src,1,ticket));
			assert(queue.fill(ticket,{-8,4,72,32},color));
			if (i==8) corruptRead=1;
			assert(queue.copy(ticket,1,7,src,{0,4,64,32}));
			assert(queue.submit(ticket) && !queue.close());
			assert(queue.present(dst,1,90,100*i,100)==Present::Published);
			assert(queue.reclaim(ticket,receipt) && receipt.result==Present::Published);
			assert(receipt.pixels==(i ? 2*64*32-63*29 : 1920*1200));
			for (unsigned y=0;y<40;++y) for (unsigned x=0;x<66;++x) {
				const bool filled=(x<64 && y>=4 && y<36) || (x>=1 && x<65 && y>=7 && y<39);
				const uint32_t pixel=filled ? color:0;
				assert(!memcmp(src.pixels+7680*y+4*x,&pixel,4));
				assert(!memcmp(dst.pixels+4800*x+4*(1199-y),&pixel,4));
			}
			assert(bool(session)==(i<8));
			assert(queue.active()==(i<8) && opens==prior+1 && allocations==slots+2);
		}
		assert(attempts==start+18 && !corruptRead);
		assert(queue.counts().verifiedTiles==17 && queue.counts().cpuTiles==7);
		assert(queue.counts().backendFailures==1 && queue.close());
		clean();
		puts("PASS TL11 queue, 12 frames, 1 model client, 17 verified tiles, 7 CPU tiles after failed Copy readback");
	}
	// Keep the software cursor isolated even when a private Copy loses
	// its acknowledgement. No second device work or readback after that.
	{
		Bytes logical(1920*1200*4),front(logical.size(),0xda);
		Surface src{logical.data(),logical.size(),1920,1200,7680};
		Surface dst{front.data(),front.size(),1200,1920,4800};
		DesktopQueue queue;
		DesktopQueue::Ticket ticket;
		DesktopQueue::Receipt frame{};
		DesktopQueue::CommandReceipt command{};
		const auto start=attempts;
		const Rect cursor{9,9,13,12},moved{16,8,7,10},bad{-1,0,9,9};
		const uint32_t color=0xff35cc21;
		assert(queue.open() && queue.begin(src,42,ticket));
		assert(queue.fill(ticket,{0,0,64,32},color,&command));
		assert(command.ticket.owner==&queue && command.ticket.serial==ticket.serial
			&& command.generation==42 && command.ordinal==1
			&& command.work.verifiedPixels==2048 && !command.work.cpuPixels);
		loseCopyAck=true;
		assert(queue.copy(ticket,2,2,src,{0,0,64,32},255,&command));
		assert(command.ordinal==2 && !command.work.verifiedPixels && !command.work.verifiedTiles
			&& command.work.cpuPixels==2048 && command.work.backendFailures==1);
		assert(!queue.active() && unknownCopy && !loseCopyAck && attempts==start+2);
		assert(queue.submit(ticket) && !queue.fill(ticket,cursor,0,&command) && command.ordinal==2);
		assert(queue.present(dst,42,270,100,10,&bad)==Present::Invalid);
		assert(front==Bytes(front.size(),0xda) && !queue.reclaim(ticket,frame));
		assert(queue.present(dst,42,270,100,10,&cursor)==Present::Published);
		assert(queue.reclaim(ticket,frame) && frame.pixels==1920*1200-13*12
			&& frame.generation==42 && frame.commands==2 && frame.ticket.owner==&queue
			&& frame.ticket.serial==ticket.serial);
		const auto verify=[&](Rect hole) {
			for (unsigned y=0;y<1200;++y) for (unsigned x=0;x<1920;++x) {
				const bool hidden=x>=unsigned(hole.x) && x<hole.x+hole.width
					&& y>=unsigned(hole.y) && y<hole.y+hole.height;
				const bool filled=(x<64 && y<32) || (x>=2 && x<66 && y>=2 && y<34);
				const uint32_t value=hidden ? 0xdadadadau:filled ? color:0;
				assert(!memcmp(dst.pixels+4800*(1919-x)+4*y,&value,4));
			}
		};
		verify(cursor);
		const auto previous=ticket;
		assert(queue.begin(src,42,ticket) && !queue.fill(previous,cursor,0,&command));
		assert(queue.submit(ticket) && queue.present(dst,42,270,109,10,&moved)==Present::Deferred);
		verify(cursor);
		assert(queue.cancel(ticket) && queue.begin(src,42,ticket) && queue.submit(ticket));
		assert(queue.present(dst,42,270,110,10,&moved)==Present::Published);
		assert(queue.reclaim(ticket,frame) && !frame.commands && frame.pixels==13*12-6*9);
		// The seven-by-ten new cursor has a 6x9 overlap with the old one.
		for (unsigned y=8;y<18;++y) for (unsigned x=16;x<23;++x)
			memset(dst.pixels+4800*(1919-x)+4*y,0xda,4);
		verify(moved);
		assert(queue.begin(src,42,ticket) && queue.submit(ticket));
		assert(queue.present(dst,42,270,120,10,&moved)==Present::Empty);
		assert(queue.reclaim(ticket,frame) && !frame.pixels && !frame.commands);
		verify(moved);
		assert(queue.begin(src,42,ticket) && queue.submit(ticket));
		assert(queue.present(dst,42,270,130,10)==Present::Published);
		assert(queue.reclaim(ticket,frame) && frame.pixels==70 && !frame.commands);
		verify({});
		assert(queue.close() && attempts==start+2 && unknownCopy);
		unknownCopy=false;
		clean();
		puts("PASS TL12 ticket+generation Copy/Fill receipts, lost Copy ACK -> CPU,"
			" no second request or readback, moving cursor, cancellation, exact retired pixels");
	}
	testDesktopDrawing(waiting,loseCopyAck,unknownCopy,opens,allocations,attempts);
	clean();
	// A full logical surface requires 1140 private v1 tiles. Exhausting the
	// real tag budget mid-way through the next frame must preserve pixels
	// without a second LOAD or an unproved tag reset.
	{
		TiledRenderer renderer;
		assert(renderer.open());
		Bytes dst(1920*1200*4),src(dst.size(),0x41);
		Surface d{dst.data(),dst.size(),1920,1200,7680},s=d; s.pixels=src.data();
		const Rect all{0,0,1920,1200};
		assert(renderer.fill(d,all,0x37373737) && dst==Bytes(dst.size(),0x37));
		assert(renderer.counts().verifiedTiles==1140 && renderer.counts().cpuTiles==0);
		assert(renderer.copy(d,0,0,s,all) && dst==src);
		const auto counts=renderer.counts();
		assert(counts.verifiedPixels+counts.cpuPixels==2*1920*1200);
		assert(counts.backendFailures==1 && counts.cpuTiles && !renderer.active());
		assert(g->writes==5*kBcsMaxTag && g->deletes==kBcsMaxTag);
		assert(renderer.close());
	}
	clean();
	clients();
	puts("PASS TL09 M2 render-v1 -> native driver -> CopyJob, 2046 simulated loads, CPU fallback, clipping, overlap, two clients and close");
}
