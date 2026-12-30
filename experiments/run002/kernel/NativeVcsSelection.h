// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_SELECTION_H
#define RENKU_RUN002_NATIVE_VCS_SELECTION_H
// Used *after* LiveRecipient and the immutable board reference have been
// checked. A launch argument can narrow a grant to one already measured
// family. It is never authentication or a substitute for BIND validation.
struct NativeVcsSelection {
	static constexpr uint32_t avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
	static constexpr uint32_t hevc=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
	static constexpr uint32_t vp9=RENKU_VP9_0|RENKU_VP9_2;
	static uint32_t choose(uint32_t measured,const char (&args)[64])
	{
		constexpr char prefix[]="/boot/system/data/n150-va/n150-va-direct ";
		if (!measured || !memchr(args,0,sizeof(args))
			|| strncmp(args,prefix,sizeof(prefix)-1)) return 0;
		const char* mode=args+sizeof(prefix)-1;
		// team_info.args contains at most 63 bytes plus NUL. Both HEVC
		// names share the same truncated prefix. The worker must check the
		// exact bit depth before accepting any compressed packet.
		if (!strcmp(mode,"--verify-stream hevc-m") || !strcmp(mode,"--copy-hevc"))
			return measured&hevc;
		if (!strcmp(mode,"--verify-stream vp9-8") || !strcmp(mode,"--copy-vp9-8"))
			return measured&RENKU_VP9_0;
		if (!strcmp(mode,"--verify-stream vp9-10") || !strcmp(mode,"--copy-vp9-10"))
			return measured&RENKU_VP9_2;
		if ((!strcmp(mode,"--verify-stream h264-i") || !strcmp(mode,"--copy-avc")
			|| !strcmp(mode,"--direct")) && (measured&avc)==avc) return avc;
		return 0;
	}
};
#endif
