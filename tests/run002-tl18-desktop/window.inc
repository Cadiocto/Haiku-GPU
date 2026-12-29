// SPDX-License-Identifier: MIT
// Same private application GL worker with a memory sink instead of BView.
// The expected picture comes from the ioctl model, not the GL shader.
#include "soak-window.inc"
struct CheckWindow {
	TransportDriver& driver;
	unsigned visibleHeight;
	unsigned drawn=0;
	uint64_t expectedBytes=0;
	FILE* trace=nullptr;
	~CheckWindow() { if (trace) assert(!fclose(trace)); }
	bool checkLibraries() { return true; }
	bool open() {
		if (access("timeline",F_OK)) return true;
		trace=fopen("published.csv","a");
		return trace!=nullptr;
	}
	bool close() { return true; }
	size_t size() const { return windowWidth*windowHeight*4; }
	void* bits() const { return pixels.data()+(drawn%2)*size(); }
	bool publish(n150_ipc::Tag tag,Box damage)
	{
		const int w=driver.codedWidth,h=visibleHeight;
		const int tw=std::min(int(W),int(H)*w/h),th=std::min(int(H),int(W)*h/w);
		const int x=(W-tw)/2,y=(H-th)/2;
		const Box expected=drawn<2 ? Box{0,0,windowWidth,windowHeight}
			: Box{x/2,y/2,(x+tw)/2-x/2,(y+th)/2-y/2};
		assert(damage.x==expected.x && damage.y==expected.y
			&& damage.w==expected.w && damage.h==expected.h);
		assert(tag.generation==1 && tag.serial && driver.lastRead);
		if (trace) {
			const auto when=soak::now();
			assert(fprintf(trace,"%llu,%llu\n",(unsigned long long)tag.ptsUs,
				(unsigned long long)when)>0);
			if (soak::fps) soak::publish(when);
		}
		if (soak::fps) {
			soak::verify(tag.ptsUs,driver.lastRead,bits());
			expectedBytes+=drawn<2 ? size():windowWidth*540*4;
			++drawn;
			return true;
		}
		const int width=w,height=h,rows=th,top=y,cols=tw,left=x;
		const auto* image=static_cast<const uint8_t*>(bits());
		unsigned active=0;
		for (int j=0;j<windowHeight;++j) for (int i=0;i<windowWidth;++i) {
			const auto at=4*(windowWidth*j+i);
			const int x=i*2+1,y=j*2+1;
			const int sx=(2*(x-left)+1)*width/(2*cols),sy=(2*(y-top)+1)*height/(2*rows);
			const bool visible=y>=top && y<top+rows && x>=left && x<left+cols;
			active+=visible;
			const auto v=visible && (sx+3*sy+driver.lastRead)%17<8 ? 255:0;
			assert(image[at]==v && image[at+1]==v && image[at+2]==v && image[at+3]==255);
		}
		expectedBytes+=drawn<2 ? size():active*4;
		++drawn;
		return true;
	}
};
static int runWindow(int argc,char** argv,TransportDriver& driver,int count)
{
	const bool hd=!access("hd",F_OK);
	driver.allowDiscard=true;
	const bool portrait=!access("portrait",F_OK);
	driver.codedWidth=hd?1920:portrait?80:w;
	driver.codedHeight=hd?1088:portrait?128:h;
	if (!access("soak",F_OK)) soak::load(driver);
	CheckWindow sink{driver,hd?1080:driver.codedHeight};
	std::fill(pixels.begin(),pixels.end(),0xa5);
	WindowReadback cache;
	cache.geometry({0,60,1920,1080});
	for (unsigned i=0;i<2;++i) {
		void* dst=pixels.data()+i*sink.size();
		assert(cache.region(dst).h==windowHeight);
		cache.copied(dst);
		assert(cache.region(dst).y==30 && cache.region(dst).h==540);
	}
	cache.geometry({585,0,750,1200});
	for (unsigned i=0;i<2;++i) {
		void* dst=pixels.data()+i*sink.size();
		assert(cache.region(dst).w==windowWidth);
		cache.copied(dst);
		assert(cache.region(dst).x==292 && cache.region(dst).w==375);
	}
	WindowWorker<CheckWindow> worker(sink);
	assert(worker.run(1,argv,Adapter::Software)==1);
	if (!access("ip-error",F_OK)) {
		assert(worker.run(argc,argv,Adapter::Software)==1);
		const bool lost=driver.fault==TransportDriver::LostSubmit;
		assert(driver.issued==unsigned(lost) && !driver.reads && !sink.drawn);
		if (!lost) assert(!driver.allocated && !driver.context);
		fprintf(stderr,"IP_REJECT submitted=%u published=0\n",driver.issued);
		return 1;
	}
	assert(!worker.run(argc,argv,Adapter::Software));
	if (driver.profile==RENKU_AVC_HIGH_IP) {
		assert(driver.allocated==20);
		printf("IP_WORKER targets=%u submitted=%u\n",driver.allocated,driver.issued);
	}
	const auto& t=worker.traffic();
	const uint64_t len=uint64_t(driver.codedWidth)*driver.codedHeight*3/2*(driver.ten?2:1);
	assert(t.vaReads==driver.reads && t.vaNewPairs==unsigned(t.vaReads!=0)
		&& t.vaNewPairs+t.vaUpdatedPairs==t.vaReads
		&& t.vaReadBytes==t.downloadBytes && t.vaUploadBytes==t.uploadBytes);
	assert(!driver.context && driver.freed==driver.allocated && driver.reads==t.released && !t.canceled
		&& t.downloaded==driver.reads && !t.shared && !t.software && !t.swaps && !t.acknowledged
		&& t.downloadBytes==len*t.downloaded && t.uploadBytes==(hd?uint64_t(1920)*1080*(driver.ten?2:1):len)*t.downloaded
		&& driver.waits==(count<0 ? unsigned(-count):count ? 16u:1u)
		&& (count<0 || t.released==unsigned(count))
		&& t.windowCopies==t.released && t.windowCopies==sink.drawn
		&& t.bitmapBytes==sink.expectedBytes);
	printf("TRANSFER VA_bytes=%llu GL_bytes=%llu\n",
		(unsigned long long)t.vaReadBytes,(unsigned long long)t.vaUploadBytes);
	printf("BITMAP verified=%llu saved=%llu\n",(unsigned long long)t.bitmapBytes,
		(unsigned long long)(sink.size()*t.windowCopies-t.bitmapBytes));
	if (soak::fps) {
		assert(!soak::started && !fclose(soak::trace) && soak::workerEnd>soak::workerStart);
		printf("SOAK_MODEL copy_us=%llu check_us=%llu cpu_us=%llu VA_reads=%llu updated=%llu\n",
			(unsigned long long)soak::copied,(unsigned long long)soak::checked,
			(unsigned long long)(soak::workerEnd-soak::workerStart),
			(unsigned long long)t.vaReads,(unsigned long long)t.vaUpdatedPairs);
	}
	if (count<0)
		printf("TIMELINE_WORKER frames=%u reads=%u discarded=%u VCS=NOT_RUN\n",
			sink.drawn,driver.reads,driver.waits-driver.reads);
	printf("WINDOW %ux%u coded=%ux%u frames=%u reads=%u checked=%llu synthetic=1 scanout=NOT_RUN\n",
		driver.codedWidth,sink.visibleHeight,driver.codedWidth,driver.codedHeight,sink.drawn,
		driver.reads,(unsigned long long)t.windowCopies*windowWidth*windowHeight);
	return 0;
}
