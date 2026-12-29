// SPDX-License-Identifier: MIT
// Compare all output pixels with the independent VLD_READ oracle,
// including the occluded band. The mock returns studio black / white
// with neutral chroma. No GL test pattern is bound to the VA surface.
static void verifyTransfer(int angle,unsigned seq)
{
	glReadPixels(0,0,H,W,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
	assert(glGetError()==GL_NO_ERROR);
	for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
		const int at=angle==90?(W-1-x)*H+(H-1-y):x*H+y;
		const bool video=y>=137 && y<970 && (x<671 || (x>=913 && x<1798));
		const int sx=((x-target.x)*2+1)*int(w)/(2*target.w);
		const int sy=((y-target.y)*2+1)*int(h)/(2*target.h);
		const unsigned v=(sx+3*sy+seq)%17<8 ? 255:0;
		for (unsigned i=0;i<3;++i) assert(pixels[4*at+i]==(video?v:bg[i]));
		assert(pixels[4*at+3]==255);
	}
	checked+=W*H;
}

static void layouts(bool ten)
{
	const unsigned b=ten?2:1;
	VAImage image{};
	image.width=w;
	image.height=h;
	image.format.fourcc=ten?VA_FOURCC_P010:VA_FOURCC_NV12;
	image.format.byte_order=VA_LSB_FIRST;
	image.format.bits_per_pixel=12*b;
	image.num_planes=2;
	image.pitches[0]=w*b+32;
	image.pitches[1]=w*b+64;
	image.offsets[0]=32;
	image.offsets[1]=64+image.pitches[0]*h;
	image.data_size=image.offsets[1]+image.pitches[1]*(h/2-1)+w*b;
	const auto ok=[&](VAImage v){return VaTransfer::layout(v,w,h,ten);};
	assert(ok(image) && !VaTransfer::layout(image,w,h,!ten));
	auto v=image;
	--v.data_size;
	assert(!ok(v));
	v=image; v.offsets[1]=v.offsets[0]+32; assert(!ok(v));
	v=image; v.pitches[0]=w*b-1; assert(!ok(v));
	v=image; v.pitches[1]++; assert(!ok(v));
	v=image; v.format.byte_order=VA_MSB_FIRST; assert(!ok(v));
	v=image; v.offsets[0]=UINT32_MAX-1; assert(!ok(v));
	v=image; v.pitches[1]=UINT32_MAX-3; assert(!ok(v));
	v=image; v.buf=VA_INVALID_ID; assert(!ok(v));
	v=image; v.num_planes=3; assert(!ok(v));
	v=image; v.width=w-2; v.height=h-2;
	v.data_size=v.offsets[1]+v.pitches[1]*(v.height/2-1)+v.width*b;
	assert(VaTransfer::layout(v,v.width,v.height,ten));
	--v.data_size;
	assert(!VaTransfer::layout(v,v.width,v.height,ten));
	++v.data_size; --v.width;
	assert(!VaTransfer::layout(v,v.width,v.height,ten));
}

