// SPDX-License-Identifier: MIT
// Differential stateful replay of the actual client and presentation queue.
// No PackFrame, service, staging helpers or compositor code in the oracle.
#include "N150FrameClient.h"
#include "RenderAbi.h"
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <random>
#include <vector>

namespace {
using namespace n150_render;
using Buffer=std::vector<uint8_t>;
constexpr unsigned W=1920,H=1200,P=4*W,B=P*H;
constexpr int fd=81;
enum Fault { Good, Missing, WrongPixel, Outside, OldEpoch, OldClient, Echo, Offline, Retry };
struct Wire {
	bool open=false;
	unsigned session=0,commands=0,acquires=0,closed=0;
	uint64_t sequence=0;
	Fault fault=Good;
	unsigned count=0;
	n150_frame_rect rect[N150_FRAME_MAX]{};
	Buffer input=Buffer(B),poison=Buffer(B);
} wire;
struct Totals {
	unsigned sent=0,kept=0,trimmed=0,split=0,failed=0,refused=0,held=0,presents=0;
	unsigned external=0,skipped=0,rotations=0,full=0;
} stats;

uint64_t epoch() { return 7+wire.session; }
uint64_t clientID() { return 1000+wire.session; }
}

extern "C" int __wrap_open(const char* name,int mode,...)
{
	assert(mode==O_RDWR && !strcmp(name,RENKU_N150_RENDER_DEVICE) && !wire.open);
	wire.open=true;
	return fd;
}
extern "C" int __wrap_close(int file)
{
	assert(file==fd && wire.open);
	wire.open=false;
	++wire.closed;
	return 0;
}
extern "C" int __wrap_ioctl(int file,unsigned long code,...)
{
	assert(wire.open && file==fd && code==N150_FRAME_CONTROL);
	va_list args;
	va_start(args,code);
	auto& q=*va_arg(args,n150_frame_command*);
	assert(va_arg(args,size_t)==sizeof(q));
	va_end(args);
	assert(q.version==N150_FRAME_VERSION);
	if (q.operation==N150_FRAME_ACQUIRE) {
		assert(!wire.sequence);
		++wire.acquires;
		if (wire.fault==Retry) return -1;
		q.generation=epoch();
		q.client=clientID();
		q.source=111;
		q.destination=222;
		return 0;
	}
	assert(q.operation==N150_FRAME_REGIONS && q.count==wire.count && q.count);
	assert(q.generation==epoch() && q.client==clientID() && q.source==111 && q.destination==222);
	assert(!q.verified && q.completed==wire.sequence && q.submitted==wire.sequence+1);
	if (memcmp(q.rect,wire.rect,sizeof(q.rect))) {
		fprintf(stderr,"geometry session=%u request=%u row=%u+%u expected=%u+%u\n",
			wire.session,stats.sent,q.rect[0].y,q.rect[0].h,wire.rect[0].y,wire.rect[0].h);
		abort();
	}
	const auto* in=reinterpret_cast<const uint8_t*>(q.input);
	auto* out=reinterpret_cast<uint8_t*>(q.output);
	assert(!memcmp(in,wire.input.data(),B) && !memcmp(out,wire.poison.data(),B));
	++wire.commands;
	for (unsigned i=0;i<q.count;++i) {
		const auto& r=q.rect[i];
		for (unsigned row=r.y;row<r.y+r.h;++row) {
			const auto at=P*row+4*r.x;
			if (wire.fault!=Missing || i+1!=q.count || row+1!=r.y+r.h) {
				for (unsigned k=0;k<4*r.w;++k) out[at+k]=uint8_t(~wire.poison[at+k]);
			}
			memset(wire.input.data()+at,0,4*r.w);
			memset(wire.poison.data()+at,0,4*r.w);
		}
	}
	q.completed=++wire.sequence;
	q.verified=1;
	const auto& last=q.rect[q.count-1];
	switch (wire.fault) {
		case WrongPixel: out[(last.y+last.h-1)*P+4*(last.x+last.w)-1]^=1; break;
		case Outside: out[P*last.y+4*last.x-1]^=1; break;
		case OldEpoch: --q.generation; break;
		case OldClient: --q.client; break;
		case Echo: ++q.rect[0].y; break;
		case Offline: return -1;
		default: break;
	}
	return 0;
}

