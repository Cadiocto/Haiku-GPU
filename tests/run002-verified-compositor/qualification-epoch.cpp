// SPDX-License-Identifier: MIT
// Production FrameClient, real qualification service, isolated RAM and ports.
// Nothing in this executable can open a GPU device.
#include "N150FrameClient.h"
#include "RenderAbi.h"
#include "N150Qualification.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <vector>

using namespace n150_render;
using namespace n150_qualification;
namespace {
bool opened=false,defer=false,lose=false;
unsigned opens=0,closes=0,seq=0,controls=0;
uint64_t lastControl=0;
uint32_t expectedOp=0;
constexpr int fd=97;
constexpr unsigned w=N150_FRAME_WIDTH,h=N150_FRAME_HEIGHT;
constexpr size_t bytes=N150_FRAME_BYTES;
void check(bool ok,const char* what)
{
	if (!ok) {
		fprintf(stderr,"FAIL qualification_epoch: %s\n",what);
		std::exit(1);
	}
}
struct Images {
	std::vector<uint32_t> back=std::vector<uint32_t>(bytes/4,0x11773355);
	std::vector<uint32_t> front=std::vector<uint32_t>(bytes/4,0xff012345);
	Surface logical() { return {reinterpret_cast<uint8_t*>(back.data()),bytes,w,h,w*4}; }
	Surface panel() { return {reinterpret_cast<uint8_t*>(front.data()),bytes,h,w,h*4}; }
};
void reset()
{
	check(!opened,"previous descriptor closed");
	opens=closes=seq=controls=0;
	defer=lose=false;
	lastControl=0;
	porttest::tick=1000;
	porttest::invalid=0;
	porttest::self=11;
}
bool paint(FrameClient& client,const DesktopQueue& queue,Images& i,unsigned angle,
	uint64_t epoch,unsigned color)
{
	const n150_frame_rect rect={1,1,1,1,0,0,color,N150_FRAME_FILL};
	porttest::self=21;
	porttest::tick+=200000;
	return client.submit(queue,i.logical(),i.panel(),angle,epoch,&rect,1,porttest::tick);
}
void turn(uint32_t op,bool afterDefer,bool lost,bool reverse)
{
	reset();
	expectedOp=op;
	Images i;
	DesktopQueue queue;
	const unsigned first=reverse?270:90;
	const unsigned turned=360-first;
	{
		FrameClient client;
		check(paint(client,queue,i,first,1,1),"first frame");
		check(seq==1 && client.traffic().verified==1,"first completion");
		Command command;
		Response response{};
		porttest::self=11;
		check(command.start(op),"create request");
		defer=afterDefer;
		lose=lost && !afterDefer;
		const bool done=paint(client,queue,i,turned,2,2);
		// In the old client a control is issued here with completed=1.
		// A FINISH may even stop the fd before the newly rotated frame.
		check(!controls,"old completion must not drive controls after rotation");
		porttest::self=11;
		check(command.poll(response)==0,"request still pending until new completion");
		check(done==(!defer && !lose),"first new generation result");
		if (afterDefer) {
			check(seq==1 && client.traffic().deferred==1,"deferred epoch has no completion");
			check(!client.qualify(op) && !controls,"direct request cannot use deferred epoch");
			defer=false;
			lose=lost;
			const bool retry=paint(client,queue,i,turned,2,3);
			check(!controls,"deferred geometry still lacks a completed frame");
			check(retry==!lose,"deferred retry result");
		}
		if (lost) {
			check(client.traffic().failed==1 && closes==1,"loss closes descriptor");
			lose=false;
			check(!paint(client,queue,i,turned,2,4) && !controls && opens==1,
				"lost generation cannot replay control or reopen");
			porttest::self=11;
			check(command.poll(response)==0,"lost epoch yields no receipt");
		} else {
			check(seq==2 && client.traffic().verified==2,"new frame completed and checked");
			const bool next=paint(client,queue,i,turned,2,4);
			check(controls==1 && lastControl==2,"current completed epoch drives single control");
			porttest::self=11;
			check(command.poll(response)==1 && response.ok && response.completed==2,
				"one matching receipt");
			check(next==(op!=N150_FRAME_FINISH),"FINISH terminates before another frame");
			check(command.poll(response)==-1 && !response.ok,"no duplicate receipt");
			check(seq==unsigned(op==N150_FRAME_FINISH?2:3),"only permitted frames complete");
		}
	}
	check(opens==1 && closes==1,"one descriptor lifetime");
}

void sameEpoch()
{
	reset();
	expectedOp=N150_FRAME_RCS_DRAW;
	Images i;
	DesktopQueue queue;
	FrameClient client;
	check(paint(client,queue,i,90,1,1),"first same epoch frame");
	Command command;
	Response response{};
	porttest::self=11;
	check(command.start(expectedOp),"same-epoch request");
	check(paint(client,queue,i,90,1,2),"same epoch control and next frame");
	check(controls==1 && lastControl==1 && seq==2,"already-completed epoch services unchanged");
	porttest::self=11;
	check(command.poll(response)==1 && response.ok && response.completed==1,"same epoch receipt");
}
}
extern "C" int __wrap_open(const char* name,int mode,...)
{
	check(!opened && mode==O_RDWR && !strcmp(name,RENKU_N150_RENDER_DEVICE),"wrapped open");
	++opens;
	opened=true;
	return fd;
}
extern "C" int __wrap_close(int file)
{
	check(opened && file==fd,"wrapped close");
	++closes;
	opened=false;
	return 0;
}
extern "C" int __wrap_ioctl(int file,unsigned long code,...)
{
	check(opened && file==fd && code==N150_FRAME_CONTROL,"wrapped ioctl");
	va_list args;
	va_start(args,code);
	auto& cmd=*va_arg(args,n150_frame_command*);
	check(va_arg(args,size_t)==sizeof(cmd),"ioctl size");
	va_end(args);
	if (cmd.operation==N150_FRAME_ACQUIRE) {
		check(!seq,"initial acquisition");
		cmd.generation=7;
		cmd.client=3;
		cmd.source=17;
		cmd.destination=18;
		return 0;
	}
	check(cmd.generation==7 && cmd.client==3 && cmd.source==17 && cmd.destination==18
		&& cmd.completed==seq,"identity and completion");
	if (cmd.operation==expectedOp) {
		check(!cmd.submitted && !cmd.count && !cmd.input && !cmd.output && !cmd.verified,
			"existing qualification command format");
		++controls;
		lastControl=cmd.completed;
		cmd.verified=1;
		return 0;
	}
	check(cmd.operation==N150_FRAME_REGIONS && cmd.submitted==seq+1 && cmd.count==1,
		"existing region request");
	if (defer) {
		cmd.operation=N150_FRAME_DEFERRED;
		cmd.submitted=0;
		return 0;
	}
	if (lose) return -1;
	const auto& r=cmd.rect[0];
	check(r.op==N150_FRAME_FILL && r.w==1 && r.h==1,"synthetic fill only");
	auto* out=reinterpret_cast<uint32_t*>(cmd.output);
	out[r.y*w+r.x]=r.color;
	cmd.completed=++seq;
	cmd.verified=1;
	return 0;
}
int main()
{
	for (auto op:{N150_FRAME_RCS_DRAW,N150_FRAME_FINISH})
		for (bool reverse:{false,true})
			for (bool deferred:{false,true})
				for (bool lost:{false,true}) turn(op,deferred,lost,reverse);
	sameEpoch();
	puts("PASS qualification epoch: 16 rotation/defer/loss cases, 1 same epoch; wrapped ports and ioctl, GPU=NOT_RUN");
}
