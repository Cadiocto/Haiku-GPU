// SPDX-License-Identifier: MIT
// Linux-only paired EGL probe. Retain the original client, pixel tests,
// release/reopen and PBO code. The optional private Exchange differs only
// in the writer-side reclaim wait. No instrumentation is linked on target.
#include "IrisClientApi.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace n150_gl::probe {
enum Step { Idle, Published, Reading, Copied, Draining, CpuWait, Ready,
	PackDeleted, Mapped, Compared, Reclaim, ProducerDeleted };
Step step=Idle;
EGLContext writer,reader;
GLsync produced,consumed,pack;
unsigned frames,deleted,targets,unpacked,already,waited,clientReclaims,serverReclaims,retiredInputs;
int width,height;
GLuint output,pbo;
std::vector<unsigned char> previous;
FILE* bytes;
bool textures;
const char* fault;
void must(bool ok)
{
	if (!ok) {
		std::fprintf(stderr,"BAD_EXCHANGE step=%d completed=%u\n",int(step),frames);
		std::exit(2);
	}
}
bool inject(const char* type)
{
	if (frames!=1 || !fault || std::strcmp(type,fault)) return false;
	std::fprintf(stderr,"INJECT %s completed=%u\n",type,frames);
	return true;
}
GLsync fence(GLenum type,GLbitfield flags)
{
	must(type==GL_SYNC_GPU_COMMANDS_COMPLETE && !flags);
	const auto f=glFenceSync(type,flags);
	must(f && glIsSync(f));
	const auto ctx=eglGetCurrentContext();
	if (step==Idle) {
		must(ctx && output && pbo);
		writer=ctx;
		produced=f;
		step=Published;
	} else if (step==Copied) {
		must(ctx==reader && f!=produced);
		consumed=f;
		step=Draining;
	} else {
		must(step==Draining && ctx==reader && f!=produced && f!=consumed);
		pack=f;
		step=CpuWait;
	}
	return f;
}
void server(GLsync f,GLbitfield flags,GLuint64 timeout)
{
	must(!flags && timeout==GL_TIMEOUT_IGNORED && glIsSync(f));
	if (step==Published) {
		reader=eglGetCurrentContext();
		must(reader && reader!=writer && f==produced);
		step=Reading;
	} else {
		must(step==Compared && eglGetCurrentContext()==writer && f==consumed);
		++serverReclaims;
		if (inject("reclaim")) flags=1; // GL_INVALID_VALUE must be detected.
		step=Reclaim;
	}
	glWaitSync(f,flags,timeout);
}
GLenum client(GLsync f,GLbitfield flags,GLuint64 timeout)
{
	must(glIsSync(f));
	const bool cpu=step==CpuWait;
	if (cpu) {
		must(f==pack && eglGetCurrentContext()==reader
			&& flags==GL_SYNC_FLUSH_COMMANDS_BIT && timeout==1000000000ULL);
		step=Ready;
	} else {
		must(step==Compared && f==consumed && eglGetCurrentContext()==writer && !flags && !timeout);
		++clientReclaims;
		step=Reclaim;
	}
	const auto result=glClientWaitSync(f,flags,timeout);
	if (cpu) {
		already+=result==GL_ALREADY_SIGNALED;
		waited+=result==GL_CONDITION_SATISFIED;
	}
	if (inject(cpu ? "timeout":"reclaim")) return GL_TIMEOUT_EXPIRED;
	return result;
}
void remove(GLsync f)
{
	must(glIsSync(f));
	if (step==Ready) {
		must(f==pack && eglGetCurrentContext()==reader);
		step=PackDeleted;
	} else if (step==Reclaim) {
		must(f==produced && eglGetCurrentContext()==writer);
		step=ProducerDeleted;
	} else {
		must(step==ProducerDeleted && f==consumed && eglGetCurrentContext()==writer);
		step=Idle;
		++frames;
	}
	glDeleteSync(f);
	must(!glIsSync(f));
	++deleted;
}
void attach(GLenum target,GLenum attachment,GLenum kind,GLuint name,GLint level)
{
	if (target==GL_FRAMEBUFFER) {
		must(step==Idle && !output && name);
		output=name;
	} else must(target==GL_READ_FRAMEBUFFER && step==Reading && output==name);
	glFramebufferTexture2D(target,attachment,kind,name,level);
}
void freeTextures(GLsizei count,const GLuint* names)
{
	const bool drop=count==1 && *names==output;
	if (drop) must(output && step==Idle && glIsTexture(output));
	const bool renew=textures && count==1 && !drop;
	if (renew) must(step==Idle && eglGetCurrentContext()==writer && glIsTexture(*names));
	glDeleteTextures(count,names);
	if (renew) { must(!glIsTexture(*names)); ++retiredInputs; }
	if (drop) {
		must(!glIsTexture(output));
		output=0;
		++targets;
	}
}
void bind(GLenum target,GLuint name)
{
	if (target==GL_PIXEL_PACK_BUFFER) {
		must(!pbo && name && step==Idle);
		pbo=name;
	}
	glBindBuffer(target,name);
}
void freeBuffers(GLsizei count,const GLuint* names)
{
	if (count!=1 || *names!=pbo) return glDeleteBuffers(count,names);
	const auto isBuffer=reinterpret_cast<decltype(&::glIsBuffer)>(eglGetProcAddress("glIsBuffer"));
	must(isBuffer && step==Idle && eglGetCurrentContext()==reader && pbo && isBuffer(pbo));
	glDeleteBuffers(count,names);
	must(!isBuffer(pbo));
	pbo=0;
	++unpacked;
}
void pixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLenum type,void* ptr)
{
	must(step==Reading && !x && !y && format==GL_RGBA && type==GL_UNSIGNED_BYTE && !ptr);
	const auto i=frames%(textures ? 18:16);
	width=textures ? (i>=16 ? 1200:128):(i>=4 && i<8 ? 40:32);
	height=textures ? (i>=16 ? 1920:128):(i>=8 && i<12 ? 36:32);
	must(w==width && h==height);
	glReadPixels(x,y,w,h,format,type,ptr);
	step=Copied;
}
void* map(GLenum target,GLintptr offset,GLsizeiptr length,GLbitfield access)
{
	if (target!=GL_PIXEL_PACK_BUFFER) return glMapBufferRange(target,offset,length,access);
	must(step==PackDeleted && !offset && length==4*width*height && access==GL_MAP_READ_BIT
		&& eglGetCurrentContext()==reader && glIsSync(produced) && glIsSync(consumed));
	if (inject("map")) return nullptr;
	auto* data=static_cast<unsigned char*>(glMapBufferRange(target,offset,length,access));
	if (!data) return nullptr;
	step=Mapped;
	if (inject("stale")) {
		must(previous.size()==size_t(length));
		return previous.data(); // compare with the preceding frame in this test only
	}
	if (fault && !frames) previous.assign(data,data+length);
	must(std::fwrite(data,1,length,bytes)==size_t(length));
	return data;
}
GLboolean unmap(GLenum target)
{
	const auto result=glUnmapBuffer(target);
	if (target==GL_PIXEL_PACK_BUFFER) {
		must(step==Mapped);
		step=Compared;
		if (inject("unmap")) return GL_FALSE;
	}
	return result;
}
}

