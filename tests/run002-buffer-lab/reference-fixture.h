// SPDX-License-Identifier: MIT
#pragma once
#include "host-services.inc"
#include "RcsReferenceUpload.h"

namespace reference_test {
using namespace n150_copy;
// The last 16 bytes of the first page and first 32 of the next. The
// independently generated input must match the validated RCS vertex page.
constexpr uint32_t offset=4096-16;
constexpr uint32_t bytes=3*4*sizeof(float);
struct Lab {
	device_hooks* hooks=find_device("misc/n150_buffer_lab");
	void* session=nullptr;

	Lab()
	{
		assert(hooks && hooks->open("misc/n150_buffer_lab",O_RDWR,&session)==B_OK);
	}
	~Lab()
	{
		assert(hooks->close(session)==B_OK && hooks->free(session)==B_OK);
	}
	Lab(const Lab&)=delete;
	Lab& operator=(const Lab&)=delete;

	ReferenceLab transport() const { return {session,hooks->control}; }
	status_t request(n150_buffer_lab& cmd)
	{
		return hooks->control(session,N150_LAB_CONTROL,&cmd,sizeof(cmd));
	}
	uint64_t allocate()
	{
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_ALLOC,offset+bytes,0,0,0,0,{}};
		assert(request(cmd)==B_OK && cmd.handle);
		return cmd.handle;
	}
	status_t write(uint64_t handle,unsigned variant)
	{
		constexpr float xy[][2]={{-.75f,-.75f},{.75f,-.75f},{.75f,.75f},{-.75f,.75f}};
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_WRITE,bytes,offset,handle,0,0,{}};
		for (unsigned i=0;i<3;++i) {
			const auto& point=xy[(variant+i)%4];
			const float vertex[]={point[0],point[1],.5f,1.f};
			memcpy(cmd.bytes+i*sizeof(vertex),vertex,sizeof(vertex));
		}
		return request(cmd);
	}
	status_t drop(uint64_t handle)
	{
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
		return request(cmd);
	}
};
}
