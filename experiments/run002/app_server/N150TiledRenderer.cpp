// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include "RenderAbi.h"

#include <algorithm>
#include <fcntl.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace n150_render {
namespace {
constexpr uint32_t kWidth=N150_RENDER_MAX_WIDTH,kHeight=N150_RENDER_MAX_HEIGHT;
constexpr uint32_t kPitch=N150_RENDER_MAX_PITCH,kBytes=N150_RENDER_SURFACE_BYTES;
static_assert(kWidth*4==kPitch && kHeight*kPitch==kBytes
	&& kBytes%N150_RENDER_CHUNK==0,"render v1 tile");
uint8_t* pixel(Surface s,uint32_t x,uint32_t y)
{
	return s.pixels+size_t(y)*s.pitch+size_t(x)*4;
}

// Clip source and destination by the same shift. Widen before negating
// INT32_MIN or adding an arbitrary caller extent.
bool clip(int32_t d,int32_t s,uint32_t length,uint32_t dLimit,uint32_t sLimit,
	uint32_t& dst,uint32_t& src,uint32_t& count)
{
	const int64_t lo=std::max<int64_t>({0,-int64_t(d),-int64_t(s)});
	const int64_t hi=std::min<int64_t>({length,int64_t(dLimit)-d,int64_t(sLimit)-s});
	if (hi<=lo) return false;
	dst=uint32_t(d+lo); src=uint32_t(s+lo); count=uint32_t(hi-lo);
	return true;
}

void paint(uint8_t* destination,const uint8_t* source,uint32_t width,uint32_t color,
	uint8_t opacity)
{
	if (source && opacity==255) {
		memmove(destination,source,size_t(width)*4);
		return;
	}
	for (uint32_t x=0;x<width;++x,destination+=4) {
		if (!source) memcpy(destination,&color,4);
		else {
			for (unsigned c=0;c<3;++c)
				destination[c]=uint8_t((source[c]*opacity+destination[c]*(255-opacity)+127)/255);
			destination[3]=0xff;
			source+=4;
		}
	}
}
}

bool Surface::valid() const
{
	if (!pixels || !width || !height || uint64_t(width)*4>pitch) return false;
	const uint64_t extent=uint64_t(height-1)*pitch+uint64_t(width)*4;
	return extent<=bytes && extent<=PTRDIFF_MAX && uintptr_t(pixels)<=UINTPTR_MAX-extent;
}

// Large staging arrays and the ioctl argument live on the heap per client.
// The caller's bitmap is never DMA mapped. Only verified readback is copied
// to it, and every failed tile is completed via an explicitly counted CPU path.
struct TiledRenderer::Device {
	Device(Traffic& stats,Upload policy):traffic(stats),reuse(policy!=Upload::Full),
		replicate(policy==Upload::Packed) {}
	Traffic& traffic;
	const bool reuse,replicate;
	bool batches=false;
	int fd=-1;
	uint64_t src=0,dst=0;
	bool usable=false;
	n150_render_command command;
	// The two shadows describe exactly the private handles on this fd.
	// Keep the previous source image while packing the next one. result
	// retains the last complete destination readback until the next READ.
	uint8_t inputs[2][kBytes],result[kBytes],expected[kBytes],poison[kBytes];
	unsigned next=0;
	bool haveSource=false,haveResult=false;

