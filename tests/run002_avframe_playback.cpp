// SPDX-License-Identifier: MIT
// Optional Linux host test with the actual libavutil, no AVFrame stubs or GPU.
#include "../experiments/run002/media/Run002CopySurface.h"
#include "run002_yuv_reference.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(int argc,char** argv)
{
	using namespace n150_media;
	using Player=CpuPlayback<2>;
	if (argc!=4) return 2;
	const bool planar=!strcmp(argv[1],"yuv420p") || !strcmp(argv[1],"yuv420p10le");
	if (!planar && strcmp(argv[1],"nv12") && strcmp(argv[1],"p010le")) return 2;
	const bool p010=!strcmp(argv[1],"p010le") || !strcmp(argv[1],"yuv420p10le");
	constexpr unsigned width=96,height=64,pitchOut=width*4+32;
	const unsigned pitch=width*(p010 ? 2 : 1);
	const unsigned bytes=pitch*height*3/2;
	const LinearSurface layout{bytes,0,pitch*height,width,height,pitch,pitch,p010};
	uint8_t backing[2][width*height*3],ref[width*height*3],bits[2][pitchOut*height];
	LinearStorage pool[]{{backing[0],sizeof(backing[0]),layout},
		{backing[1],sizeof(backing[1]),layout}};
	for (unsigned hd=0;hd<2;++hd) {
		FILE* source=fopen(argv[2],"rb");
		FILE* decoded=fopen(argv[3],"rb");
		assert(source && decoded);
		Player player;
		assert(player.configure(pool,hd ? SdrMatrix::Limited709 : SdrMatrix::Limited601));
		uint8_t* shown=nullptr;
		unsigned presented=0;
		for (unsigned i=0;i<6;++i) {
			auto* frame=av_frame_alloc();
			assert(frame);
			frame->width=width;
			frame->height=height;
			frame->pts=int64_t(i)*1001000/30;
			frame->format=planar ? (p010 ? AV_PIX_FMT_YUV420P10LE : AV_PIX_FMT_YUV420P)
				: (p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12);
			assert(av_frame_get_buffer(frame,128)==0);
			for (unsigned p=0;p<(planar ? 3u:2u);++p) {
				const unsigned row=p && planar ? pitch/2 : pitch;
				assert(frame->linesize[p]>int(row));
				for (unsigned y=0;y<(p ? height/2 : height);++y)
					assert(fread(frame->data[p]+y*frame->linesize[p],1,row,decoded)==row);
			}
			assert(fread(ref,1,bytes,source)==bytes);
			const int64_t pts=frame->pts;
			assert(player.push(pts,frame)==Player::Push::Accepted);
			// Poison the complete CPU allocation and end its lifetime before
			// conversion. No data or reference may be borrowed past push().
			assert(av_frame_is_writable(frame));
			memset(frame->buf[0]->data,0xfe,frame->buf[0]->size);
			av_frame_free(&frame);
			assert(!frame);
			Player::Bitmap back{bits[i%2],sizeof(bits[0]),pitchOut};
			memset(back.bits,0xa5,back.length);
			int64_t wait=-1;
			auto onSwap=[&](Player::Bitmap next,int64_t stamp) {
				assert(stamp==pts && next.bits==back.bits && shown!=next.bits);
				checkBgra(ref,p010,hd,width,height,next.bits,next.pitch);
				for (unsigned y=0;y<height;++y)
					for (unsigned x=width*4;x<pitchOut;++x)
						assert(next.bits[y*pitchOut+x]==0xa5);
				shown=next.bits;
				++presented;
				return true;
			};
			assert(player.present(back,[pts]{return pts;},1000,false,wait,onSwap)
				==Player::Event::Display && !wait);
			if (i==2) player.seek();
		}
		assert(presented==6 && player.close([&](Player::Bitmap old){return shown==old.bits;}));
		assert(fgetc(source)==EOF && feof(source) && !ferror(source));
		assert(fgetc(decoded)==EOF && feof(decoded) && !ferror(decoded));
		fclose(source);
		fclose(decoded);
	}
	printf("PASS libavutil AVFrame %s: 12 padded frames, freed before conversion, seek and detach\n",argv[1]);
}
