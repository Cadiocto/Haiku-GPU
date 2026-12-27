// SPDX-License-Identifier: MIT
// Dispatch through libva. Model the Gen12 VLD attribute layout in Intel
// media-driver 8d86c52, never issue a picture or access an actual device.
#include "../experiments/run002/media/Run002VaProfile.h"
#include <va/va_backend.h>
#include <cassert>
#include <cstdio>
#include <utility>
#include <type_traits>

static_assert(!std::is_copy_constructible<n150_media::VaProbe>::value);

using namespace n150_media;

struct Profile { VAProfile profile; unsigned bits,mask; };
constexpr Profile profiles[]={
	{VAProfileH264ConstrainedBaseline,8,RENKU_N150_CODEC_H264},
	{VAProfileH264Main,8,RENKU_N150_CODEC_H264},
	{VAProfileH264High,8,RENKU_N150_CODEC_H264},
	{VAProfileHEVCMain,8,RENKU_N150_CODEC_HEVC},
	{VAProfileHEVCMain10,10,RENKU_N150_CODEC_HEVC},
	{VAProfileVP9Profile0,8,RENKU_N150_CODEC_VP9},
	{VAProfileVP9Profile2,10,RENKU_N150_CODEC_VP9},
	{VAProfileAV1Profile0,8,RENKU_N150_CODEC_AV1},
	{VAProfileAV1Profile0,10,RENKU_N150_CODEC_AV1}
};

struct Driver {
	enum Fault { None, NoVA, NoMemory, NoMaximum, TooSmall, OneMinimum,
		NoFormat, DuplicateMemory, TargetError, InvalidTarget, ContextError,
		InvalidContext, DestroyContext, DestroyTarget, DestroyConfig, DoubleError,
		Complete };
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable api{};
	Profile spec;
	Fault fault;
	unsigned depth=0,creates=0;
	int width=1920,height=1200;
	unsigned target() const { return spec.bits==10 ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420; }
	unsigned fourcc() const { return spec.bits==10 ? VA_FOURCC_P010 : VA_FOURCC_NV12; }
	static Driver& get(VADriverContextP ctx) { return *static_cast<Driver*>(ctx->pDriverData); }
	Driver(Profile p,Fault f) : spec(p),fault(f)
	{
		display.vadpy_magic=VA_DISPLAY_MAGIC;
		display.pDriverContext=&driver;
		driver.pDisplayContext=&display;
		driver.pDriverData=this;
		driver.vtable=&api;
		api.vaGetConfigAttributes=[](VADriverContextP ctx,VAProfile profile,
			VAEntrypoint entry,VAConfigAttrib* attr,int n) {
			auto& d=get(ctx);
			assert(profile==d.spec.profile && entry==VAEntrypointVLD && n==1);
			assert(attr->type==VAConfigAttribRTFormat && !d.depth);
			attr->value=d.target();
			return VA_STATUS_SUCCESS;
		};
		api.vaCreateConfig=[](VADriverContextP ctx,VAProfile profile,
			VAEntrypoint entry,VAConfigAttrib* attr,int n,VAConfigID* config) {
			auto& d=get(ctx);
			assert(profile==d.spec.profile && entry==VAEntrypointVLD && n==1);
			assert(attr->value==d.target() && !d.depth);
			*config=0;
			d.depth=1;
			return VA_STATUS_SUCCESS;
		};
		api.vaQuerySurfaceAttributes=[](VADriverContextP ctx,VAConfigID config,
			VASurfaceAttrib* attrs,unsigned* n) {
			auto& d=get(ctx);
			assert(config==0 && d.depth==1 && *n>=8);
			*n=0;
			auto put=[&](VASurfaceAttribType type,int value,bool settable=false) {
				auto& a=attrs[(*n)++];
				a.type=type;
				a.value.type=VAGenericValueTypeInteger;
				a.value.value.i=value;
				a.flags=VA_SURFACE_ATTRIB_GETTABLE|(settable ? VA_SURFACE_ATTRIB_SETTABLE : 0);
			};
			if (d.fault!=NoFormat) {
				if (d.spec.profile==VAProfileAV1Profile0)
					put(VASurfaceAttribPixelFormat,VA_FOURCC_NV12,true);
				if (d.spec.profile!=VAProfileAV1Profile0 || d.spec.bits==10)
					put(VASurfaceAttribPixelFormat,d.fourcc(),true);
			}
			if (d.fault!=NoMaximum)
				put(VASurfaceAttribMaxWidth,d.width-(d.fault==TooSmall));
			put(VASurfaceAttribMaxHeight,d.height);
			if (d.fault!=NoMemory)
				put(VASurfaceAttribMemoryType,d.fault==NoVA ? 0 : VA_SURFACE_ATTRIB_MEM_TYPE_VA,true);
			if (d.fault==DuplicateMemory)
				put(VASurfaceAttribMemoryType,VA_SURFACE_ATTRIB_MEM_TYPE_VA,true);
			if (d.fault==OneMinimum || d.fault==Complete) put(VASurfaceAttribMinHeight,16);
			if (d.fault==Complete) put(VASurfaceAttribMinWidth,16);
			return VA_STATUS_SUCCESS;
		};
		api.vaCreateSurfaces2=[](VADriverContextP ctx,unsigned fmt,unsigned w,unsigned h,
			VASurfaceID* ids,unsigned n,VASurfaceAttrib* attrs,unsigned count) {
			auto& d=get(ctx);
			assert(d.depth==1 && !d.creates++ && fmt==d.target() && n==1 && count==2);
			assert(w==unsigned(d.width) && h==unsigned(d.height));
			assert(attrs[0].type==VASurfaceAttribPixelFormat && attrs[0].flags==VA_SURFACE_ATTRIB_SETTABLE);
			assert(unsigned(attrs[0].value.value.i)==d.fourcc());
			assert(attrs[1].type==VASurfaceAttribMemoryType && attrs[1].flags==VA_SURFACE_ATTRIB_SETTABLE);
			assert(attrs[1].value.value.i==VA_SURFACE_ATTRIB_MEM_TYPE_VA);
			if (d.fault==TargetError) return VA_STATUS_ERROR_ALLOCATION_FAILED;
			if (d.fault==InvalidTarget) return VA_STATUS_SUCCESS;
			d.depth=2;
			*ids=0;
			return VA_STATUS_SUCCESS;
		};
		api.vaCreateContext=[](VADriverContextP ctx,VAConfigID config,int w,int h,
			int flags,VASurfaceID* ids,int count,VAContextID* context) {
			auto& d=get(ctx);
			assert(d.depth==2 && !config && !*ids && count==1);
			assert(w==d.width && h==d.height && flags==VA_PROGRESSIVE);
			if (d.fault==ContextError || d.fault==DoubleError)
				return VA_STATUS_ERROR_RESOLUTION_NOT_SUPPORTED;
			if (d.fault==InvalidContext) return VA_STATUS_SUCCESS;
			*context=0;
			d.depth=3;
			return VA_STATUS_SUCCESS;
		};
		api.vaDestroyContext=[](VADriverContextP ctx,VAContextID context) {
			auto& d=get(ctx);
			assert(d.depth==3 && !context);
			if (d.fault==DestroyContext) return VA_STATUS_ERROR_OPERATION_FAILED;
			d.depth=2;
			return VA_STATUS_SUCCESS;
		};
		api.vaDestroySurfaces=[](VADriverContextP ctx,VASurfaceID* ids,int count) {
			auto& d=get(ctx);
			assert(d.depth==2 && !*ids && count==1);
			if (d.fault==DestroyTarget || d.fault==DoubleError)
				return VA_STATUS_ERROR_OPERATION_FAILED;
			d.depth=1;
			return VA_STATUS_SUCCESS;
		};
		api.vaDestroyConfig=[](VADriverContextP ctx,VAConfigID config) {
			auto& d=get(ctx);
			assert(d.depth==1 && !config);
			if (d.fault==DestroyConfig) return VA_STATUS_ERROR_OPERATION_FAILED;
			d.depth=0;
			return VA_STATUS_SUCCESS;
		};
	}
};