	void reset(uint32_t operation) {
		memset(&command,0,sizeof(command));
		command.version=N150_RENDER_VERSION;
		command.operation=operation;
	}
	bool control() {
		++traffic.controls;
		if (command.operation==N150_RENDER_COPY || command.operation==N150_RENDER_FILL) {
			++traffic.blits;
			++traffic.packets;
		}
		if (command.operation==N150_RENDER_WRITE) traffic.upload+=command.size;
		if (command.operation==N150_RENDER_READ) traffic.download+=command.size;
		return ioctl(fd,N150_RENDER_CONTROL,&command,sizeof(command))==0;
	}
	bool allocate(uint64_t& handle) {
		reset(N150_RENDER_ALLOC);
		command.size=kBytes;
		command.blt={N150_RENDER_VERSION,0,N150_RENDER_FORMAT_XRGB8888,
			kWidth,kHeight,0,kPitch,0,0,0,kBytes,0,0};
		if (!control() || !command.destination) return false;
		handle=command.destination;
		return true;
	}
	bool initialize(bool readyOnly,bool& waiting) {
		fd=::open(RENKU_N150_RENDER_DEVICE,O_RDWR);
		if (fd<0) return false;
		reset(N150_RENDER_QUERY);
		constexpr uint32_t need=N150_RENDER_CAP_SURFACES|N150_RENDER_CAP_XRGB8888
			|N150_RENDER_CAP_FILL|N150_RENDER_CAP_COPY;
		if (!control() || (command.capabilities&need)!=need) return false;
		if (command.backendState==N150_RENDER_BACKEND_NOT_STARTED) {
			// A desktop repaint must never initiate device ownership.
			if (readyOnly) { waiting=true; return false; }
		} else if (command.backendState!=N150_RENDER_BACKEND_READY) return false;
		batches=(command.capabilities&N150_RENDER_CAP_BATCH)!=0;
		if (!allocate(src) || !allocate(dst) || src==dst) return false;
		usable=true;
		return true;
	}
	bool release() {
		if (fd<0) return true;
		bool clean=true;
		for (const auto handle:{dst,src}) {
			if (!handle) continue;
			reset(N150_RENDER_FREE);
			command.destination=handle;
			if (!control()) clean=false;
		}
		return ::close(fd)==0 && clean;
	}
	bool transfer(uint64_t handle,uint32_t operation,uint8_t* data,
		const uint8_t* previous=nullptr,bool compare=false) {
		for (uint32_t i=0;i<kBytes;i+=N150_RENDER_CHUNK) {
			// Skip only an exact match against the last verified private
			// image. Never skip a read, a poison change or an actual BLT.
			if (operation==N150_RENDER_WRITE && reuse && previous
				&& !memcmp(previous+i,data+i,N150_RENDER_CHUNK)) {
				traffic.reused+=N150_RENDER_CHUNK;
				continue;
			}
			reset(operation);
			command.destination=handle;
			command.offset=i;
			command.size=N150_RENDER_CHUNK;
			if (operation==N150_RENDER_WRITE) memcpy(command.data,data+i,command.size);
			if (!control()) return false;
			if (operation==N150_RENDER_READ) {
				if (compare) {
					if (memcmp(data+i,command.data,N150_RENDER_CHUNK)) return false;
				} else memcpy(data+i,command.data,N150_RENDER_CHUNK);
			}
		}
		return true;
	}
	// Verify both entire staging buffers before scattering even one row.
	bool submitGroup(const n150_render_batch& group,bool copy) {
		auto* source=inputs[next];
		if ((copy && !transfer(src,N150_RENDER_WRITE,source,haveSource ? inputs[next^1]:nullptr))
			|| !transfer(dst,N150_RENDER_WRITE,poison,haveResult ? result:nullptr)) return false;
		if (group.count==1) {
			reset(copy ? N150_RENDER_COPY:N150_RENDER_FILL);
			command.blt=group.jobs[0];
		} else {
			reset(N150_RENDER_BATCH);
			command.version=N150_RENDER_BATCH_VERSION;
			command.size=sizeof(group);
			memcpy(command.data,&group,sizeof(group));
			++traffic.blits;
			traffic.packets+=group.count;
		}
		command.source=copy ? src:0;
		command.destination=dst;
		if (!control() || !transfer(dst,N150_RENDER_READ,result)
			|| memcmp(result,expected,kBytes)
			|| (copy && !transfer(src,N150_RENDER_READ,source,nullptr,true))) return false;
		haveResult=true;
		if (copy) {
			haveSource=true;
			next^=1;
		}
		return true;
	}
	bool run(uint8_t* output,uint32_t outPitch,const uint8_t* input,uint32_t inPitch,
		uint32_t width,uint32_t height,uint32_t color) {
		auto* source=inputs[next];
		if (input) memset(source,0x35,kBytes);
		memset(expected,0x6a,kBytes);
		memset(poison,0x6a,kBytes);
		for (uint32_t y=0;y<height;++y) {
			const auto at=y*kPitch;
			if (input) memcpy(source+at,input+size_t(y)*inPitch,width*4);
			paint(expected+at,input ? source+at:nullptr,width,color,255);
			for (uint32_t i=at;i<at+width*4;++i) poison[i]=expected[i]^0xff;
		}
		n150_render_batch group{};
		group.count=1;
		group.jobs[0]={N150_RENDER_VERSION,input ? N150_RENDER_BLT_COPY:N150_RENDER_BLT_FILL,
			N150_RENDER_FORMAT_XRGB8888,width,height,input ? kPitch:0u,kPitch,0,0,
			input ? kBytes:0u,kBytes,color,0};
		if (!submitGroup(group,input!=nullptr)) return false;
		for (uint32_t y=0;y<height;++y)
			memcpy(output+size_t(y)*outPitch,result+y*kPitch,width*4);
		return true;
	}
};

