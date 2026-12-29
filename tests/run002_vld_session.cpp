// SPDX-License-Identifier: MIT
// Host test only. Drive the real kernel controls on captured libva inputs.
// The engine is a fixture. The input NV12 file is from the CPU decoder.
// Neither the producer nor this test issues GPU work.
#include <Drivers.h>
#include <team.h>
#include <fcntl.h>
#include "NativeVcsEngine.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace n150_media;
namespace {
constexpr char device[]="misc/n150_render";
team_id team=5;
uint64_t token=48;
unsigned moduleRefs=0,opens=0,submits=0,returns=0;
bool failedPut=false,dropAck=false,refuseReturn=false,retired=false,pending=false,late=false,shortView=false;
uint32_t width,height;
size_t pitch,uv;
VideoTag tag{};
AvcIdrQueue::Binding binding{};
std::vector<uint8_t> pixels;
const renku_vld_control* captured;
const AvcMfx* expected;
uint64_t bound=0;
status_t query(uint32_t* state,int32_t* status)
{
	*state=N150_RENDER_BACKEND_READY;
	*status=B_OK;
	return B_OK;
}
status_t unexpected(uint64_t,const n150_render_blt*,const void*,void*)
{
	assert(false);
	return B_NOT_SUPPORTED;
}
bool useNative=false;
}
n150_render_service_info gN150RenderService{{RENKU_N150_RENDER_SERVICE,0,nullptr},unexpected,query};
namespace {
auto& service=gN150RenderService;
VideoEngine engine{
	{RENKU_N150_VCS_IDR,0,nullptr},
	[](const n150_render_service_info* r)->uint64_t { assert(r==&service); return token; },
	[](uint64_t g,const AvcIdrQueue::Binding& b)->status_t {
		assert(g==token && !bound && b.width==width && b.height==height);
		binding=b;
		bound=b.context;
		return B_OK;
	},
	[](uint64_t g,const AvcIdrQueue::Frame& f,const AvcMfx& commands,const uint8_t* nal)->status_t {
		assert(g==token && f.context==bound && f.owner==binding.owner);
		assert(f.target==captured->in.target && f.width==width && f.height==height);
		tag={f.owner,f.context,f.sequence,f.target};
		auto* parts=reinterpret_cast<renku_vld_part*>(captured->in.address);
		for (unsigned i=0;i<f.count;++i) {
			const auto& p=parts[3+i*2];
			assert(nal+f.slices[i].offset!=reinterpret_cast<void*>(p.address));
			assert(!memcmp(nal+f.slices[i].offset,reinterpret_cast<void*>(p.address),p.bytes));
		}
		assert(!memcmp(expected,&commands,sizeof(commands)));
		++submits;
		return B_OK;
	},
	[](uint64_t g,const VideoTag& t,uint64_t timeout,VideoCompletion& c)->status_t {
		assert(g==token && t.equals(tag) && timeout<=250000000);
		c.tag=t;
		if (late) --c.tag.sequence;
		c.result=pending ? RENKU_VLD_PENDING :
			retired ? RENKU_VLD_RETIRED_ERROR : RENKU_VLD_VISIBLE;
		return B_OK;
	},
	[](uint64_t g,const VideoTag& t,VideoView& out)->status_t {
		assert(g==token && t.equals(tag));
		out={t,pixels.data(),pixels.size()-shortView,uv,uint32_t(pitch)};
		return B_OK;
	},
	[](uint64_t g,uint64_t owner,uint64_t context)->status_t {
		assert(g && owner==binding.owner && context==bound);
		if (refuseReturn) return B_BUSY;
		++returns;
		bound=0;
		return B_OK;
	}
};
}

