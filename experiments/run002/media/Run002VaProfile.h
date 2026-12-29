// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_PROFILE_H
#define RENKU_RUN002_VA_PROFILE_H

#include <va/va.h>
#include "../render/RenderMediaAbi.h"

namespace n150_media {

// A probe never sends a picture. Gen12 iHD may omit both VLD minima,
// requiring a temporary exact-size target and context. A cleanup error
// retains all unresolved resources and their display for a serialized retry.
struct VaProbe {
	VaProbe(VAStatus initial) : query(initial) {}
	VaProbe(const VaProbe&)=delete;
	VaProbe& operator=(const VaProbe&)=delete;
	VaProbe(VaProbe&& other) : query(VA_STATUS_ERROR_INVALID_CONFIG)
	{
		take(other);
	}

	VAStatus query;
	VAStatus cleanup=VA_STATUS_SUCCESS;
	VAConfigID retained=VA_INVALID_ID;
	VASurfaceID surface=VA_INVALID_SURFACE;
	VAContextID context=VA_INVALID_ID;
	VADisplay owner=nullptr;
	bool testedSize=false;

	bool advertised() const
	{
		return query==VA_STATUS_SUCCESS && cleanup==VA_STATUS_SUCCESS
			&& retained==VA_INVALID_ID && surface==VA_INVALID_SURFACE
			&& context==VA_INVALID_ID && !owner;
	}