TiledRenderer::~TiledRenderer() { close(); }
bool TiledRenderer::active() const { return fDevice && fDevice->usable; }

bool TiledRenderer::open()
{
	return openDevice(false);
}

bool TiledRenderer::openDevice(bool readyOnly)
{
	if (fClosed || fAttempted) return active();
	fAttempted=true;
	fDevice=new(std::nothrow) Device(fTraffic,fUpload);
	bool waiting=false;
	if (fDevice && fDevice->initialize(readyOnly,waiting)) return true;
	dropDevice();
	if (waiting && fClean) fAttempted=false;
	else ++fCounts.backendFailures;
	return false;
}

bool TiledRenderer::close()
{
	fClosed=true;
	dropDevice();
	return fClean;
}

void TiledRenderer::dropDevice()
{
	if (fDevice) {
		fClean=fDevice->release();
		delete fDevice;
		fDevice=nullptr;
	}
}

// The scroll worker gathers arbitrary dirty pixels into a private
// contiguous v1 tile. Tail pixels are initialized, poisoned and checked
// like the rest of the transfer, but never scattered to the caller.
bool TiledRenderer::copyPacked(uint32_t* pixels,uint32_t count)
{
	if (!active() || !count || count>kWidth*kHeight) return false;
	const uint32_t width=std::min(count,kWidth),height=(count+kWidth-1)/kWidth;
	for (uint32_t i=count;i<width*height;++i) pixels[i]=0;
	auto* data=reinterpret_cast<uint8_t*>(pixels);
	if (fDevice->run(data,kPitch,data,kPitch,width,height,0)) return true;
	++fCounts.backendFailures;
	dropDevice();
	return false;
}

bool TiledRenderer::fill(Surface d,Rect r,uint32_t color,ScreenDamage* damage)
{
	return draw(d,r.x,r.y,nullptr,r,color,255,damage);
}

bool TiledRenderer::copy(Surface d,int32_t dx,int32_t dy,Surface s,Rect r,ScreenDamage* damage)
{
	return composite(d,dx,dy,s,r,255,damage);
}

bool TiledRenderer::composite(Surface d,int32_t dx,int32_t dy,Surface s,Rect r,
	uint8_t opacity,ScreenDamage* damage)
{
	return draw(d,dx,dy,&s,r,0,opacity,damage);
}

