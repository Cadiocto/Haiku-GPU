// SPDX-License-Identifier: MIT
// A single closed GOP cached from an independent CPU decode. The same
// GOP repeats every second with increasing PTS. No B pictures, so per-child
// submission order maps exactly to presentation order after an IDR seek.
namespace soak {
constexpr unsigned width=1920,height=1080,area=width*height,nv12=area*3/2;
constexpr unsigned bgra=windowWidth*windowHeight*4;
static unsigned fps;
static std::vector<uint8_t> source,expected;
static uint64_t copied=0,checked=0,workerStart=0,workerEnd=0;
static thread_local uint64_t started=0,requested=0,slept=0;
static FILE* trace;
static uint64_t now(clockid_t clock=CLOCK_MONOTONIC)
{
	timespec stamp{};
	assert(!clock_gettime(clock,&stamp));
	return uint64_t(stamp.tv_sec)*1000000+stamp.tv_nsec/1000;
}
// Count only explicit foreground waits between the model READ and
// publication. Driver-internal stalls remain in the measured service time.
extern "C" int __real_nanosleep(const timespec*,timespec*);
extern "C" int __wrap_nanosleep(const timespec* req,timespec* rem)
{
	if (!started) return __real_nanosleep(req,rem);
	const auto before=now();
	requested+=uint64_t(req->tv_sec)*1000000+req->tv_nsec/1000;
	const int rc=__real_nanosleep(req,rem),error=errno;
	slept+=now()-before;
	errno=error;
	return rc;
}
static void fill(uint8_t* dst,unsigned luma,unsigned tag)
{
	const uint64_t start=now();
	assert(!started);
	started=start;
	if (!workerStart) workerStart=now(CLOCK_PROCESS_CPUTIME_ID);
	assert(tag && luma==width*1088);
	const auto* frame=source.data()+((tag-1)%fps)*nv12;
	memcpy(dst,frame,area);
	memset(dst+area,0xca,luma-area);
	memcpy(dst+luma,frame+area,area/2);
	memset(dst+luma+area/2,0xca,(luma-area)/2);
	copied+=now()-start;
}
static void load(TransportDriver& driver)
{
	trace=fopen("worker.csv","a");
	assert(trace);
	auto* file=fopen("unit.raw","rb");
	assert(file && !fseek(file,0,SEEK_END));
	const auto bytes=ftell(file);
	assert(bytes==24*nv12 || bytes==30*nv12 || bytes==60*nv12);
	fps=unsigned(bytes)/nv12;
	source.resize(bytes);
	assert(!fseek(file,0,SEEK_SET) && fread(source.data(),1,bytes,file)==size_t(bytes)
		&& !fclose(file));
	// Precompute every reference picture before negotiation. Compare the
	// complete window after timestamping each publication, including bars.
	static_assert(windowWidth==960 && windowHeight==600);
	expected.resize(fps*bgra);
	auto clip=[](int value) {
		const int q=(value+32768)/65536;
		return uint8_t(q<0 ? 0 : q>255 ? 255:q);
	};
	for (unsigned n=0;n<fps;++n) {
		const auto* src=source.data()+n*nv12;
		auto* out=expected.data()+n*bgra;
		for (unsigned j=0;j<windowHeight;++j) for (unsigned i=0;i<windowWidth;++i,out+=4) {
			out[3]=255;
			if (j<30 || j>=570) continue;
			const unsigned x=2*i+1,y=2*j+1-60;
			const int l=76309*(int(src[y*width+x])-16);
			const auto* uv=src+area+y/2*width+2*i;
			const int u=int(uv[0])-128,v=int(uv[1])-128;
			out[0]=clip(l+138438*u);
			out[1]=clip(l-13975*u-34925*v);
			out[2]=clip(l+117489*v);
		}
	}
	assert(!driver.ten && driver.profile==RENKU_AVC_HIGH);
	driver.fillRead=fill;
}
static void publish(uint64_t when)
{
	assert(started && when>=started+slept);
	assert(fprintf(trace,"%llu,%llu,%llu\n",(unsigned long long)started,
		(unsigned long long)requested,(unsigned long long)slept)>0);
	started=requested=slept=0;
}
static void verify(uint64_t pts,unsigned tag,const void* bytes)
{
	const auto start=now();
	const auto index=((pts*fps+500000)/1000000)%fps;
	assert((tag-1)%fps==index && !memcmp(expected.data()+index*bgra,bytes,bgra));
	checked+=now()-start;
	workerEnd=now(CLOCK_PROCESS_CPUTIME_ID);
}
}
