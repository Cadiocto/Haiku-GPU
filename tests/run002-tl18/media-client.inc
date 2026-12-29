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