	// Never release a target referenced by a live context. A later cleanup
	// success does not erase the first failure or reopen this probe.
	VAStatus releaseRetained()
	{
		if (context!=VA_INVALID_ID) {
			const auto status=vaDestroyContext(owner,context);
			if (status!=VA_STATUS_SUCCESS) return status;
			context=VA_INVALID_ID;
		}
		if (surface!=VA_INVALID_SURFACE) {
			auto id=surface;
			const auto status=vaDestroySurfaces(owner,&id,1);
			if (status!=VA_STATUS_SUCCESS) return status;
			surface=VA_INVALID_SURFACE;
		}
		if (retained!=VA_INVALID_ID) {
			const auto status=vaDestroyConfig(owner,retained);
			if (status!=VA_STATUS_SUCCESS) return status;
			retained=VA_INVALID_ID;
		}
		owner=nullptr;
		return VA_STATUS_SUCCESS;
	}

private:
	friend class VaDecoder;
	// Only a fresh result or a decoder's first format attempt can receive
	// ownership. Copies of pending VA handles must never outlive a retry.
	void take(VaProbe& other)
	{
		query=other.query;
		cleanup=other.cleanup;
		retained=other.retained;
		surface=other.surface;
		context=other.context;
		owner=other.owner;
		testedSize=other.testedSize;
		other.query=VA_STATUS_ERROR_INVALID_CONFIG;
		other.retained=other.context=VA_INVALID_ID;
		other.surface=VA_INVALID_SURFACE;
		other.owner=nullptr;
	}
};

namespace detail {
enum class Limits { Invalid, Complete, NeedTarget };
inline Limits decodeLimits(const VASurfaceAttrib* attrs,unsigned count,
	uint32_t fourcc,unsigned width,unsigned height)
{
	unsigned limits[4]{};
	bool format=false, memory=false;
	for (unsigned i=0;i<count;++i) {
		const auto& attr=attrs[i];
		if (attr.type==VASurfaceAttribPixelFormat) {
			if ((attr.flags&VA_SURFACE_ATTRIB_SETTABLE)
				&& attr.value.type==VAGenericValueTypeInteger
				&& uint32_t(attr.value.value.i)==fourcc) format=true;
			continue;
		}
		if (attr.type==VASurfaceAttribMemoryType) {
			if (memory || !(attr.flags&VA_SURFACE_ATTRIB_SETTABLE)
				|| attr.value.type!=VAGenericValueTypeInteger
				|| !(attr.value.value.i&VA_SURFACE_ATTRIB_MEM_TYPE_VA))
				return Limits::Invalid;
			memory=true;
			continue;
		}
		if (attr.type<VASurfaceAttribMinWidth || attr.type>VASurfaceAttribMaxHeight) continue;
		auto& bound=limits[attr.type-VASurfaceAttribMinWidth];
		if (bound || !(attr.flags&VA_SURFACE_ATTRIB_GETTABLE)
			|| attr.value.type!=VAGenericValueTypeInteger || attr.value.value.i<=0)
			return Limits::Invalid;
		bound=unsigned(attr.value.value.i);
	}
	if (!format || width>limits[1] || height>limits[3]
		|| width<limits[0] || height<limits[2]) return Limits::Invalid;
	if (limits[0] && limits[2]) return Limits::Complete;
	if (!limits[0] && !limits[2] && memory) return Limits::NeedTarget;
	return Limits::Invalid;
}

inline VAStatus testTarget(VaProbe& result,unsigned target,uint32_t fourcc,
	unsigned width,unsigned height)
{
	VASurfaceAttrib attrs[2]{};
	attrs[0].type=VASurfaceAttribPixelFormat;
	attrs[1].type=VASurfaceAttribMemoryType;
	for (auto& attr:attrs) {
		attr.flags=VA_SURFACE_ATTRIB_SETTABLE;
		attr.value.type=VAGenericValueTypeInteger;
	}
	attrs[0].value.value.i=int(fourcc);
	attrs[1].value.value.i=VA_SURFACE_ATTRIB_MEM_TYPE_VA;
	VASurfaceID surface=VA_INVALID_SURFACE;
	auto status=vaCreateSurfaces(result.owner,target,width,height,&surface,1,attrs,2);
	if (status!=VA_STATUS_SUCCESS) return status;
	if (surface==VA_INVALID_SURFACE) return VA_STATUS_ERROR_INVALID_SURFACE;
	result.surface=surface;
	VAContextID context=VA_INVALID_ID;
	status=vaCreateContext(result.owner,result.retained,int(width),int(height),
		VA_PROGRESSIVE,&surface,1,&context);
	if (status!=VA_STATUS_SUCCESS) return status;
	if (context==VA_INVALID_ID) return VA_STATUS_ERROR_INVALID_CONTEXT;
	result.context=context;
	result.testedSize=true;
	return VA_STATUS_SUCCESS;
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
	// A restricted display never authorizes general H.264. Resolve only
	// the explicitly requested High profile and aligned coded allocation.
	if (codecs&RENKU_N150_CODEC_AVC_IP_ONLY) {
		if (codecs!=RENKU_N150_CODEC_AVC_IP_ONLY || profile!=VAProfileH264High || ten || width>1920 || height>1088
			|| ((width|height)&15)) return {VA_STATUS_ERROR_UNSUPPORTED_PROFILE};
	} else if (codecs&RENKU_N150_CODEC_HCP_IP_ONLY) {
		if (codecs!=RENKU_N150_CODEC_HCP_IP_ONLY || codec!=RENKU_N150_CODEC_HEVC
			|| width>3840 || height>2160 || ((width|height)&7))
			return {VA_STATUS_ERROR_UNSUPPORTED_PROFILE};
	} else if (!(codec&codecs)) return {VA_STATUS_ERROR_UNSUPPORTED_PROFILE};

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

	VaProbe result{VA_STATUS_ERROR_ATTR_NOT_SUPPORTED};
	result.owner=display;
	result.retained=config;
	constexpr unsigned capacity=64;
	VASurfaceAttrib attrs[capacity]{};
	unsigned n=capacity;
	const auto fourcc=ten ? VA_FOURCC_P010 : VA_FOURCC_NV12;
	status=vaQuerySurfaceAttributes(display,config,attrs,&n);
	if (status!=VA_STATUS_SUCCESS) result.query=status;
	else if (n<=capacity) {
		const auto limits=detail::decodeLimits(attrs,n,fourcc,width,height);
		if (limits==detail::Limits::Complete) result.query=VA_STATUS_SUCCESS;
		if (limits==detail::Limits::NeedTarget)
			result.query=detail::testTarget(result,target,fourcc,width,height);
	}
	result.cleanup=result.releaseRetained();
	return result;
}

}
#endif
