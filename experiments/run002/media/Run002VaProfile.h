// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_PROFILE_H
#define RENKU_RUN002_VA_PROFILE_H

#include <va/va.h>
#include "../render/RenderMediaAbi.h"

namespace n150_media {

// A VLD configuration probe does not allocate decode targets or submit work.
// Keep both statuses. A failed destroy leaves ownership with the caller.
struct VaProbe {
	VAStatus query;
	VAStatus cleanup=VA_STATUS_SUCCESS;
	VAConfigID retained=VA_INVALID_ID;
	bool advertised() const { return query==VA_STATUS_SUCCESS && cleanup==VA_STATUS_SUCCESS; }
};

namespace detail {
inline bool decodeLimits(const VASurfaceAttrib* attrs,unsigned count,
	uint32_t fourcc,unsigned width,unsigned height)
{
	unsigned limits[4]{};
	bool format=false;
	for (unsigned i=0;i<count;++i) {
		const auto& attr=attrs[i];
		if (attr.type==VASurfaceAttribPixelFormat) {
			if ((attr.flags&VA_SURFACE_ATTRIB_SETTABLE)
				&& attr.value.type==VAGenericValueTypeInteger
				&& uint32_t(attr.value.value.i)==fourcc) format=true;
			continue;
		}
		if (attr.type<VASurfaceAttribMinWidth || attr.type>VASurfaceAttribMaxHeight) continue;
		auto& bound=limits[attr.type-VASurfaceAttribMinWidth];
		if (bound || !(attr.flags&VA_SURFACE_ATTRIB_GETTABLE)
			|| attr.value.type!=VAGenericValueTypeInteger || attr.value.value.i<=0)
			return false;
		bound=unsigned(attr.value.value.i);
	}
	return format && limits[0] && limits[2] && limits[0]<=width && width<=limits[1]
		&& limits[2]<=height && height<=limits[3];
}
}

// Use a validated native codec mask and the initialized VA display for that
// same endpoint. Dimensions refer to the coded allocation, before cropping.
inline VaProbe probeVaDecode(VADisplay display,uint32_t codecs,VAProfile profile,
	unsigned bits,unsigned width,unsigned height)
{
	if (!display || !width || !height || width>16384 || height>16384
		|| (bits!=8 && bits!=10)) return {VA_STATUS_ERROR_INVALID_PARAMETER};
	const bool ten=bits==10;
	uint32_t codec=0;
	switch (profile) {
		case VAProfileH264ConstrainedBaseline:
		case VAProfileH264Main:
		case VAProfileH264High: if (!ten) codec=RENKU_N150_CODEC_H264; break;
		case VAProfileHEVCMain: if (!ten) codec=RENKU_N150_CODEC_HEVC; break;
		case VAProfileHEVCMain10: if (ten) codec=RENKU_N150_CODEC_HEVC; break;
		case VAProfileVP9Profile0: if (!ten) codec=RENKU_N150_CODEC_VP9; break;
		case VAProfileVP9Profile2: if (ten) codec=RENKU_N150_CODEC_VP9; break;
		case VAProfileAV1Profile0: codec=RENKU_N150_CODEC_AV1; break;
		default: break;
	}
	if (!(codec&codecs)) return {VA_STATUS_ERROR_UNSUPPORTED_PROFILE};

	const uint32_t target=ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420;
	VAConfigAttrib rt{VAConfigAttribRTFormat,VA_ATTRIB_NOT_SUPPORTED};
	const auto entry=VAEntrypointVLD;
	auto status=vaGetConfigAttributes(display,profile,entry,&rt,1);
	if (status!=VA_STATUS_SUCCESS) return {status};
	if (rt.type!=VAConfigAttribRTFormat || rt.value==VA_ATTRIB_NOT_SUPPORTED
		|| !(rt.value&target)) return {VA_STATUS_ERROR_UNSUPPORTED_RT_FORMAT};
	rt.value=target;
	VAConfigID config=VA_INVALID_ID;
	status=vaCreateConfig(display,profile,entry,&rt,1,&config);
	if (status!=VA_STATUS_SUCCESS) return {status};
	if (config==VA_INVALID_ID) return {VA_STATUS_ERROR_INVALID_CONFIG};

	// num_attribs is an input capacity. An oversized list or a driver
	// unable to report both dimension bounds is inconclusive.
	constexpr unsigned capacity=64;
	VASurfaceAttrib attrs[capacity]{};
	unsigned n=capacity;
	status=vaQuerySurfaceAttributes(display,config,attrs,&n);
	if (status==VA_STATUS_SUCCESS && (n>capacity || !detail::decodeLimits(attrs,n,
		ten ? VA_FOURCC_P010 : VA_FOURCC_NV12,width,height)))
		status=VA_STATUS_ERROR_ATTR_NOT_SUPPORTED;
	const auto cleanup=vaDestroyConfig(display,config);
	return {status,cleanup,cleanup==VA_STATUS_SUCCESS ? VA_INVALID_ID : config};
}

}
#endif
