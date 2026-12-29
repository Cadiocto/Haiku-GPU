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
}
