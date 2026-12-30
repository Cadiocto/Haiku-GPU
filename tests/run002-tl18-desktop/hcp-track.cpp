// SPDX-License-Identifier: MIT
#include "N150DirectProtocol.h"
#include <cassert>
#include <cstdio>

int main()
{
	using namespace n150_direct;
	assert(!requestedConnection(nullptr) && !requestedConnection("auto-direct")
		&& !requestedConnection("direct") && !requestedConnection("renku-hcp-extra"));
	assert(requestedConnection("renku-hcp")==trustedHcpIp
		&& requestedConnection("renku-ip")==trustedHighIp);
	unsigned char data[48]{'h','v','c','1'};
	AVCodecParameters p{};
	p.codec_id=AV_CODEC_ID_HEVC;
	p.profile=AV_PROFILE_HEVC_MAIN;
	p.format=AV_PIX_FMT_YUV420P;
	p.width=3840;
	p.height=2160;
	p.field_order=AV_FIELD_PROGRESSIVE;
	AVCodecContext context{};
	context.codec_id=AV_CODEC_ID_HEVC;
	const auto check=[&](AVCodecParameters value,bool valid) {
		remember(data,value,trustedHcpIp);
		assert(!memcmp(data,"hvc1",5));
		assert(restore(data,context,trustedHcpIp)==valid);
		assert(!restore(data,context,trustedHighIp));
		if (valid) assert(!restore(data,context));
	};
	check(p,true);
	p.format=AV_PIX_FMT_YUV420P10LE;
	check(p,false);
	p.profile=AV_PROFILE_HEVC_MAIN_10;
	check(p,true);
	context.codec_id=AV_CODEC_ID_H264;
	assert(!restore(data,context,trustedHcpIp));
	context.codec_id=AV_CODEC_ID_HEVC;
	remember(data,p);
	assert(!restore(data,context,trustedHcpIp) && restore(data,context));
	auto bad=p; bad.video_delay=1; check(bad,false);
	bad=p; bad.field_order=AV_FIELD_UNKNOWN; check(bad,false);
	bad=p; bad.field_order=AV_FIELD_TT; check(bad,false);
	bad=p; bad.width=3842; check(bad,false);
	bad=p; bad.height=2162; check(bad,false);
	bad=p; bad.height=1079; check(bad,false);
	bad=p; bad.codec_id=AV_CODEC_ID_H264; check(bad,false);
	bad=p; bad.profile=AV_PROFILE_UNKNOWN; check(bad,false);
	bad=p; bad.format=AV_PIX_FMT_NONE; check(bad,false);
	bad=p; bad.format=AV_PIX_FMT_YUV420P; check(bad,false);
	bad=p; bad.format=AV_PIX_FMT_YUV444P10LE; check(bad,false);
	puts("PASS HCP Track metadata, modes, depth, dimensions, field order, delay, codec");
	assert(!requestedConnection("renku-vp9-copy") && !requestedConnection("--copy-vp9-10"));
	assert(requestedConnection("renku-vp9-8-copy")==copyVp9_8);
	assert(requestedConnection("renku-vp9-10-copy")==copyVp9_10);
	assert(!requestedConnection("renku-vp9-12-copy"));
	context.codec_id=AV_CODEC_ID_VP9;
	p.codec_id=AV_CODEC_ID_VP9;
	p.width=256;
	p.height=144;
	p.field_order=AV_FIELD_UNKNOWN;
	p.profile=AV_PROFILE_VP9_2;
	const auto tile=[&](AVCodecParameters value,uint32_t expected) {
		assert(vp9Copy(value)==expected);
		const uint32_t choices[]={copyVp9_8,copyVp9_10};
		for (auto mode:choices) {
			remember(data,value,mode);
			assert(restore(data,context,mode)==(mode==expected));
			assert(playbackConnection("auto-direct",true,data)==(mode==expected ? mode:0));
			assert(!playbackConnection("auto-direct",false,data));
			assert(!matchesCodec(mode,1) && !matchesCodec(mode,2) && !matchesCodec(mode,8));
			Track t{};
			t.reserved=mode;
			assert(!t.valid());
		}
	};
	tile(p,copyVp9_10);
	p.field_order=AV_FIELD_PROGRESSIVE;
	tile(p,copyVp9_10);
	p.profile=AV_PROFILE_VP9_0;
	tile(p,0);
	p.format=AV_PIX_FMT_YUV420P;
	tile(p,copyVp9_8);
	bad=p; bad.field_order=AV_FIELD_TT; tile(bad,0);
	bad=p; bad.profile=AV_PROFILE_VP9_2; tile(bad,0);
	bad=p; bad.codec_id=AV_CODEC_ID_AV1; tile(bad,0);
	bad=p; bad.width=254; tile(bad,0);
	bad=p; bad.video_delay=1; tile(bad,0);
	p.width=1920;
	p.height=1080;
	tile(p,copyVp9_8);
	p.profile=AV_PROFILE_VP9_2;
	p.format=AV_PIX_FMT_YUV420P10LE;
	tile(p,copyVp9_10);
	assert(!includedMovie(p,512,[](size_t,void*,size_t)->int64_t { assert(false); return -1; }));
	p.height=1088;
	tile(p,copyVp9_10);
	bad=p; bad.width=1928; tile(bad,0);
	bad=p; bad.height=1096; tile(bad,0);
	bad=p; bad.height=1086; tile(bad,0);
	bad=p; bad.width=8; tile(bad,0);
	puts("PASS VP9 exact track depths, explicit HD, no generic override or automatic HD, rejected on Direct wire");
}