int main()
{
	using D=Driver;
	unsigned cases=0;
	for (const auto& spec:profiles) for (int i=D::None;i<=D::Complete;++i) {
		D d(spec,D::Fault(i));
		auto source=probeVaDecode(&d.display,spec.mask,spec.profile,spec.bits,d.width,d.height);
		auto result=std::move(source);
		assert(!source.advertised() && source.releaseRetained()==VA_STATUS_SUCCESS);
		const bool expected=i==D::None || i==D::Complete;
		assert(result.advertised()==expected && d.creates==unsigned(i==D::None || (i>=D::TargetError && i<=D::DoubleError)));
		assert(result.testedSize==(i==D::None || (i>=D::DestroyContext && i<=D::DestroyConfig)));
		if (i>=D::DestroyContext && i<=D::DoubleError) {
			assert(result.cleanup==VA_STATUS_ERROR_OPERATION_FAILED && result.owner==&d.display);
			assert(result.retained==0 && d.depth>0);
			assert((result.surface==0)==(d.depth>=2) && (result.context==0)==(d.depth>=3));
			assert(result.query==(i==D::DoubleError ? VA_STATUS_ERROR_RESOLUTION_NOT_SUPPORTED : VA_STATUS_SUCCESS));
			assert(result.releaseRetained()==result.cleanup && !result.advertised());
			d.fault=D::None;
		} else assert(!d.depth && !result.owner);
		assert(result.releaseRetained()==VA_STATUS_SUCCESS && !result.owner && !d.depth);
		assert(result.advertised()==expected);
		++cases;
	}
	printf("PASS Gen12 VLD shape, 9 profile/depth cases x 17 scenarios = %u, libva synthetic dispatch, hardware=0\n",cases);
}
