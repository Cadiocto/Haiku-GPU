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
		const auto previous=c.session.traffic();
		const auto before=previous.offered;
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
		const auto& t=c.session.traffic();
		assert(t.vaReads-previous.vaReads==unsigned(fault>=Map)
			&& t.vaReadBytes-previous.vaReadBytes==sizeof(bytes)*(fault>=Map)
			&& t.vaUploadBytes-previous.vaUploadBytes==sizeof(bytes)*(fault>Upload)
			&& t.vaNewPairs-previous.vaNewPairs==unsigned(fault>Upload) && !t.vaUpdatedPairs);
		// Ambiguous unmap/destroy pins only the image's device until
		// this isolated test worker exits. Never recycle or retry.
		assert(av_buffer_get_ref_count(input->hw_frames_ctx)==1+(fault>=Unmap));
		assert(created==(fault!=Create) && destroyed==(fault!=Create && fault!=Unmap)
			&& unmapped==(fault>Map) && glGetError()==GL_NO_ERROR);
		av_frame_free(&input);
	}
	puts("PASS VA_TRANSFER 10 lifecycle controls, zero surface, pre-submit cleanup, uncertain image quarantine");
}

// Exercise the real VAImage -> GL upload, including nonzero origins,
// different pitches, reversed plane order, outward padding and seek.
// Only the VA storage and return from the pbuffer are synthetic.
static void resizeTransfer()
{
	static VAImage image;
	static std::vector<uint8_t> bytes;
	static unsigned creates=0,destroys=0,reads=0,unmaps=0;
	TransportDriver driver(VAProfileH264High,false);
	auto& api=driver.va;
	api.vaCreateImage=[](VADriverContextP,VAImageFormat* fmt,int width,int height,VAImage* v) {
		assert(creates==destroys && width==image.width && height==image.height);
		assert(fmt->fourcc==image.format.fourcc);
		*v=image;
		++creates;
		return VA_STATUS_SUCCESS;
	};
	api.vaGetImage=[](VADriverContextP,VASurfaceID id,int x,int y,unsigned width,unsigned height,VAImageID dst) {
		assert(id==0 && !x && !y && width==image.width && height==image.height && dst==image.image_id);
		++reads;
		return VA_STATUS_SUCCESS;
	};
	api.vaMapBuffer=[](VADriverContextP,VABufferID id,void** data) {
		assert(id==image.buf && reads==unmaps+1);
		*data=bytes.data()+32;
		return VA_STATUS_SUCCESS;
	};
	api.vaUnmapBuffer=[](VADriverContextP,VABufferID id) {
		assert(id==image.buf && reads==++unmaps);
		return VA_STATUS_SUCCESS;
	};
	api.vaDestroyImage=[](VADriverContextP,VAImageID id) {
		assert(id==image.image_id && creates==++destroys && reads==unmaps);
		return VA_STATUS_SUCCESS;
	};
	Context c;
	AVVAAPIDeviceContext va{};
	va.display=&driver.display;
	AVHWDeviceContext device{};
	device.type=AV_HWDEVICE_TYPE_VAAPI;
	device.hwctx=&va;
	uint64_t payload=0;
	n150_ipc::Tag stale{};
	for (unsigned epoch=1;epoch<=4;++epoch) {
		const bool ten=epoch==2 || epoch==3,full=epoch>2,hd=epoch&1;
		const unsigned b=ten?2:1,cols=w+2*(epoch%3),rows=h+2*(epoch%2);
		image={};
		image.image_id=10+epoch;
		image.buf=20+epoch;
		image.width=cols;
		image.height=rows;
		image.format.fourcc=ten?VA_FOURCC_P010:VA_FOURCC_NV12;
		image.format.byte_order=VA_LSB_FIRST;
		image.format.bits_per_pixel=12*b;
		image.num_planes=2;
		unsigned cursor=16;
		for (unsigned i:{epoch&1,1u-(epoch&1)}) {
			image.pitches[i]=(cols+8+i*12)*b;
			image.offsets[i]=cursor;
			image.data_size=cursor+image.pitches[i]*((rows>>i)-1)+cols*b;
			cursor=image.data_size+24;
		}
		assert(VaTransfer::layout(image,cols,rows,ten));
		auto* input=av_frame_alloc();
		assert(input);
		input->hw_frames_ctx=av_buffer_allocz(sizeof(AVHWFramesContext));
		input->buf[0]=av_buffer_create(nullptr,0,[](void*,uint8_t*){},nullptr,AV_BUFFER_FLAG_READONLY);
		assert(input->hw_frames_ctx && input->buf[0]);
		auto& pool=*reinterpret_cast<AVHWFramesContext*>(input->hw_frames_ctx->data);
		pool.width=cols;
		pool.height=rows;
		input->format=pool.format=AV_PIX_FMT_VAAPI;
		pool.sw_format=ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
		pool.device_ctx=&device;
		input->color_range=full?AVCOL_RANGE_JPEG:AVCOL_RANGE_MPEG;
		input->colorspace=hd?AVCOL_SPC_BT709:AVCOL_SPC_SMPTE170M;
		VaTransfer stream(c.session);
		assert(stream.begin(epoch));
		for (unsigned frame=0;frame<3;++frame) {
			const auto seq=3*epoch+frame;
			input->width=cols-(frame==0);
			input->height=rows-(frame==0);
			input->crop_left=3;
			input->crop_top=5;
			const Box crop{3,5,input->width-3,input->height-5};
			bytes.assign(image.data_size+64,0xd7);
			for (unsigned p=0;p<2;++p) for (unsigned y=0;y<(rows>>p);++y)
				for (unsigned x=0;x<cols;++x) {
					unsigned buf[3]{};
					sample(buf,ten,seq,unsigned(x>=w/2)+2*unsigned(y>=(h>>(p+1))));
					auto* ptr=bytes.data()+32+image.offsets[p]+image.pitches[p]*y;
					const auto v=buf[p?p+(x&1):0];
					if (ten) reinterpret_cast<uint16_t*>(ptr)[x]=(v<<6)|63;
					else ptr[x]=v;
				}
			const auto original=bytes;
			assert(stream.offer(va.display,*input,frame*1000) && bytes==original);
			const auto tag=stream.token();
			assert(!stream.close() && !stream.cancel(stale) && !stream.retired(*input));
			assert(!stream.offer(va.display,*input,frame*1000+1));
			assert(creates==epoch && av_buffer_get_ref_count(input->buf[0])==2);
			if (frame==1) waitFor([&]{return stream.cancel(tag);});
			else compose(c,stream,tag,frame?270:90,seq,ten,full,hd,crop,255);
			assert(!stream.close() && !stream.cancel(tag) && av_buffer_get_ref_count(input->buf[0])==2);
			c.read();
			assert(!stream.retired(*input));
			c.write();
			auto changed=*input;
			auto ref=*input->hw_frames_ctx;
			++ref.data;
			changed.hw_frames_ctx=&ref;
			assert(!stream.retired(changed));
			assert(stream.retired(*input) && !stream.retired(*input));
			assert(av_buffer_get_ref_count(input->buf[0])==1);
			payload+=uint64_t(cols)*rows*b*3/2;
			stale=tag;
		}
		assert(stream.close() && destroys==epoch && av_buffer_get_ref_count(input->hw_frames_ctx)==1);
		av_frame_free(&input);
	}
	const auto& t=c.session.traffic();
	assert(t.vaReads==12 && reads==12 && unmaps==12 && creates==4 && destroys==4
		&& t.vaNewPairs==4 && t.vaUpdatedPairs==8 && t.vaReadBytes==payload
		&& t.vaUploadBytes==payload && t.downloadBytes==payload && t.uploadBytes==payload
		&& !t.bitmapBytes && t.canceled==4 && t.released==8);
	printf("PASS VA_TRANSFER epochs=4 pairs=4 reused=8 crops=12 canceled=4 VA_bytes=%llu GL_bytes=%llu\n",
		(unsigned long long)t.vaReadBytes,(unsigned long long)t.vaUploadBytes);
}
