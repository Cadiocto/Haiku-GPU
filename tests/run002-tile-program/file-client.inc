// SPDX-License-Identifier: MIT
// Optional private file fixture. Leave the actual owner/context, sequence,
// VA target IDs and every compressed buffer unchanged across the boundary.
int tileFileDispatch(renku_vld_control&,const n150_tiles::Gen12Defaults&);
static int tileFileRoute(TransportDriver& driver,renku_vld_control& q)
{
	const auto& x=q.in;
	if (x.op==RENKU_VLD_LIMITS) {
		assert(!x.owner && !x.context);
		// Isolated test display only, never returned by MediaOffer::valid.
		q.out={UINT64_C(9)<<32,0,0,0,RENKU_VLD_OK,driver.profile,w,h,0};
		return 0;
	}
	if (x.op==RENKU_VLD_BIND) {
		assert(x.profile==driver.profile && !driver.context && x.width==w && x.height==h
			&& x.count>=2 && x.count<=64 && x.bytes==x.count*sizeof(uint32_t));
		const auto* ids=reinterpret_cast<const uint32_t*>(x.address);
		for (unsigned i=0;i<x.count;++i) driver.targets[i]={ids[i],0,0};
		driver.allocated=x.count;
		driver.context=true;
	} else if (x.op==RENKU_VLD_SUBMIT) {
		assert(driver.context && x.sequence==driver.sequence+1 && driver.inspect);
		auto& slot=driver.surface(x.target);
		assert(slot.tag==slot.read);
		driver.inspect(x);
		slot.tag=++driver.sequence;
		++driver.issued;
	}
	assert(!tileFileDispatch(q,entropy::defaults));
	if (x.op==RENKU_VLD_WAIT) {
		assert(q.out.result==RENKU_VLD_VISIBLE && driver.surface(x.target).tag==x.sequence);
		driver.surface(x.target).visible=x.sequence;
		++driver.waits;
	} else if (x.op==RENKU_VLD_READ) {
		assert(q.out.bytes==x.bytes && driver.surface(x.target).visible==x.sequence);
		driver.surface(x.target).read=x.sequence;
		++driver.reads;
	} else if (x.op==RENKU_VLD_UNBIND) {
		driver.freed=driver.allocated;
		driver.context=false;
	}
	return 0;
}
static bool tileFileImage(const AVFrame& frame)
{
	static FILE* ref=fopen("pixels.raw","rb");
	assert(ref && frame.width==int(w) && frame.height==int(h));
	auto* dst=av_frame_alloc();
	assert(dst);
	dst->format=ten ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
	assert(!av_hwframe_transfer_data(dst,&frame,0) && Run002CpuPlanes(dst));
	assert(dst->width==frame.width && dst->height==frame.height);
	const unsigned pitch=w*(ten ? 2:1);
	uint8_t row[2*w];
	for (unsigned p=0;p<2;++p) for (unsigned y=0;y<(h>>p);++y) {
		assert(dst->linesize[p]>=int(pitch) && fread(row,1,pitch,ref)==pitch);
		assert(!memcmp(row,dst->data[p]+dst->linesize[p]*y,pitch));
	}
	av_frame_free(&dst);
	if (TransportDriver::endpoint->reads==6) {
		assert(fgetc(ref)==EOF && !fclose(ref));
		printf("PASS tile file codec=%s bits=%u %ux%u frames=6 bytes=%u transfer=FFmpeg TileY=CPU VCS=NOT_RUN\n",
			av1 ? "av1":"vp9",ten ? 10:8,w,h,6*pitch*h*3/2);
	}
	return true;
}