// Exercise the failure boundary without a VCS device. Only these negative
// controls replace VA calls. The clip tests use the real renku_iHD vtable.
static void transferFaults()
{
	enum Fault { Create, Layout, Read, Map, Null, Upload, Disconnect, Close, Unmap, Destroy };
	static Fault fault;
	static unsigned created,destroyed,unmapped;
	static uint8_t bytes[w*h*3/2]{};
	TransportDriver driver(VAProfileH264High,false);
	auto& api=driver.va;
	api.vaCreateImage=[](VADriverContextP,VAImageFormat* fmt,int width,int height,VAImage* v) {
		assert(width==int(w) && height==int(h));
		if (fault==Create) return VA_STATUS_ERROR_ALLOCATION_FAILED;
		assert(!created++);
		v->image_id=12; v->buf=15;
		v->width=w; v->height=h;
		v->format=*fmt;
		v->pitches[0]=v->pitches[1]=w;
		v->num_planes=2;
		v->offsets[1]=w*h;
		v->data_size=sizeof(bytes)-(fault==Layout);
		return VA_STATUS_SUCCESS;
	};
	api.vaGetImage=[](VADriverContextP,VASurfaceID id,int,int,unsigned,unsigned,VAImageID image) {
		assert(id==0 && image==12 && fault>Layout);
		return fault==Read ? VA_STATUS_ERROR_OPERATION_FAILED:VA_STATUS_SUCCESS;
	};
	api.vaMapBuffer=[](VADriverContextP,VABufferID id,void** data) {
		assert(id==15 && fault>Read);
		if (fault==Map) return VA_STATUS_ERROR_OPERATION_FAILED;
		*data=fault==Null ? nullptr:bytes;
		if (fault==Upload) glPixelStorei(GL_UNPACK_ALIGNMENT,3); // GL_INVALID_VALUE
		return VA_STATUS_SUCCESS;
	};
	api.vaUnmapBuffer=[](VADriverContextP,VABufferID id) {
		assert(id==15 && !unmapped++ && fault>Map);
		return fault==Unmap ? VA_STATUS_ERROR_OPERATION_FAILED:VA_STATUS_SUCCESS;
	};
	api.vaDestroyImage=[](VADriverContextP,VAImageID id) {
		assert(id==12 && !destroyed++ && fault!=Unmap);
		return fault==Destroy ? VA_STATUS_ERROR_OPERATION_FAILED:VA_STATUS_SUCCESS;
	};
	Context c;
	AVVAAPIDeviceContext va{};
	va.display=&driver.display;
	AVHWDeviceContext device{};
	device.type=AV_HWDEVICE_TYPE_VAAPI;
	device.hwctx=&va;
	for (unsigned i=Create;i<=Destroy;++i) {
		fault=Fault(i);
		created=destroyed=unmapped=0;
		auto* input=av_frame_alloc();
		assert(input);
		input->hw_frames_ctx=av_buffer_allocz(sizeof(AVHWFramesContext));
		input->buf[0]=av_buffer_create(nullptr,0,[](void*,uint8_t*){},nullptr,AV_BUFFER_FLAG_READONLY);
		assert(input->hw_frames_ctx && input->buf[0]); // VA surface zero
		auto& pool=*reinterpret_cast<AVHWFramesContext*>(input->hw_frames_ctx->data);
		input->width=pool.width=w;
		input->height=pool.height=h;
		input->format=pool.format=AV_PIX_FMT_VAAPI;
		pool.sw_format=AV_PIX_FMT_NV12;
		pool.device_ctx=&device;
		input->color_range=AVCOL_RANGE_MPEG;
		input->colorspace=AVCOL_SPC_BT709;
		input->color_primaries=AVCOL_PRI_BT709;
		input->color_trc=AVCOL_TRC_BT709;
		const auto before=c.session.traffic().offered;
		const bool accepted=fault==Disconnect || fault==Close || fault==Destroy;
		{
			VaTransfer t(c.session);
			assert(t.begin(i+1));
			assert(t.offer(va.display,*input,0)==accepted);
			if (accepted) {
				assert(!t.close() && av_buffer_get_ref_count(input->buf[0])==2);
				assert(!t.retired(*input));
				waitFor([&] { return t.cancel(t.token()); });
				assert(!t.close() && av_buffer_get_ref_count(input->buf[0])==2);
				assert(t.retired(*input) && !t.retired(*input));
				if (fault!=Disconnect) assert(t.close()==(fault==Close));
			}
			if (fault!=Disconnect) {
				assert(t.lost()==(fault!=Close));
				assert(!t.offer(va.display,*input,1));
			}
		}
		assert(c.session.state()==VideoState::Idle && c.session.traffic().offered==before+accepted);
		assert(av_buffer_get_ref_count(input->buf[0])==1);
		// Ambiguous unmap/destroy pins only the image's device until
		// this isolated test worker exits. Never recycle or retry.
		assert(av_buffer_get_ref_count(input->hw_frames_ctx)==1+(fault>=Unmap));
		assert(created==(fault!=Create) && destroyed==(fault!=Create && fault!=Unmap)
			&& unmapped==(fault>Map) && glGetError()==GL_NO_ERROR);
		av_frame_free(&input);
	}
	puts("PASS VA_TRANSFER 10 lifecycle controls, zero surface, pre-submit cleanup, uncertain image quarantine");
}
