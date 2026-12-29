// SPDX-License-Identifier: MIT
// Linux-only bridge to the RAM fixture. No VA display or VLD payload is
// injected into FFmpeg. Only the device fd, QUERY and LIMITS are modeled.
#include "Run002StreamWorker.h"
#include "Gen12Entropy.h"
#include "RenderMediaVld.h"
#include "RenderMediaAbi.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <unistd.h>
#if defined(__HAIKU__) || LIBAVCODEC_VERSION_MAJOR != 60
#error "Private FFmpeg 6 Linux test only"
#endif

using n150_tiles::Gen12Defaults;
void setupDefaults(Gen12Defaults&);
int tileFileDispatch(renku_vld_control&,const Gen12Defaults&);
namespace {
constexpr unsigned width=N150_TILE_WIDTH,height=N150_TILE_HEIGHT;
constexpr uint64_t owner=UINT64_C(9)<<32;
Gen12Defaults defaults{};
int original=-1,duplicate=-1;
bool av1=false,ten=false,stale=false;
uint32_t profile=0;
unsigned queries=0,limits=0,bindings=0,submits=0,waits=0,reads=0,unbinds=0;
uint32_t target=0,decoded[6]{};
unsigned replay=0;
uint32_t displayTarget()
{
	return replay && reads==6 ? decoded[replay-1]:target;
}
uint64_t totalBytes=0,packed=0;
void control(renku_vld_control& q)
{
	const auto x=q.in;
	assert(x.abi==RENKU_VLD_ABI && x.size==sizeof(q) && !x.reserved);
	if (x.op==RENKU_VLD_LIMITS) {
		assert(!x.owner && !x.context && !limits++);
		q.out={owner,0,0,0,RENKU_VLD_OK,profile,width,height,0};
		return;
	}
	assert(limits==1 && x.owner==owner && !unbinds);
	if (x.op==RENKU_VLD_BIND) {
		assert(!bindings++ && !x.context && x.profile==profile && x.width==width && x.height==height
			&& x.count>=2 && x.count<=RENKU_VLD_MAX_TARGETS && x.bytes==x.count*sizeof(uint32_t));
	} else assert(bindings==1 && x.context==(owner|1));
	if (x.op==RENKU_VLD_SUBMIT) {
		assert(x.sequence==submits+1 && x.profile==profile && x.count>=3 && x.target
			&& x.count<=RENKU_VLD_MAX_PARTS && submits==waits && submits==reads);
		const auto* parts=reinterpret_cast<const renku_vld_part*>(x.address);
		for (unsigned i=2;i<x.count;i+=2) packed+=parts[i].bytes;
		assert(submits<6);
		decoded[submits]=target=x.target;
		++submits;
	}
	assert(!tileFileDispatch(q,defaults));
	assert(!memcmp(&x,&q.in,sizeof(x)) && q.out.context==(owner|1) && q.out.owner==owner
		&& q.out.sequence==x.sequence && q.out.target==x.target);
	switch (x.op) {
		case RENKU_VLD_BIND:
		case RENKU_VLD_SUBMIT: assert(q.out.result==RENKU_VLD_OK); break;
		case RENKU_VLD_WAIT:
			assert(q.out.result==RENKU_VLD_VISIBLE && x.target==target && x.sequence==submits
				&& ++waits==submits);
			break;
		case RENKU_VLD_READ:
			assert(q.out.result==RENKU_VLD_OK && x.target==displayTarget()
				&& x.sequence==(reads==6 ? replay:waits) && reads<=6
				&& q.out.bytes==x.bytes && x.bytes==width*height*3u/(ten ? 1:2));
			if (reads==6) assert(replay && submits==6 && waits==6 && x.target!=target);
			else assert(reads+1==waits);
			++reads;
			totalBytes+=x.bytes;
			break;
		case RENKU_VLD_UNBIND:
			assert(q.out.result==RENKU_VLD_OK && reads==6+unsigned(replay!=0) && !unbinds++);
			break;
		default: abort();
	}
}
// Reuse one image, as in the Direct transfer path. Compare the mapped
// planes in place with a separately decoded reference, then release the
// mapping before returning the surface to FFmpeg.
struct Consumer {
	FILE* pixels;
	VAImage image{};
	VADisplay display=nullptr;
	int64_t stamp=-1;
	unsigned frames=0;
	uint32_t current=0;
	uint64_t checked=0;
	bool offer(VADisplay d,const AVFrame& frame,int64_t time)
	{
		current=displayTarget();
		assert(d && frame.format==AV_PIX_FMT_VAAPI && frame.width==int(width)
			&& frame.height==int(height) && time>stamp && current==uintptr_t(frame.data[3]));
		const unsigned pitch=width*(ten ? 2:1);
		if (!frames) {
			display=d;
			VAImageFormat fmt{};
			fmt.fourcc=ten ? VA_FOURCC_P010:VA_FOURCC_NV12;
			fmt.byte_order=VA_LSB_FIRST;
			fmt.bits_per_pixel=ten ? 24:12;
			assert(!vaCreateImage(d,&fmt,width,height,&image));
			assert(image.width==width && image.height==height && image.num_planes==2
				&& image.format.fourcc==fmt.fourcc && image.pitches[0]==pitch && image.pitches[1]==pitch
				&& image.offsets[0]==0 && image.offsets[1]==pitch*height && image.data_size==pitch*height*3/2);
		}
		assert(display==d && !vaGetImage(d,current,0,0,width,height,image.image_id));
		void* bytes=nullptr;
		assert(!vaMapBuffer(d,image.buf,&bytes) && bytes);
		assert(vaGetImage(d,current,0,0,width,height,image.image_id)!=VA_STATUS_SUCCESS);
		uint8_t row[2*width];
		for (unsigned p=0;p<2;++p) {
			const auto* data=static_cast<const uint8_t*>(bytes)+image.offsets[p];
			for (unsigned y=0;y<(height>>p);++y) {
				assert(fread(row,1,pitch,pixels)==pitch && !memcmp(data+pitch*y,row,pitch));
				checked+=pitch;
			}
		}
		assert(!vaUnmapBuffer(d,image.buf) && reads==++frames);
		stamp=time;
		return true;
	}
	bool retired(const AVFrame& frame) { return current==uintptr_t(frame.data[3]); }
};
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
	return original;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(original>=0 && fd!=original && fcntl(fd,F_GETFD)==FD_CLOEXEC);
	if (duplicate<0) duplicate=fd;
	assert(fd==duplicate);
	va_list ap;
	va_start(ap,op);
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* c=va_arg(ap,renku_n150_media_caps*);
		const renku_n150_media_caps empty{1,32,0,0,0,0,0,0};
		assert(va_arg(ap,size_t)==sizeof(*c) && !memcmp(c,&empty,sizeof(*c)));
		*c={1,32,0x46d48086,0x80391e50,15,av1 ? RENKU_N150_CODEC_AV1:RENKU_N150_CODEC_VP9,0,0};
		if (++queries>1 && stale) ++c->pci_subsystem;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		control(*q);
	}
	va_end(ap);
	return 0;
}
int main(int argc,char** argv)
{
	assert(argc==4 || argc==5);
	const bool depth=argc==5 && !strcmp(argv[4],"depth");
	stale=argc==5 && !strcmp(argv[4],"stale");
	if (argc==5 && !strncmp(argv[4],"show-",5) && strlen(argv[4])==6
		&& argv[4][5]>='1' && argv[4][5]<='5') replay=argv[4][5]-'0';
	assert(argc==4 || depth || stale || replay);
	av1=!strcmp(argv[2],"av1");
	ten=!strcmp(argv[3],"10");
	assert((av1 || !strcmp(argv[2],"vp9")) && (ten || !strcmp(argv[3],"8")));
	const bool advertisedTen=ten!=depth;
	profile=av1 ? (advertisedTen ? RENKU_AV1_MAIN10:RENKU_AV1_MAIN)
		:(advertisedTen ? RENKU_VP9_2:RENKU_VP9_0);
	setupDefaults(defaults);
	AVFormatContext* format=nullptr;
	assert(!avformat_open_input(&format,argv[1],nullptr,nullptr));
	assert(!avformat_find_stream_info(format,nullptr) && format->nb_streams==1);
	auto* stream=format->streams[0];
	auto* src=avcodec_alloc_context3(avcodec_find_decoder_by_name(argv[2]));
	assert(src && !avcodec_parameters_to_context(src,stream->codecpar));
	src->pkt_timebase={1,1000000};
	auto* p=av_packet_alloc();
	assert(p);
	Consumer out{fopen(replay ? "show.raw":"pixels.raw","rb")};
	assert(out.pixels);
	{
		n150_stream::Decoder decoder;
		int rc=decoder.openSurfaces(*src);
		for (; !rc;) {
			rc=decoder.receiveSurface(out);
			if (rc==AVERROR(EAGAIN)) {
				const auto next=av_read_frame(format,p);
				assert(!next || next==AVERROR_EOF);
				if (!next) av_packet_rescale_ts(p,stream->time_base,src->pkt_timebase);
				rc=decoder.sendSurfacePacket(next ? nullptr:p);
				av_packet_unref(p);
			} else if (!rc) assert(decoder.retireSurface(out));
		}
		if (depth || stale) {
			assert(rc<0 && rc!=AVERROR_EOF && rc!=AVERROR(EAGAIN) && !out.frames);
			assert(!bindings && !submits && !unbinds && limits==unsigned(depth));
		} else {
			assert(rc==AVERROR_EOF && out.frames==6+unsigned(replay!=0) && fgetc(out.pixels)==EOF);
			assert(!vaDestroyImage(out.display,out.image.image_id) && decoder.closeSurfaces());
		}
	}
	assert(!fclose(out.pixels));
	av_packet_free(&p);
	avcodec_free_context(&src);
	avformat_close_input(&format);
	assert(queries>=2 && original>=0 && duplicate>=0);
	assert(fcntl(original,F_GETFD)==-1 && errno==EBADF);
	assert(fcntl(duplicate,F_GETFD)==-1 && errno==EBADF);
	if (depth || stale) {
		printf("PASS FFmpeg6 private reject %s %s-bit reason=%s bind=0 fds=closed VCS=NOT_RUN\n",
			argv[2],argv[3],argv[4]);
		return 0;
	}
	assert(limits==1 && bindings==1 && unbinds==1 && submits==6 && reads==6+unsigned(replay!=0)
		&& waits==6 && out.checked==totalBytes && packed>0);
	if (replay) printf("PASS show_existing_frame %s %s-bit prior=%u submit=6 wait=6 read=7 VCS=NOT_RUN\n",
		argv[2],argv[3],replay);
	printf("PASS FFmpeg6 private loader %s %s-bit profile=%u %ux%u frames=%u image_alloc=1 mapped_B=%llu packed_B=%llu VCS=NOT_RUN\n",
		argv[2],argv[3],profile,width,height,reads,(unsigned long long)totalBytes,(unsigned long long)packed);
}
