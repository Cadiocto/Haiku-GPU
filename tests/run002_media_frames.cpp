// SPDX-License-Identifier: MIT
// Compare host FFmpeg's decoded, semiplanar rawvideo with the pre-encode
// planar samples through the same bounded publication path as the unit tests.
#include "../experiments/run002/media/Run002SurfaceQueue.h"
#include "run002_yuv_reference.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(int argc,char** argv)
{
	using namespace n150_media;
	using Queue=SurfaceQueue<3>;
	if (argc!=4 || (strcmp(argv[1],"nv12") && strcmp(argv[1],"p010le"))) return 2;
	const bool p010=!strcmp(argv[1],"p010le");
	constexpr uint32_t width=96,height=64;
	const uint32_t pitch=width*(p010 ? 2 : 1);
	const size_t bytes=pitch*height*3/2;
	const LinearSurface layout{bytes,0,pitch*height,width,height,pitch,pitch,p010};
	uint8_t backing[3][width*height*3],ref[width*height*3];
	LinearStorage pool[3]{};
	for (unsigned i=0;i<3;++i) pool[i]={backing[i],sizeof(backing[i]),layout};
	Queue queue;
	assert(queue.configure(pool));

	FILE* source=fopen(argv[2],"rb");
	FILE* decoded=fopen(argv[3],"rb");
	assert(source && decoded);
	Queue::Frame shown{};
	for (unsigned i=0;i<6;++i) {
		const int64_t pts=int64_t(i)*1001000/30;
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
		assert(queue.poll(pts,1000,false,wait,next)==Queue::Event::Display);
		assert(!wait && next.pts==pts && next.base==slot.base);
		uint8_t bgra[width*height*4];
		for (unsigned hd=0;hd<2;++hd) {
			const auto matrix=hd ? SdrMatrix::Limited709 : SdrMatrix::Limited601;
			assert(queue.copyBgra(next.ticket,matrix,bgra,sizeof(bgra),width*4));
			checkBgra(ref,p010,hd,width,height,bgra,width*4);
		}
		if (shown.base) assert(queue.release(shown.ticket));
		shown=next;
	}
	assert(queue.release(shown.ticket) && queue.idle());
	assert(fgetc(source)==EOF && feof(source) && !ferror(source));
	assert(fgetc(decoded)==EOF && feof(decoded) && !ferror(decoded));
	fclose(source);
	fclose(decoded);
	printf("PASS: %s planar + 6 BGRA frames BT.601/709\n",argv[1]);
}
