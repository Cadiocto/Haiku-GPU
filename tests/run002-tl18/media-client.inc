// SPDX-License-Identifier: MIT
// Same open, ioctl dispatch and close as the display fixture. All calls
// reach NativeRenderDriver. Session pointers emulate the OS fd table.
#include "N150AvcIdrProbe.h"
#include "RenderMediaAbi.h"
int mediaOpen(int32_t worker)
{
	team=worker;
	return open(RENKU_N150_RENDER_DEVICE,O_RDWR);
}
void mediaClose(int fd)
{
	team=53; // Final VFS scrub can run after the original team has left.
	assert(close(fd)==0);
}
status_t mediaCommand(int fd,renku_vld_control& q)
{
	q.in.abi=RENKU_VLD_ABI;
	q.in.size=sizeof(q);
	return hooks->control(sessions[fd-kFd],RENKU_N150_MEDIA_VLD,&q,sizeof(q));
}
status_t mediaQueryTest(int fd,int32_t worker,uint32_t mask)
{
	team=worker;
	renku_n150_media_caps c{1,32,0,0,0,0,0,0};
	const auto rc=hooks->control(sessions[fd-kFd],RENKU_N150_MEDIA_QUERY,&c,sizeof(c));
	assert(c.codecs==mask && c.capabilities==(mask ? 15u:0u));
	if (mask) assert(c.pci_identity==0x46d48086 && c.pci_subsystem==0x80391e50 && !c.revision);
	return rc;
}
status_t mediaBind(int fd,uint32_t serial,uint32_t profile,uint64_t& context)
{
	const bool hcp=profile==RENKU_HEVC_MAIN10 || profile==RENKU_HEVC_MAIN;
	const uint64_t owner=uint64_t(serial)<<32;
	renku_vld_control q{};
	q.in.op=RENKU_VLD_LIMITS;
	assert(mediaCommand(fd,q)==B_OK && q.out.owner==owner && (q.out.profiles&profile));
	if (profile==RENKU_AVC_HIGH_IP || profile==RENKU_AVC_HIGH_IDR) {
		static_assert(RENKU_N150_MEDIA_QUERY==0x4e150020 && RENKU_N150_MEDIA_VLD==0x4e150021);
		static_assert(RENKU_AVC_HIGH_IP==1024 && RENKU_VLD_SUBMIT==3);
		assert(q.out.profiles==1536 && q.out.max_width==1920 && q.out.max_height==1088);
	}
	uint32_t targets[20]{};
	for (unsigned i=0;i<20;++i) targets[i]=i+1;
	q={};
	q.in.op=RENKU_VLD_BIND;
	q.in.owner=owner;
	q.in.width=hcp ? 3840:1920;
	q.in.height=hcp ? 2160:1088;
	q.in.count=20;
	q.in.bytes=sizeof(targets);
	q.in.address=uintptr_t(targets);
	q.in.profile=RENKU_AV1_MAIN;
	assert(mediaCommand(fd,q)==B_BAD_VALUE && !q.out.context);
#ifdef N150_DESKTOP_TILE_FILE
	if (profile==RENKU_VP9_0 || profile==RENKU_VP9_2) {
		q.in.width=q.in.height=64;
		q.in.profile=profile==RENKU_VP9_0 ? RENKU_VP9_2:RENKU_VP9_0;
	} else
#endif
	q.in.profile=RENKU_VP9_0;
	assert(mediaCommand(fd,q)==B_BAD_VALUE && !q.out.context);
	q.in.profile=profile;
	const auto rc=mediaCommand(fd,q);
	if (rc==B_OK) {
		assert(q.out.context==(owner|1));
		context=q.out.context;
	}
	return rc;
}
void mediaDrop(int fd,uint64_t context)
{
	renku_vld_control q{};
	q.in.op=RENKU_VLD_UNBIND;
	q.in.owner=context&~uint64_t(UINT32_MAX);
	q.in.context=context;
	assert(mediaCommand(fd,q)==B_OK);
}
void mediaDenyLoad(int fd)
{
	using namespace n150_media;
	AvcIdrProbe probe;
	assert(probe.run([&](renku_vld_control& q) {
		return mediaCommand(fd,q)==B_OK;
	})==AvcIdrProbe::Submit);
}
#ifdef N150_TEST_MEDIA_FFMPEG
extern "C" int testPrivateDecoder(const char*,uint32_t,int (*)(int32_t),int (*)(int,uint32_t,void*,size_t));
void mediaFfmpeg(uint32_t profile)
{
	const int fd=testPrivateDecoder(getenv("N150_TEST_MEDIA_DSO"),profile,mediaOpen,
		[](int file,uint32_t op,void* data,size_t n) {
			assert(file>=kFd && file<kFd+8 && sessions[file-kFd] && team==55);
			return hooks->control(sessions[file-kFd],op,data,n)==B_OK ? 0:-1;
		});
	mediaClose(fd);
}
#endif
#ifdef N150_DESKTOP_TILE_FILE
#include <va/va.h>
// Genuine VP9 key packets from libvpx-vp9 (lossless, speed 8, deadline
// realtime, one thread, one 64x64 black frame, yuv420p and yuv420p10le).
// The ioctl fixture never executes a LOAD. Reject on the first GGTT claim.
void mediaTileDenyLoad(int fd,uint64_t context,uint32_t profile)
{
	static constexpr uint8_t eight[]={
		0x82,0x49,0x83,0x42,0x00,0x03,0xf0,0x03,0xf6,0x00,0x38,0x24,0x1c,0x18,0x00,0x00,
		0x00,0x20,0x00,0x00,0x6b,0x43,0xff,0xff,0xff,0x6b,0xfc,0x1f,0xff,0xff,0xf6,0xbf,
		0xc1,0xff,0xff,0xff,0x6b,0xfc,0x1f,0xff,0xff,0xf6,0xbf,0xc1,0xff,0xff,0xff,0x6b,
		0xfc,0x1f,0xff,0xff,0xf6,0xbf,0xc1,0xff,0xff,0xff,0x6b,0xfc,0x1f,0xff,0xff,0xf6,
		0xbf,0xc0,0x00,0x00,0x00,0x00,0x00,0xcc,0xa5,0x00};
	static constexpr uint8_t ten[]={
		0x92,0x49,0x83,0x42,0x00,0x01,0xf8,0x01,0xfb,0x00,0x1c,0x12,0x0e,0x0c,0x00,0x00,
		0x00,0x10,0x00,0x00,0x6b,0x43,0xff,0xff,0xff,0xb7,0xeb,0x43,0x1f,0xff,0xff,0xfb,
		0x7e,0xb4,0x31,0xff,0xff,0xff,0xb7,0xeb,0x43,0x1f,0xff,0xff,0xfb,0x7e,0xb4,0x31,
		0xff,0xff,0xff,0xb7,0xeb,0x43,0x1f,0xff,0xff,0xfb,0x7e,0xb4,0x31,0xff,0xff,0xff,
		0xb7,0xeb,0x43,0x1f,0xff,0xff,0xfb,0x7e,0xb4,0x30,0x00,0x00,0x00,0x02,0x3f,0xf9,
		0x78,0x19,0xdf,0xbb,0x00,0x5d,0x8f,0x00};
	const bool deep=profile==RENKU_VP9_2;
	VADecPictureParameterBufferVP9 p{};
	p.frame_width=p.frame_height=64;
	p.bit_depth=deep ? 10:8;
	p.profile=deep ? 2:0;
	p.frame_header_length_in_bytes=18;
	p.first_partition_size=2;
	auto& f=p.pic_fields.bits;
	f.subsampling_x=f.subsampling_y=f.show_frame=f.lossless_flag=1;
	f.frame_parallel_decoding_mode=f.refresh_frame_context=1;
	for (auto& ref:p.reference_frames) ref=VA_INVALID_ID;
	VASliceParameterBufferVP9 s{};
	s.slice_data_size=deep ? sizeof(ten):sizeof(eight);
	s.slice_data_flag=VA_SLICE_DATA_FLAG_ALL;
	auto& seg=s.seg_param[0];
	seg.luma_dc_quant_scale=seg.luma_ac_quant_scale=4;
	seg.chroma_dc_quant_scale=seg.chroma_ac_quant_scale=4;
	const renku_vld_part parts[]={
		{uintptr_t(&p),VAPictureParameterBufferType,sizeof(p)},
		{uintptr_t(&s),VASliceParameterBufferType,sizeof(s)},
		{uintptr_t(deep ? ten:eight),VASliceDataBufferType,s.slice_data_size}};
	renku_vld_control q{};
	auto& x=q.in;
	x.op=RENKU_VLD_SUBMIT;
	x.owner=context&~uint64_t(UINT32_MAX);
	x.context=context;
	x.sequence=1;
	x.target=1;
	x.address=uintptr_t(parts);
	x.count=3;
	x.bytes=sizeof(p)+sizeof(s)+s.slice_data_size;
	x.profile=deep ? RENKU_VP9_0:RENKU_VP9_2;
	assert(mediaCommand(fd,q)==B_BAD_VALUE && !q.out.result);
	x.profile=profile;
	const auto rc=mediaCommand(fd,q);
	fprintf(stderr,"VP9 render profile=%u first SUBMIT rc=%d\n",profile,int(rc));
	assert(rc==B_BUSY && !q.out.result);
	assert(mediaCommand(fd,q)==B_NOT_ALLOWED && !q.out.result);
}
#endif
