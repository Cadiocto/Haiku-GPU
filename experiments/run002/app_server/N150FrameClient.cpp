// SPDX-License-Identifier: MIT
#include "N150FrameClient.h"
#include "RenderAbi.h"

#include <algorithm>
#ifdef N150_DESKTOP_QUALIFY
#include "N150Qualification.h"
#endif
#ifdef __HAIKU__
#include <OS.h>
#else
#include <chrono>
#endif
#include <fcntl.h>
#include <new>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace n150_render {
namespace {
int64_t sampleTime()
{
#ifdef __HAIKU__
	return system_time();
#else
	using namespace std::chrono;
	return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
#endif
}

constexpr unsigned W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT;
constexpr size_t P=N150_FRAME_PITCH,B=N150_FRAME_BYTES;

bool valid(const n150_frame_rect& a,const n150_frame_rect* earlier,unsigned count)
{
	if (!a.w || !a.h || a.w>W || a.h>H || a.x>W-a.w || a.y>H-a.h)
		return false;
	if (a.op==N150_FRAME_FILL) {
		if (a.fromX || a.fromY) return false;
	} else if (a.op!=N150_FRAME_COPY || a.color || a.fromX>W-a.w || a.fromY>H-a.h)
		return false;
	for (unsigned i=0;i<count;++i) {
		const auto& b=earlier[i];
		if (a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h)
			return false;
	}
	return true;
}

void transfer(uint8_t* to,const uint8_t* from,unsigned x,unsigned y,unsigned w,unsigned h)
{
	const size_t start=y*P+x*4;
	for (unsigned i=0;i<h;++i)
		memcpy(to+start+i*P,from+start+i*P,w*4);
}

// Check all bytes, including holes and the final scanline. No caller
// stores until the entire command has passed. No synthetic output.
bool matches(const uint8_t* in,const uint8_t* out,const n150_frame_command& c)
{
	const n150_frame_rect* order[N150_FRAME_MAX];
	for (unsigned n=0;n<c.count;++n) order[n]=&c.rect[n];
	std::sort(order,order+c.count,[](const n150_frame_rect* a,const n150_frame_rect* b) {
		return a->x<b->x;
	});
	for (unsigned y=0;y<H;++y) {
		size_t pos=y*P;
		for (unsigned n=0;n<c.count;++n) {
			const auto& r=*order[n];
			if (y<r.y || y>=r.y+r.h) continue;
			const size_t start=y*P+4*r.x;
			if (memcmp(in+pos,out+pos,start-pos)) return false;
			if (r.op==N150_FRAME_COPY) {
				const size_t src=(r.fromY+y-r.y)*P+4*r.fromX;
				if (memcmp(in+src,out+start,4*r.w)) return false;
			} else {
				for (size_t x=0;x<r.w;++x)
					if (memcmp(&r.color,out+start+4*x,4)) return false;
			}
			pos=start+4*r.w;
		}
		if (memcmp(in+pos,out+pos,(y+1)*P-pos)) return false;
	}
	return true;
}
}

void FrameLatency::add(uint64_t elapsed)
{
	us[count++ % capacity]=elapsed;
	totalUs+=elapsed;
}

FrameLatency::Report FrameLatency::summarize()
{
	const unsigned n=count<capacity ? unsigned(count):capacity;
	if (!n) return {};
	std::sort(us,us+n);
	const auto percentile=[&](unsigned p) { return us[(n*p+99)/100-1]; };
	return {n,percentile(50),percentile(95),percentile(99),us[n-1]};
}

bool FrameClient::qualify(uint32_t op)
{
	const unsigned bit=op==N150_FRAME_VCS_IDR ? 1:op==N150_FRAME_RCS_DRAW ? 2:0;
	auto& t=fTraffic;
	if (!bit || (fQualified&bit) || fStopped || fFd<0 || !t.generation || !t.client
		|| !t.source || !t.destination || t.source==t.destination
		|| t.completed!=t.submitted) return false;
	n150_frame_command cmd{};
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=op;
	cmd.generation=t.generation;
	cmd.client=t.client;
	cmd.source=t.source;
	cmd.destination=t.destination;
	cmd.completed=t.completed;
	auto expected=cmd;
	expected.verified=1;
	fQualified|=bit;
	++t.controls;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0
		|| memcmp(&cmd,&expected,sizeof(cmd))) return fail();
	return true;
}

FrameClient::~FrameClient()
{
	if (fFd>=0) ::close(fFd);
	delete[] fScratch;
}

bool FrameClient::fail()
{
	fStopped=true;
	++fTraffic.failed;
	if (fFd>=0) ::close(fFd);
	fFd=-1;
	return false;
}