namespace {
struct State {
	std::mt19937 rng;
	unsigned pitch,angle,rows,count,frontOffset;
	uint64_t generation;
	Buffer back,front,logical,panel,reference;
	Surface src,dst;
	LayerBatch layers{};
	Buffer windows[N150_FRAME_MAX];
	Rect dirty[N150_FRAME_MAX]{};
	DesktopQueue queue;
	FrameClient client;
	bool eligible=false;
	int64_t time=1;
	unsigned pick(unsigned n) { assert(n); return rng()%n; }
	State(unsigned seed,unsigned session)
		:rng(seed),pitch(P+pick(39)),angle(session%2 ? 270:90),rows(session<3 ? 180:session%5 ? 1+pick(91):256+pick(124)),
		count(session==0 ? 1:session==1 ? 8:session==2 ? N150_FRAME_MAX:1+pick(N150_FRAME_MAX)),frontOffset(session%3 ? 3:0),generation(100+session*10),back(pitch*H+16,0x6a),
		front(B+16,0x17),logical(back),panel(front),reference(back),
		src{back.data()+3,back.size()-3,W,H,pitch},dst{front.data()+frontOffset,front.size()-frontOffset,H,W,4*H}
	{
		// Coordinates and odd row strides vary independently of the
		// order in the batch. Leave a gap before every rectangle.
		const unsigned top=pick(H-rows);
		const unsigned cell=W/count;
		layers.count=count;
		for (unsigned i=0;i<count;++i) {
			const unsigned x=i*cell+1+pick(cell/4);
			const unsigned width=1+pick(std::min(120u,cell-(x-i*cell)-1));
			const unsigned stride=4*width+1+pick(32);
			windows[i].resize(stride*rows+8);
			for (auto& byte:windows[i]) byte=uint8_t(rng());
			layers.rect[i]={x,top,width,rows,x,top,0,N150_FRAME_COPY};
			layers.source[i]={windows[i].data()+1,stride};
		}
		for (unsigned i=count-1;i>0;--i) {
			const unsigned j=pick(i+1);
			std::swap(layers.rect[i],layers.rect[j]);
			std::swap(layers.source[i],layers.source[j]);
			windows[i].swap(windows[j]);
		}
		for (unsigned i=0;i<count;++i) {
			const auto& r=layers.rect[i];
			dirty[i]={int(r.x),int(r.y),r.w,r.h};
		}
	}
	void change(bool external,unsigned y)
	{
		const auto i=pick(count);
		const auto& r=layers.rect[i];
		const auto& source=layers.source[i];
		const unsigned k=pick(4*r.w);
		const auto mask=1u<<pick(8);
		if (external) {
			const auto pos=3+(r.y+y)*pitch+4*r.x+k;
			back[pos]^=mask;
			logical[pos]^=mask;
			++stats.external;
		} else {
			const auto offset=source.pixels-windows[i].data();
			windows[i][offset+y*source.pitch+k]^=mask;
		}
	}

