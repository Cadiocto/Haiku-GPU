// SPDX-License-Identifier: MIT
// Real render driver's control path. Mock only the kernel and render service.
#include <Drivers.h>
#include <team.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include "NativeRenderService.h"
#include "RenderMediaAbi.h"
#include "RenderMediaVld.h"

namespace {
team_id team=5;
uint32_t state=N150_RENDER_BACKEND_NOT_STARTED;
unsigned calls=0,failCopy=0;
status_t queryStatus=B_OK,nativeStatus=B_NOT_ALLOWED;
status_t query(uint32_t* backend,int32_t* status)
{
	++calls;
	*backend=state;
	*status=nativeStatus;
	return queryStatus;
}
status_t unexpected(uint64_t,const n150_render_blt*,const void*,void*)
{
	assert(false);
	return B_NOT_SUPPORTED;
}
n150_render_service_info service{{RENKU_N150_RENDER_SERVICE,0,nullptr},unexpected,query};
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
	if (strcmp(name,RENKU_N150_RENDER_SERVICE)!=0) return B_NOT_SUPPORTED;
	*out=&service.info;
	return B_OK;
}
status_t put_module(const char*) { return B_OK; }
status_t user_memcpy(void* dst,const void* src,size_t size)
{
	if(failCopy && !--failCopy) return B_BAD_DATA;
	memcpy(dst,src,size);
	return B_OK;
}
int main()
{
	const char* name="misc/n150_render";
	device_hooks* hooks=find_device(name);
	void* session=nullptr;
	assert(hooks && hooks->open(name,O_RDWR,&session)==B_OK && session);
	renku_n150_media_caps caps{};
	caps.version=RENKU_N150_MEDIA_VERSION;
	caps.size=sizeof(caps);
	const auto initial=caps;
	const auto run=[&] {
		return hooks->control(session,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps));
	};
	assert(hooks->control(session,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps)-1)==B_BAD_VALUE);
	for(size_t i=0;i<sizeof(caps);i++) {
		caps=initial;
		reinterpret_cast<unsigned char*>(&caps)[i]^=1;
		assert(run()==B_BAD_VALUE);
	}
	caps=initial;
	team++;
	assert(run()==B_NOT_ALLOWED);
	team--;
	failCopy=1;
	assert(run()==B_BAD_DATA && !calls);
	assert(run()==B_OK && !memcmp(&caps,&initial,sizeof(caps)));
	// VLD has a separate, optional engine owner. Reject malformed controls
	// before any attempt to acquire it.
	renku_vld_control q{};
	q.in.abi=RENKU_VLD_ABI;
	q.in.size=sizeof(q);
	q.in.op=RENKU_VLD_LIMITS;
	assert(hooks->control(session,RENKU_N150_MEDIA_VLD,&q,sizeof(q)-1)==B_BAD_VALUE);
	assert(hooks->control(session,RENKU_N150_MEDIA_VLD,&q,sizeof(q))==B_NOT_SUPPORTED);
	assert(!q.out.result && !q.out.owner);
	state=N150_RENDER_BACKEND_READY;
	assert(run()==B_NOT_ALLOWED);
	nativeStatus=B_OK;
	assert(run()==B_OK && !memcmp(&caps,&initial,sizeof(caps)));
	failCopy=2;
	assert(run()==B_BAD_DATA);
	state=N150_RENDER_BACKEND_QUARANTINED;
	nativeStatus=B_BUSY;
	assert(run()==B_BUSY);
	state=N150_RENDER_BACKEND_BLOCKED;
	queryStatus=B_BAD_DATA;
	assert(run()==B_BAD_DATA && calls==6);
	assert(hooks->close(session)==B_OK && run()==B_FILE_ERROR && calls==6);
	assert(hooks->free(session)==B_OK);
	puts("PASS render media discovery BCS_ONLY codecs=0 vcs_submit=0 malformed=32 "
		"team closed copyin copyout ready cold quarantine backend_error");
}
