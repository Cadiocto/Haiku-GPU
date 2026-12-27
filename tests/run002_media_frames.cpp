// SPDX-License-Identifier: MIT
// Compare host FFmpeg's decoded, semiplanar rawvideo with the pre-encode
// planar samples through the same bounded publication path as the unit tests.
#include "../experiments/run002/media/Run002SurfaceQueue.h"
#include "run002_yuv_reference.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <initializer_list>

template<unsigned width,unsigned height,unsigned frames,unsigned padding>
static int check(char** argv)
{
	using namespace n150_media;
	using Queue=SurfaceQueue<3>;
	const bool p010=!strcmp(argv[1],"p010le");
	const uint32_t pitch=width*(p010 ? 2 : 1);
	const size_t bytes=pitch*height*3/2;
	const LinearSurface layout{bytes,0,pitch*height,width,height,pitch,pitch,p010};
	static uint8_t backing[3][width*height*3],ref[width*height*3];
	LinearStorage pool[3]{};
	for (unsigned i=0;i<3;++i) pool[i]={backing[i],sizeof(backing[i]),layout};
	Queue queue;
	assert(queue.configure(pool));

	FILE* output=argv[6] ? fopen(argv[6],"wb") : nullptr;
	assert(!argv[6] || output);
	FILE* source=fopen(argv[2],"rb");
	FILE* decoded=fopen(argv[3],"rb");
	FILE* stamps=fopen(argv[4],"r");
	assert(source && decoded && stamps);
	Queue::Frame shown{};
	using Timer=std::chrono::steady_clock;
	std::chrono::nanoseconds elapsed{};
	for (unsigned i=0;i<frames;++i) {
		long ms=-1;
		assert(fscanf(stamps,"%ld",&ms)==1 && ms>=0 && ms<1000);
		const int64_t pts=int64_t(ms)*1000;
		const auto delta=pts-shown.pts;
		if (i==0) assert(pts==0);
		else if (i==3) assert(delta>=99000 && delta<=101000);
		else assert(delta>=33000 && delta<=34000);
		Queue::Ticket ticket;
		LinearStorage slot{};
		assert(queue.begin(pts,ticket,slot) && slot.base!=shown.base);
		assert(fread(slot.base,1,bytes,decoded)==bytes);
		assert(fread(ref,1,bytes,source)==bytes);
		if (queue.complete(ticket,ref,bytes)!=Queue::Completion::Ready) {
			fprintf(stderr,"decoded %s mismatch on frame %u\n",argv[1],i);
			return 1;
		}
		int64_t wait=-1;
		Queue::Frame next{};
		if (i) {
			assert(queue.poll(shown.pts,1000,false,wait,next)==Queue::Event::Early);
			assert(!next.base && wait==delta);
			assert(queue.poll(pts-1,1000,false,wait,next)==Queue::Event::Wait);
			assert(!next.base && wait==1);
		}
		assert(queue.poll(pts,1000,false,wait,next)==Queue::Event::Display);
		assert(!wait && next.pts==pts && next.base==slot.base);
		using R=VideoRotation;
		// width >= height for both fixtures. Reserve padding for the taller orientation.
		static uint8_t bgra[width*(height*4+padding)];
		for (unsigned hd=0;hd<2;++hd) {
			const auto matrix=hd ? SdrMatrix::Limited709 : SdrMatrix::Limited601;
			for (auto angle:{R::None,R::Right,R::Half,R::Left}) {
				const bool quarter=angle==R::Right || angle==R::Left;
				const unsigned rows=quarter ? width : height;
				const unsigned line=(quarter ? height : width)*4;
				const unsigned stride=line+padding;
				memset(bgra,0xcc,sizeof(bgra));
				const auto start=Timer::now();
				assert(queue.copyBgra(next.ticket,matrix,bgra,rows*stride-padding,stride,angle));
				elapsed+=std::chrono::duration_cast<std::chrono::nanoseconds>(Timer::now()-start);
				checkBgra(ref,p010,hd,width,height,bgra,stride,unsigned(angle));
				if (output && hd && angle==R::None) {
					for (unsigned y=0;y<rows;++y)
						assert(fwrite(bgra+y*stride,1,line,output)==line);
				}
				for (unsigned y=0;y<rows;++y) for (unsigned x=line;x<stride;++x)
					assert(bgra[y*stride+x]==0xcc);
			}
		}
		if (shown.base) assert(queue.release(shown.ticket));
		shown=next;
	}
	assert(queue.release(shown.ticket) && queue.idle());
	assert(fgetc(source)==EOF && feof(source) && !ferror(source));
	assert(fgetc(decoded)==EOF && feof(decoded) && !ferror(decoded));
	long extra;
	assert(fscanf(stamps,"%ld",&extra)==EOF && feof(stamps) && !ferror(stamps));
	if (output) assert(fclose(output)==0);
	fclose(stamps);
	fclose(source);
	fclose(decoded);
	printf("PASS: %s %s, BT.601/709 0/90/180/270, %u CPU conversions wall_us=%lld "
		"(simulated clock, no display)\n",argv[1],
		frames>1 ? "probed PTS with gap" : "portrait pitch 4800",
		frames*8,static_cast<long long>(elapsed.count()/1000));
	return 0;
}

int main(int argc,char** argv)
{
	if ((argc!=6 && argc!=7) || (strcmp(argv[1],"nv12") && strcmp(argv[1],"p010le"))) return 2;
	if (!strcmp(argv[5],"96x64")) return check<96,64,6,16>(argv);
	if (!strcmp(argv[5],"1920x1200")) return check<1920,1200,1,0>(argv);
	return 2;
}