area_id create_area(const char*,void**,unsigned,size_t,unsigned,unsigned)
{
	assert(false);
	return B_BAD_VALUE;
}
status_t delete_area(area_id) { assert(false); return B_BAD_VALUE; }
team_id team_get_current_team_id() { return team; }
status_t get_module(const char* name,module_info** out)
{
	if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
		*out=&service.info;
		++opens;
	} else {
		assert(!strcmp(name,RENKU_N150_VCS_IDR));
		*out=useNative ? &gN150VideoEngine.info:&engine.info;
		++moduleRefs;
	}
	return B_OK;
}
status_t put_module(const char* name)
{
	if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
		assert(opens);
		--opens;
	} else {
		assert(!strcmp(name,RENKU_N150_VCS_IDR) && moduleRefs && !bound);
		--moduleRefs;
		if (failedPut) return B_BAD_DATA;
	}
	return B_OK;
}
status_t user_memcpy(void* dst,const void* src,size_t size)
{
	if (dropAck && size==sizeof(renku_vld_control)
		&& static_cast<const renku_vld_control*>(src)->out.result==RENKU_VLD_OK)
		return B_BAD_DATA;
	memcpy(dst,src,size);
	return B_OK;
}

#include "run002_vcs_idr.inc"

void testSession(const renku_vld_control& raw,const AvcIdrQueue::Binding& capture,
	const AvcMfx& commands)
{
	captured=&raw;
	expected=&commands;
	width=capture.width;
	height=capture.height;
	pitch=width+32;
	uv=pitch*height+128;
	pixels.assign(uv+pitch*(height/2-1)+width,0xa7);
	std::vector<uint8_t> cpu(width*height*3/2);
	auto* fp=fopen("cpu.nv12","rb");
	assert(fp && fread(cpu.data(),1,cpu.size(),fp)==cpu.size() && fgetc(fp)==EOF);
	assert(!fclose(fp));
	for (unsigned y=0;y<height+height/2;++y)
		memcpy(pixels.data()+(y<height ? y*pitch : uv+(y-height)*pitch),cpu.data()+width*y,width);
	auto* hooks=find_device(device);
	assert(hooks);
	std::vector<uint8_t> readback(cpu.size()+32);
	for (int scenario=0;scenario<6;++scenario) {
		dropAck=refuseReturn=retired=pending=late=shortView=false;
		void* cookie=nullptr;
		assert(hooks->open(device,O_RDWR,&cookie)==B_OK && cookie);
		const auto issue=[&](renku_vld_control& q) {
			return hooks->control(cookie,RENKU_N150_MEDIA_VLD,&q,sizeof(q));
		};
		renku_vld_control q{};
		q.in.abi=RENKU_VLD_ABI; q.in.size=sizeof(q); q.in.op=RENKU_VLD_LIMITS;
		auto malformed=q;
		malformed.in.owner=1;
		assert(issue(malformed)==B_BAD_VALUE && !moduleRefs);
		++team;
		assert(issue(q)==B_NOT_ALLOWED && !moduleRefs);
		--team;
		assert(issue(q)==B_OK && q.out.profiles==RENKU_AVC_HIGH_IDR && moduleRefs==1);
		const auto owner=q.out.owner;
		q.out={};
		q.in.owner=owner; q.in.op=RENKU_VLD_BIND;
		q.in.profile=RENKU_AVC_HIGH_IDR;
		q.in.width=width; q.in.height=height;
		q.in.count=capture.count; q.in.bytes=q.in.count*4;
		q.in.address=uintptr_t(capture.targets);
		auto rebind=q;
		auto bad=q;
		bad.in.profile=RENKU_AVC_HIGH;
		assert(issue(bad)==B_BAD_VALUE && !bound);
		bad=q; bad.in.address=UINT64_MAX;
		assert(issue(bad)==B_BAD_DATA && !bound);
		assert(issue(q)==B_OK && bound && q.out.context==bound);
		q=raw;
		q.in.profile=RENKU_AVC_HIGH_IDR;
		q.in.owner=owner; q.in.context=bound;
		bad=q; ++bad.in.owner;
		assert(issue(bad)==B_NOT_ALLOWED);
		bad=q; ++bad.in.sequence;
		assert(issue(bad)==B_BAD_DATA);
		bad=q; bad.in.address=UINT64_MAX;
		assert(issue(bad)==B_BAD_DATA);
		auto again=q;
		const auto before=submits;
		dropAck=scenario==1;
		assert(issue(q)==(dropAck ? B_BAD_DATA : B_OK));
		assert(submits==before+1);
		if (dropAck) {
			dropAck=false;
			assert(issue(again)==B_FILE_ERROR && submits==before+1);
		} else {
			assert(issue(again)==B_BUSY);
			q={};
			q.in.abi=RENKU_VLD_ABI; q.in.size=sizeof(q);
			q.in.owner=owner; q.in.context=bound;
			q.in.target=tag.target; q.in.sequence=tag.sequence;
			q.in.op=RENKU_VLD_READ; q.in.address=uintptr_t(readback.data()+16); q.in.bytes=cpu.size();
			auto read=q;
			assert(issue(read)==B_BUSY);
			q.in.op=RENKU_VLD_WAIT; q.in.address=q.in.bytes=0;
			q.in.timeout_ns=UINT64_MAX;
			pending=true;
			assert(issue(q)==B_OK && q.out.result==RENKU_VLD_PENDING);
			assert(issue(read)==B_BUSY);
			pending=false;
			q.out={};
			late=scenario==2;
			retired=scenario==3;
			if (scenario==4) ++token;
			const auto rc=issue(q);
			if (late || retired || scenario==4) {
				if (late) assert(rc==B_BAD_DATA);
				if (retired) assert(rc==B_OK && q.out.result==RENKU_VLD_RETIRED_ERROR);
				if (scenario==4) assert(rc==B_NOT_ALLOWED);
				assert(issue(read)==B_FILE_ERROR);
			} else {
				assert(rc==B_OK && q.out.result==RENKU_VLD_VISIBLE);
				shortView=scenario==5;
				bad=read; bad.in.address=uintptr_t(&bad);
				assert(issue(bad)==B_BAD_VALUE);
				bad=read; ++bad.in.sequence;
				assert(issue(bad)==B_BAD_VALUE);
				memset(readback.data(),0xa5,readback.size());
				if (shortView) assert(issue(read)==B_BAD_DATA);
				else {
					assert(issue(read)==B_OK && read.out.bytes==cpu.size());
					assert(!memcmp(readback.data()+16,cpu.data(),cpu.size()));
					for (unsigned i=0;i<16;++i)
						assert(readback[i]==0xa5 && readback[16+cpu.size()+i]==0xa5);
					assert(issue(again)==B_BAD_DATA && submits==1);
					q.in.op=RENKU_VLD_UNBIND;
					q.in.target=q.in.sequence=q.in.timeout_ns=0;
					q.out={};
					assert(issue(q)==B_OK && !bound);
					// Same file, owner and targets. Only the context and
					// its own sequence distinguish this second submission.
					read.out={};
					q.out={};
					const auto previous=again.in.context;
					assert(issue(rebind)==B_OK && bound>previous && rebind.out.context==bound);
					assert(issue(again)==B_NOT_ALLOWED && issue(read)==B_NOT_ALLOWED);
					again.in.context=bound;
					again.in.sequence=2;
					assert(issue(again)==B_BAD_DATA && submits==1);
					again.in.sequence=1;
					assert(issue(again)==B_OK && submits==2);
					assert(issue(q)==B_NOT_ALLOWED && bound);
					q.in.context=bound;
					assert(issue(q)==B_OK && !bound);
				}
			}
		}
		assert(hooks->close(cookie)==B_OK && issue(q)==B_FILE_ERROR);
		if (scenario==1) {
			refuseReturn=true;
			assert(hooks->free(cookie)==B_BUSY && bound && moduleRefs==1 && opens==1);
			refuseReturn=false;
		}
		// put_module consumes the reference even if teardown reports failure.
		failedPut=scenario==5;
		assert(hooks->free(cookie)==(failedPut ? B_BAD_DATA:B_OK));
		assert(!moduleRefs && !opens && !bound);
		failedPut=false;
	}
	assert(submits==7 && returns==7);
	testVcs(raw,cpu,capture);
	printf("PASS kernel VLD %ux%u CPU_NV12=%zu MFX=checked contexts=%u rebind=1 lost_ack late retired revoke short_read VCS=NOT_RUN\n",
		width,height,cpu.size(),returns);
}