// Pack independent, clipped operations into contiguous runs on one
// private 64x32 surface. A colour or operation transition starts a new
// BLT. A dependency, a full list or a full surface starts a new LOAD.
bool TiledRenderer::batch(Surface s,const Op* list,size_t length)
{
	if (fClosed || !s.valid() || (length && !list)) return false;
	for (size_t i=0;i<length;++i) {
		const auto& op=list[i];
		if (!op.copy && (op.x!=op.from.x || op.y!=op.from.y)) return false;
	}
	struct Piece { uint32_t x,y,sx,sy,w,h,at; bool copy; };
	Piece pieces[64];
	n150_render_batch group{};
	unsigned used=0,count=0;
	bool copy=false;
	const auto flush=[&]() {
		if (!count) return;
		auto& device=*fDevice;
		auto* input=device.inputs[device.next];
		memset(input,0x35,kBytes);
		memset(device.expected,0x6a,kBytes);
		memset(device.poison,0x6a,kBytes);
		// Freeze all inputs before committing any destination pixel.
		for (unsigned i=0;i<count;++i) {
			const auto& p=pieces[i];
			if (!p.copy) continue;
			for (unsigned y=0;y<p.h;++y)
				memcpy(input+(p.at+y*p.w)*4,pixel(s,p.sx,p.sy+y),p.w*4);
		}
		for (unsigned i=0;i<group.count;++i) {
			const auto& b=group.jobs[i];
			for (unsigned y=0;y<b.height;++y) {
				const auto at=b.destinationOffset+y*kPitch;
				paint(device.expected+at,b.operation==N150_RENDER_BLT_COPY ? input+at:nullptr,
					b.width,b.color,255);
				for (unsigned j=at;j<at+b.width*4;++j)
					device.poison[j]=device.expected[j]^0xff;
			}
		}
		fTraffic.groupedOps+=count;
		if (device.submitGroup(group,copy)) {
			++fCounts.verifiedTiles;
			for (unsigned i=0;i<count;++i) {
				const auto& p=pieces[i];
				fCounts.verifiedPixels+=p.w*p.h;
				for (unsigned y=0;y<p.h;++y)
					memcpy(pixel(s,p.x,p.y+y),device.result+(p.at+y*p.w)*4,p.w*4);
			}
		} else {
			// Only private surfaces were touched. Discard the uncertain
			// output, never retry the ioctl, commit each logical op once.
			++fCounts.backendFailures;
			for (unsigned i=0;i<count;++i) {
				const auto& p=pieces[i];
				for (unsigned y=0;y<p.h;++y)
					memcpy(pixel(s,p.x,p.y+y),device.expected+(p.at+y*p.w)*4,p.w*4);
				fCounts.cpuPixels+=p.w*p.h;
			}
			++fCounts.cpuTiles;
			dropDevice();
		}
		count=used=0;
		copy=false;
		group={};
	};
	const auto overlap=[](const Piece& a,bool srcA,const Piece& b,bool srcB) {
		const uint64_t ax=srcA?a.sx:a.x,ay=srcA?a.sy:a.y;
		const uint64_t bx=srcB?b.sx:b.x,by=srcB?b.sy:b.y;
		return ax<bx+b.w && bx<ax+a.w && ay<by+b.h && by<ay+a.h;
	};
	for (size_t j=0;j<length;++j) {
		const auto& op=list[j];
		Piece p{};
		p.copy=op.copy;
		if (!clip(op.x,op.from.x,op.from.width,s.width,s.width,p.x,p.sx,p.w)
			|| !clip(op.y,op.from.y,op.from.height,s.height,s.height,p.y,p.sy,p.h)) continue;
		const uint64_t n=uint64_t(p.w)*p.h;
		const auto kind=op.copy ? N150_RENDER_BLT_COPY:N150_RENDER_BLT_FILL;
		bool same=false;
		if (count) {
			const auto& last=group.jobs[group.count-1];
			same=kind==last.operation && (op.copy || last.color==op.color);
			bool barrier=count==64 || (same ? used:((used+63u)&~63u))+n>kWidth*kHeight
				|| (!same && (!fDevice->batches || group.count==N150_RENDER_MAX_BATCH));
			for (unsigned i=0;!barrier && i<count;++i) {
				const auto& prev=pieces[i];
				barrier=overlap(prev,false,p,false) || (p.copy && overlap(prev,false,p,true))
					|| (prev.copy && overlap(prev,true,p,false));
			}
			if (barrier) { flush(); same=false; }
		}
		if (!active() || n>kWidth*kHeight) {
			if (!draw(s,op.x,op.y,op.copy ? &s:nullptr,op.from,op.color,255,nullptr))
				return false;
			continue;
		}
		if (!same) {
			used=(used+63u)&~63u;
			group.jobs[group.count++]={N150_RENDER_VERSION,kind,N150_RENDER_FORMAT_XRGB8888,
				0,0,op.copy ? kPitch:0u,kPitch,op.copy ? used*4:0u,used*4,
				op.copy ? kBytes:0u,kBytes,op.copy ? 0u:op.color,0};
		}
		auto& b=group.jobs[group.count-1];
		p.at=used;
		pieces[count++]=p;
		copy=copy || op.copy;
		used+=uint32_t(n);
		const auto run=used-b.destinationOffset/4;
		b.width=std::min(run,kWidth);
		b.height=(run+kWidth-1)/kWidth;
	}
	flush();
	return true;
}