	// Full reference drawing from the unmodified descriptors. Each
	// destination row votes independently. This never stops at an edge.
	void submit(Fault fault=Good)
	{
		reference=logical;
		unsigned top=rows,bottom=0,rowBytes=0;
		std::vector<bool> changed(rows,false);
		for (unsigned i=0;i<count;++i) {
			const auto& r=layers.rect[i];
			const auto& layer=layers.source[i];
			rowBytes+=4*r.w;
			for (unsigned y=0;y<rows;++y) {
				const auto at=3+(r.y+y)*pitch+4*r.x;
				memcpy(reference.data()+at,layer.pixels+y*layer.pitch,4*r.w);
				if (memcmp(reference.data()+at,logical.data()+at,4*r.w)) {
					top=std::min(top,y);
					bottom=std::max(bottom,y+1);
					changed[y]=true;
				}
			}
		}
		const bool keep=eligible && top==rows;
		if (!eligible) { top=0; bottom=rows; }
		assert(!keep || fault==Good);
		wire.fault=fault;
		unsigned painted=bottom>top ? bottom-top:0;
		std::vector<std::pair<unsigned,unsigned>> bands;
		if (!keep) {
			// Independently derive equality of every row from the full
			// reference and choose the largest qualifying interior holes.
			// The production implementation keeps a bounded selection;
			// here we sort all candidates and clear the chosen rows.
			std::vector<std::pair<unsigned,unsigned>> holes;
			if (eligible) for (unsigned y=top+1;y<bottom-1;) {
				if (changed[y]) { ++y; continue; }
				const unsigned begin=y;
				while (y<bottom-1 && !changed[y]) ++y;
				if (y-begin>=4) holes.push_back({begin,y});
			}
			std::sort(holes.begin(),holes.end(),[](auto a,auto b) {
				const auto n=a.second-a.first,m=b.second-b.first;
				return n!=m ? n>m:a.first<b.first;
			});
			holes.resize(std::min<size_t>(holes.size(),N150_FRAME_MAX/count-1));
			unsigned remaining=painted;
			for (auto h:holes) remaining-=h.second-h.first;
			if (remaining*rowBytes>B/3) holes.clear();
			std::vector<bool> send(rows,false);
			std::fill(send.begin()+top,send.begin()+bottom,true);
			for (auto h:holes) std::fill(send.begin()+h.first,send.begin()+h.second,false);
			painted=0;
			for (unsigned y=top;y<bottom;) {
				if (!send[y]) { ++y; continue; }
				const unsigned begin=y;
				while (y<bottom && send[y]) ++y;
				bands.push_back({begin,y});
				painted+=y-begin;
			}
			wire.count=unsigned(bands.size())*count;
			assert(wire.count && wire.count<=N150_FRAME_MAX);
			memset(wire.rect,0,sizeof(wire.rect));
			unsigned next=0;
			for (auto band:bands) for (unsigned i=0;i<count;++i) {
				auto& dest=wire.rect[next++];
				dest=layers.rect[i];
				dest.y+=band.first;
				dest.fromY=dest.y;
				dest.h=band.second-band.first;
				for (unsigned y=dest.y;y<dest.y+dest.h;++y) {
					const auto at=y*P+4*dest.x;
					const auto srcAt=3+y*pitch+4*dest.x;
					for (unsigned k=0;k<4*dest.w;++k) {
						wire.input[at+k]=reference[srcAt+k];
						wire.poison[at+k]=uint8_t(~reference[srcAt+k]);
					}
				}
			}
		}
		const auto before=client.traffic();
		const auto sequence=wire.commands;
		const auto result=client.submit(queue,src,dst,angle,generation,layers.rect,count,time++,layers.source);
		const auto& t=client.traffic();
		assert(result==(fault==Good));
		assert(wire.commands==sequence+!keep);
		assert(t.keptFrames==before.keptFrames+keep);
		assert(t.verified==before.verified+(result && !keep));
		assert(t.failed==before.failed+!result);
		if (result) {
			logical.swap(reference);
			if (keep) ++stats.kept;
			else if (painted<rows) { ++stats.trimmed; if (bands.size()>1) ++stats.split; }
			else ++stats.full;
		} else {
			assert(!wire.open && t.committed==before.committed);
			++stats.failed;
		}
		assert(back==logical && front==panel);
		eligible=result;
		++stats.sent;
	}
	void refuse(unsigned rotation,uint64_t serial,bool invalid=false,bool retry=false)
	{
		auto bad=src;
		if (invalid) bad.pitch=P-1;
		const auto before=client.traffic();
		const auto sequence=wire.commands;
		wire.fault=retry ? Retry:Good;
		assert(!client.submit(queue,bad,dst,rotation,serial,layers.rect,count,time++,layers.source));
		const auto& t=client.traffic();
		assert(wire.commands==sequence && t.committed==before.committed);
		assert(t.verified==before.verified && t.keptFrames==before.keptFrames);
		assert(back==logical && front==panel);
		eligible=false;
		++stats.refused;
	}