bool FrameClient::acquire(int64_t now)
{
	if (fFd>=0) return true;
	if (fStopped || now<fRetry || now>INT64_MAX-1000000) return false;
	fRetry=now+1000000;
	fFd=::open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	if (fFd<0) return false;
	n150_frame_command cmd{};
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=N150_FRAME_ACQUIRE;
	auto expected=cmd;
	++fTraffic.controls;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0) {
		// No EXEC was sent. The service may not be ready yet.
		if (::close(fFd)!=0) {
			fFd=-1;
			return fail();
		}
		fFd=-1;
		return false;
	}
	expected.generation=cmd.generation;
	expected.client=cmd.client;
	expected.source=cmd.source;
	expected.destination=cmd.destination;
	if (!cmd.generation || !cmd.client || !cmd.source || !cmd.destination
		|| cmd.source==cmd.destination || memcmp(&cmd,&expected,sizeof(cmd)))
		return fail();
	fScratch=new(std::nothrow) uint8_t[2*B];
	if (!fScratch) return fail();
	fTraffic.generation=cmd.generation;
	fTraffic.client=cmd.client;
	fTraffic.source=cmd.source;
	fTraffic.destination=cmd.destination;
	return true;
}

bool FrameClient::submit(const DesktopQueue& queue,Surface logical,Surface front,
	unsigned rotation,uint64_t generation,const n150_frame_rect* rects,
	unsigned count,int64_t nowUs)
{
	const auto start=sampleTime();
	auto& t=fTraffic;
	++t.attempted;
	++t.rejected;
	if (!rects || !count || count>N150_FRAME_MAX || nowUs<0 || !generation
		|| generation==UINT64_MAX || generation<fDesktop || t.completed==UINT64_MAX
		|| (rotation!=90 && rotation!=270) || logical.width!=W || logical.height!=H
		|| logical.pitch!=P || front.pitch!=H*4 || front.width!=H || front.height!=W
		|| !queue.canReadCompleted(logical,front,rotation,generation,{generation,true})
		|| (generation==fDesktop && (fLogical!=uintptr_t(logical.pixels)
			|| fFront!=uintptr_t(front.pixels) || fRotation!=rotation))) {
		++t.invalid;
		return false;
	}
	n150_frame_command cmd{};
	for (unsigned i=0;i<count;++i) {
		cmd.rect[i]=rects[i];
		if (!valid(cmd.rect[i],cmd.rect,i)) {
			++t.invalid;
			return false;
		}
	}
	const auto failures=t.failed;
	if (!acquire(nowUs)) {
		if (t.failed==failures) ++t.unavailable;
		return false;
	}
#ifdef N150_DESKTOP_QUALIFY
	// Only the selected experimental image polls the owner's explicit
	// request. No new fd or independent role, never wait on an IPC port.
	if (nowUs>=fNextCheck && nowUs<INT64_MAX-100000) {
		fNextCheck=nowUs+100000;
		n150_qualification::service(*this);
		if (fStopped) return false;
	}
#endif
	fLogical=uintptr_t(logical.pixels);
	fFront=uintptr_t(front.pixels);
	fDesktop=generation;
	fRotation=rotation;
	auto* const in=fScratch;
	auto* const out=in+B;
	// Parallel drawing can own unrelated windows. Project the live source
	// and destination spans onto one immutable 1920x1200 snapshot. Unowned
	// bytes are deterministic zero, never sampled from another window.
	memset(in,0,B);
	for (unsigned i=0;i<count;++i) {
		const auto& r=cmd.rect[i];
		if (r.op==N150_FRAME_COPY)
			transfer(in,logical.pixels,r.fromX,r.fromY,r.w,r.h);
		transfer(in,logical.pixels,r.x,r.y,r.w,r.h);
	}
	// Invalidate stale readback, including untouched bytes.
	memset(out,0xa5,B);
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=N150_FRAME_EXEC;
	cmd.count=count;
	cmd.generation=t.generation;
	cmd.client=t.client;
	cmd.source=t.source;
	cmd.destination=t.destination;
	t.submitted=cmd.submitted=t.completed+1;
	cmd.completed=t.completed;
	cmd.input=uintptr_t(in);
	cmd.output=uintptr_t(out);
	auto expected=cmd;
	expected.completed=cmd.submitted;
	expected.verified=1;
	++t.controls;
	++t.issued;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0)
		return fail();
	t.uploaded+=B;
	t.downloaded+=B;
	if (memcmp(&cmd,&expected,sizeof(cmd)) || !matches(in,out,expected))
		return fail();

	for (unsigned i=0;i<count;++i) {
		const auto& r=expected.rect[i];
		transfer(logical.pixels,out,r.x,r.y,r.w,r.h);
		t.pixels+=r.w*r.h;
		t.committed+=4*r.w*r.h;
	}
	if (count>1) ++t.batches;
	else if (cmd.rect[0].op==N150_FRAME_FILL) ++t.fills;
	else ++t.copies;
	t.completed=cmd.completed;
	++t.verified;
	--t.rejected;
	const auto end=sampleTime();
	if (start>=0 && end>=start) fLatency.add(end-start);
	return true;
}
} // namespace n150_render