#define glFenceSync(...) probe::fence(__VA_ARGS__)
#define glWaitSync(...) probe::server(__VA_ARGS__)
#define glClientWaitSync(...) probe::client(__VA_ARGS__)
#define glDeleteSync(...) probe::remove(__VA_ARGS__)
#define glBindBuffer(...) probe::bind(__VA_ARGS__)
#define glDeleteBuffers(...) probe::freeBuffers(__VA_ARGS__)
#define glFramebufferTexture2D(...) probe::attach(__VA_ARGS__)
#define glDeleteTextures(...) probe::freeTextures(__VA_ARGS__)
#define glReadPixels(...) probe::pixels(__VA_ARGS__)
#define glMapBufferRange(...) probe::map(__VA_ARGS__)
#define glUnmapBuffer(...) probe::unmap(__VA_ARGS__)
#ifdef SERVER_RECLAIM
#include "PrivateExchange.h"
#endif
#define main iris_main
#include "iris-client.cpp"
#undef main

int main(int argc,char** argv)
{
	using namespace n150_gl::probe;
	if (argc!=3 && argc!=4) return 2;
	textures=!std::strcmp(argv[1],"--texture-software");
	if (!textures && std::strcmp(argv[1],"--software")) return 2;
	fault=argc==4 ? argv[3]:nullptr;
	bytes=std::fopen(argv[2],"wb");
	must(bytes);
	char* args[]={argv[0],argv[1],nullptr};
	const int rc=iris_main(2,args);
	if (rc) return rc;
	must(!fault && std::fclose(bytes)==0 && !output && !pbo && step==Idle);
	must(frames==(textures ? 36u:32u) && deleted==frames*3 && already+waited==frames);
	must(targets==(textures ? 4u:8u) && unpacked==(textures ? 4u:2u));
	must(retiredInputs==(textures ? 60u:0u));
#ifdef SERVER_RECLAIM
	must(!clientReclaims && serverReclaims==frames);
#else
	must(!serverReclaims && clientReclaims==frames);
#endif
	std::printf("EXCHANGE frames=%u released_sync=%u released_targets=%u released_pbo=%u "
		"cpu_already=%u cpu_satisfied=%u client_reclaims=%u server_reclaims=%u retired_inputs=%u GPU=NOT_RUN\n",
		frames,deleted,targets,unpacked,already,waited,clientReclaims,serverReclaims,retiredInputs);
}