	void present(bool full=false,bool hold=false)
	{
		const Rect all{0,0,W,H};
		const auto* clips=full ? &all:dirty;
		const auto parts=full ? 1u:count;
		DesktopQueue::Receipt receipt{};
		const auto state=queue.presentCompleted(src,dst,angle,generation,{generation,!hold},
			clips,parts,receipt);
		if (hold) {
			assert(state==DesktopQueue::Transfer::Held && front==panel && back==logical);
			++stats.held;
			return;
		}
		assert(state==DesktopQueue::Transfer::Published);
		size_t pixels=0;
		for (unsigned i=0;i<parts;++i) {
			const auto& r=clips[i];
			pixels+=r.width*r.height;
			for (unsigned y=r.y;y<unsigned(r.y)+r.height;++y)
				for (unsigned x=r.x;x<unsigned(r.x)+r.width;++x) {
					const auto index=angle==90 ? x*H+(H-y-1):(W-x-1)*H+y;
					memcpy(panel.data()+frontOffset+index*4,logical.data()+3+y*pitch+4*x,4);
				}
		}
		assert(receipt.pixels==pixels && back==logical && front==panel);
		++stats.presents;
	}

	void run(unsigned session)
	{
		wire.session=session;
		wire.sequence=0;
		const auto acquired=wire.acquires;
		refuse(angle,generation,false,true);
		refuse(angle,generation);
		assert(wire.acquires==acquired+1 && !wire.open);
		time+=1000000;
		submit();
		present();
		submit();
		change(false,pick(rows));
		submit();
		// A foreign panel update must not turn a logical keep into
		// a skipped presentation, even when the previous copy was held.
		const auto& r=layers.rect[0];
		const auto pos=frontOffset+4*(angle==90 ? r.x*H+(H-r.y-1):(W-r.x-1)*H+r.y);
		front[pos]^=1;
		panel[pos]^=1;
		present(false,true);
		submit(); // keep is valid, but the prior presentation is still owed
		present();
		if (session<3) {
			// More equal-size holes than the wire can represent, one
			// available cut for 8 bands, and a completely full 16-clip
			// command. Force the independent oracle's capacity/tie cases.
			for (unsigned y=0;y<rows;y+=7) change(false,y);
			change(true,rows-1);
			submit();
			assert(wire.count==N150_FRAME_MAX);
			present();
		}
		for (unsigned step=0;step<24;++step) {
			switch (pick(10)) {
				case 0: break;
				case 1: change(true,pick(rows)); break;
				case 2: change(false,pick(rows)); break;
				case 3: change(true,0); change(false,rows-1); break;
				case 4: change(true,pick(rows)); change(false,pick(rows)); break;
				case 5: refuse(angle,generation,true); break;
				case 6: refuse(360-angle,generation); break;
				case 7: refuse(angle,generation-1); break;
				case 8:
					change(false,pick(rows));
					++stats.skipped; // no request for this intermediate frame
					change(false,pick(rows));
					break;
				case 9: {
					// A slot is recycled at a different address and pitch.
					const auto i=pick(count);
					const unsigned stride=4*layers.rect[i].w+1+pick(32);
					Buffer next(5+stride*rows);
					for (auto& byte:next) byte=uint8_t(rng());
					windows[i].swap(next);
					layers.source[i]={windows[i].data()+3,stride};
					break;
				}
			}
			submit();
			if (pick(4)) present();
			else ++stats.skipped;
		}
		const auto old=generation++;
		angle=360-angle;
		++stats.rotations;
		eligible=false;
		submit(); // new binding, same data and memory
		present(true);
		refuse(360-angle,old);
		submit();
		change(true,rows/2);
		submit();
		present();
		submit();
		change(false,rows/2);
		if (session<2) { change(false,0); change(true,rows-1); }
		submit(Fault(1+session%7));
		refuse(angle,generation);
		assert(!wire.open && wire.acquires==acquired+2);
	}
};
}

int main(int argc,char** argv)
{
	assert(argc==3);
	const unsigned seed=strtoul(argv[1],nullptr,0),sessions=strtoul(argv[2],nullptr,0);
	assert(sessions>=7 && sessions<=10000);
	for (unsigned i=0;i<sessions;++i) {
		State s(seed+i,i);
		s.run(i);
	}
	assert(wire.closed==sessions*2 && stats.failed==sessions && stats.rotations==sessions);
	printf("PASS seed=%u sessions=%u requests=%u full=%u trimmed=%u split=%u keeps=%u "
		"failures=%u refused=%u held=%u presents=%u external=%u skipped=%u turns=%u GPU=NOT_RUN\n",
		seed,sessions,stats.sent,stats.full,stats.trimmed,stats.split,stats.kept,stats.failed,stats.refused,
		stats.held,stats.presents,stats.external,stats.skipped,stats.rotations);
}