bool TiledRenderer::draw(Surface d,int32_t dx,int32_t dy,const Surface* input,Rect r,
	uint32_t color,uint8_t opacity,ScreenDamage* damage,bool cpuOnly)
{
	if (fClosed || !d.valid() || (input && !input->valid())
		|| (damage && (!damage->ready() || d.width!=1920 || d.height!=1200))) return false;
	Surface s=input ? *input:d;
	uint32_t x,y,sx,sy,width,height;
	if (!opacity || !clip(dx,r.x,r.width,d.width,s.width,x,sx,width)
		|| !clip(dy,r.y,r.height,d.height,s.height,y,sy,height)) return true;

	// With equal pitch, every byte in an opaque scroll moves by the same
	// displacement. Process rows in memmove order, including for offset
	// views. No full-size snapshot or per-tile calls on the CPU path.
	if ((cpuOnly || !active()) && opacity==255 && (!input || s.pitch==d.pitch)) {
		if (input && size_t(width)*4==d.pitch) {
			// Packed full-width vertical move, including self-overlap.
			memmove(pixel(d,x,y),pixel(s,sx,sy),size_t(height)*d.pitch);
		} else {
			const bool reverse=input && uintptr_t(pixel(d,x,y))>uintptr_t(pixel(s,sx,sy));
			for (uint32_t j=0;j<height;++j) {
				const auto k=reverse ? height-1-j:j;
				paint(pixel(d,x,y+k),input ? pixel(s,sx,sy+k):nullptr,width,color,255);
			}
		}
		// Count the same logical tile coverage as the device path.
		fCounts.cpuTiles+=uint64_t(1+(width-1)/kWidth)*(1+(height-1)/kHeight);
		fCounts.cpuPixels+=uint64_t(width)*height;
		return !damage || damage->add({int32_t(x),int32_t(y),width,height});
	}

	// On the same pixel grid a scroll can traverse each axis opposite
	// to its displacement. A destination pixel then aliases only source
	// in this tile or a tile already consumed. Device::run reads the
	// complete tile before committing any verified pixels to the bitmap.
	const bool scroll=input && opacity==255 && s.pixels==d.pixels && s.pitch==d.pitch;
	const bool reverseX=scroll && x>sx,reverseY=scroll && y>sy;
	// Other aliases (including non-pixel offsets and differing strides)
	// and intermediate opacity retain the snapshot-before-write contract.
	uint8_t* saved=nullptr;
	if (input && !scroll) {
		const auto a=uintptr_t(pixel(s,sx,sy)),b=uintptr_t(pixel(d,x,y));
		const size_t row=size_t(width)*4;
		if (a<b+size_t(height-1)*d.pitch+row && b<a+size_t(height-1)*s.pitch+row) {
			saved=static_cast<uint8_t*>(malloc(row*height));
			if (!saved) return false;
			for (uint32_t j=0;j<height;++j)
				memcpy(saved+j*row,pixel(s,sx,sy+j),row);
			s={saved,row*height,width,height,uint32_t(row)};
			sx=sy=0;
		}
	}
	// The previous readback is private to this operation. Only exact
	// source identity or the same fill can reuse it. Count the replicated
	// pixels as CPU work, never as commands or fresh GPU evidence.
	uint32_t lastW=0,lastH=0;
	for (uint32_t j=0;j<height;) {
		const auto h=std::min(height-j,kHeight);
		const auto ty=reverseY ? height-j-h:j;
		for (uint32_t i=0;i<width;) {
			const auto w=std::min(width-i,kWidth);
			const auto tx=reverseX ? width-i-w:i;
			auto* dst=pixel(d,x+tx,y+ty);
			const auto* src=input ? pixel(s,sx+tx,sy+ty):nullptr;
			bool verified=false;
			if (opacity==255 && !cpuOnly && active()) {
				// A uniform fill also covers the smaller right/bottom
				// edges of this same operation. Copy still needs proof
				// of byte equality, including after any overlapping move.
				bool identical=fDevice->replicate && (src
					? w==lastW && h==lastH : w<=lastW && h<=lastH);
				if (src) for (uint32_t k=0;identical && k<h;++k)
					identical=!memcmp(src+size_t(k)*s.pitch,fDevice->result+k*kPitch,w*4);
				if (identical) {
					for (uint32_t k=0;k<h;++k)
						memcpy(dst+size_t(k)*d.pitch,fDevice->result+k*kPitch,w*4);
					++fTraffic.replicatedTiles;
					fTraffic.replicatedPixels+=w*h;
					++fCounts.cpuTiles;
					fCounts.cpuPixels+=w*h;
					i+=w;
					continue;
				}
				verified=fDevice->run(dst,d.pitch,src,s.pitch,w,h,color);
				lastW=w;
				lastH=h;
				if (!verified) {
					// Release private slots immediately, leave CPU drawing
					// available and never retry an uncertain submission.
					dropDevice();
					++fCounts.backendFailures;
				}
			}
			if (verified) {
				++fCounts.verifiedTiles;
				fCounts.verifiedPixels+=w*h;
			} else {
				// A rejected or unacknowledged private tile has not touched
				// the caller's bitmap. Finish in the same order, including
				// within the current tile. paint uses memmove for each row.
				for (uint32_t k=0;k<h;++k) {
					const size_t row=reverseY ? h-1-k:k;
					paint(dst+row*d.pitch,src ? src+row*s.pitch:nullptr,w,color,opacity);
				}
				++fCounts.cpuTiles;
				fCounts.cpuPixels+=w*h;
			}
			i+=w;
		}
		j+=h;
	}
	free(saved);
	return !damage || damage->add({int32_t(x),int32_t(y),width,height});
}
} // namespace n150_render
