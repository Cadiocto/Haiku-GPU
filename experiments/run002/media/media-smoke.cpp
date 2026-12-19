// SPDX-License-Identifier: MIT
#include <Application.h>
#include <DataIO.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Run002SmokeFixtures.h"

static bool check(const char* name,const unsigned char* data,size_t bytes)
{
	BMemoryIO source(data,bytes);
	BMediaFile media(&source);
	if (media.InitCheck() != B_OK || media.CountTracks() != 1) {
		printf("media_smoke=%s result=FAIL stage=open status=%d\n",name,int(media.InitCheck()));
		return false;
	}
	BMediaTrack* track = media.TrackAt(0);
	if (!track) { printf("media_smoke=%s result=FAIL stage=track\n",name); return false; }
	media_format fmt{};
	fmt.type = B_MEDIA_RAW_VIDEO;
	fmt.u.raw_video.display.format = B_RGB32;
	fmt.u.raw_video.display.line_width = 64;
	fmt.u.raw_video.display.line_count = 64;
	fmt.u.raw_video.display.bytes_per_row = 256;
	const status_t setup = track->DecodedFormat(&fmt);
	const auto& d = fmt.u.raw_video.display;
	if (setup != B_OK || fmt.type != B_MEDIA_RAW_VIDEO || d.format != B_RGB32
		|| d.line_width != 64 || d.line_count != 64 || d.bytes_per_row != 256) {
		printf("media_smoke=%s result=FAIL stage=format status=%d\n",name,int(setup));
		return false;
	}
	alignas(64) unsigned char out[64*256]{};
	bigtime_t prev = -1;
	for (unsigned i=0;i<3;++i) {
		memset(out,0,sizeof(out));
		int64 frames = 1;
		media_header h{};
		const auto read = track->ReadFrames(out,&frames,&h);
		const auto* left = out + 20*256 + 12*4;
		const auto* right = out + 30*256 + 44*4;
		if (read != B_OK || frames != 1 || h.start_time <= prev || left[2] < 210
			|| left[0] > 45 || left[1] > 45 || right[0] < 210
			|| right[1] > 45 || right[2] > 45) {
			printf("media_smoke=%s result=FAIL stage=frame index=%u status=%d\n",name,i,int(read));
			return false;
		}
		prev = h.start_time;
	}
	printf("media_smoke=%s result=PASS frames=3 path=software\n",name);
	return true;
}

int main()
{
	// Automatic smoke always tests the stock software path, even if a future
	// lab test opts into a VA backend elsewhere.
	unsetenv("RENKU_N150_VAAPI_DEVICE");
	BApplication app("application/x-vnd.N150-run002-media-smoke");
	bool ok=check("H264",kH264,sizeof(kH264));
	ok=check("HEVC",kHEVC,sizeof(kHEVC)) && ok;
	ok=check("VP9",kVP9,sizeof(kVP9)) && ok;
	ok=check("AV1",kAV1,sizeof(kAV1)) && ok;
	puts("hardware_video_decode_tested=0");
	return ok ? 0 : 1;
}
