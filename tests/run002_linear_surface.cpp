// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/gmmlib/LinearSurface.h"
#include <assert.h>
#include <initializer_list>
#include <stdio.h>
using n150_media::LinearSurface;
using n150_media::validLinearSurface;
int main()
{
	for (bool p010: {false,true}) {
		const LinearSurface good{16384,0,8192,63,61,128,128,p010};
		assert(validLinearSurface(good));
		for (int i=0;i<8;++i) {
			auto x=good;
			switch(i) {
				case 0: x.width=0; break;
				case 1: x.height=UINT32_MAX; break;
				case 2: x.yPitch=p010?124:62; break;
				case 3: x.uvPitch=p010?126:63; break;
				case 4: x.yOffset=x.uvOffset; break;
				case 5: x.uvOffset=x.bytes-1; break;
				case 6: x.uvOffset=64; break;
				case 7: x.yOffset=UINT64_MAX; break;
			}
			assert(!validLinearSurface(x));
		}
	}
	puts("PASS: NV12/P010 bounds, rounded chroma extents, pitch and plane overlap");
}
