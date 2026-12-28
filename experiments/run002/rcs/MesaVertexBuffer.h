// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_MESA_VERTEX_BUFFER_H
#define RENKU_RUN002_MESA_VERTEX_BUFFER_H
#include "RcsReferenceUpload.h"
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace n150_gl {

// User-side BufferLab v1 transport for the existing fixed vertex upload.
// Keep the descriptor open through every signalled or retried lease.
// CPU staging only. No GEM, GPU mapping or external process ownership.
class MesaVertexBuffer {
public:
	MesaVertexBuffer()=default;
	MesaVertexBuffer(const MesaVertexBuffer&)=delete;
	MesaVertexBuffer& operator=(const MesaVertexBuffer&)=delete;
	static constexpr uint32_t offset=4096-16;
	uint64_t handle() const { return fHandle; }
	n150_copy::ReferenceLab transport() {
		return {this,[](void* p,uint32_t op,void* data,size_t n)->int32_t {
			auto& b=*static_cast<MesaVertexBuffer*>(p);
			return b.fFd<0 ? -1 : ioctl(b.fFd,op,data,n);
		}};
	}

	bool open() {
		if (fFd>=0 || fHandle) return false;
		fFd=::open(RENKU_N150_BUFFER_LAB,O_RDWR|O_CLOEXEC);
		if (fFd<0) return false;
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_QUERY,0,0,0,0,0,{}};
		if (!control(cmd) || cmd.version!=N150_LAB_VERSION || cmd.capabilities!=1)
			return discard();
		cmd={N150_LAB_VERSION,N150_LAB_ALLOC,offset+48,0,0,0,0,{}};
		if (!control(cmd) || !cmd.handle) return discard();
		fHandle=cmd.handle;
		return true;
	}

	bool write(const float (&vertices)[3][4]) {
		static_assert(sizeof(vertices)==48);
		if (!fHandle) return false;
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_WRITE,sizeof(vertices),offset,fHandle,0,0,{}};
		memcpy(cmd.bytes,vertices,sizeof(vertices));
		return control(cmd);
	}

	bool close() {
		if (fFd<0) return true;
		n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_FREE,0,0,fHandle,0,0,{}};
		if (!control(cmd)) return false; // still sealed, or pending revoke
		fHandle=0;
		const int fd=fFd;
		fFd=-1;
		return ::close(fd)==0;
	}

private:
	bool discard() { ::close(fFd); fFd=-1; return false; }
	bool control(n150_buffer_lab& cmd) {
		return ioctl(fFd,N150_LAB_CONTROL,static_cast<void*>(&cmd),sizeof(cmd))==0;
	}
	int fFd=-1;
	uint64_t fHandle=0;
};
}
#endif
