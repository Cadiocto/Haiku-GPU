// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_IRIS_CLIENT_API_H
#define RENKU_RUN002_IRIS_CLIENT_API_H
// Only for the single-file EGL client. The Haiku frontend owns its
// dispatch table. Never mix it with the platform BGLView libGL.
#define GL_GLEXT_PROTOTYPES 1
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include <dlfcn.h>

namespace n150_gl {
// Optional single-translation-unit compositor. Its extra entry points
// must also come from the same private EGL image and GL dispatch.
#ifdef N150_VIDEO_API
#define N150_VIDEO_EGL(X) X(eglGetCurrentSurface) X(eglQuerySurface) X(eglSwapBuffers) X(eglSwapInterval)
#define N150_VIDEO_GL(X) X(glBindSampler) X(glColorMask) X(glDeleteSamplers) X(glGenSamplers) \
	X(glGetIntegerv) X(glGetStringi) X(glGetTexLevelParameteriv) X(glGetTexParameteriv) \
	X(glPixelStorei) X(glSamplerParameteri) X(glTexSubImage2D) X(glUniform4iv) \
	X(glGetFramebufferAttachmentParameteriv)
#else
#define N150_VIDEO_EGL(X)
#define N150_VIDEO_GL(X)
#endif
#define N150_EGL_CALLS(X) \
	X(eglBindAPI) X(eglChooseConfig) X(eglCreateContext) \
	X(eglCreatePbufferSurface) X(eglDestroyContext) X(eglDestroySurface) \
	X(eglGetCurrentContext) X(eglGetCurrentDisplay) X(eglGetError) \
	X(eglGetPlatformDisplay) X(eglGetProcAddress) X(eglInitialize) \
	X(eglMakeCurrent) X(eglQueryString) X(eglReleaseThread) \
	X(eglTerminate) N150_VIDEO_EGL(X)
#define N150_GL_CALLS(X) \
	X(glActiveTexture) X(glAttachShader) X(glBindBuffer) \
	X(glBindFramebuffer) X(glBindTexture) X(glBindVertexArray) \
	X(glBufferData) X(glCheckFramebufferStatus) X(glClear) \
	X(glClearColor) X(glClientWaitSync) X(glCompileShader) \
	X(glCreateProgram) X(glCreateShader) X(glDeleteBuffers) \
	X(glDeleteFramebuffers) X(glDeleteProgram) X(glDeleteShader) \
	X(glDeleteSync) X(glDeleteTextures) X(glDeleteVertexArrays) \
	X(glDisable) X(glDrawArrays) X(glEnableVertexAttribArray) \
	X(glFenceSync) X(glFlush) X(glFramebufferTexture2D) \
	X(glGenBuffers) X(glGenFramebuffers) X(glGenTextures) \
	X(glGenVertexArrays) X(glGetError) X(glGetProgramiv) \
	X(glGetShaderiv) X(glGetString) X(glGetUniformLocation) \
	X(glIsSync) X(glIsTexture) X(glLinkProgram) \
	X(glMapBufferRange) X(glReadPixels) X(glShaderSource) \
	X(glTexImage2D) X(glTexParameteri) X(glUniform1i) X(glUniform4i) \
	X(glUnmapBuffer) X(glUseProgram) X(glVertexAttribPointer) \
	X(glViewport) X(glWaitSync) N150_VIDEO_GL(X)

#define N150_PTR(f) static decltype(&::f) f=nullptr;
N150_EGL_CALLS(N150_PTR)
N150_GL_CALLS(N150_PTR)
#undef N150_PTR

// Retain the successful image through both release/reopen cycles.
// The caller exits immediately on any missing symbol.
static const char* failureStage="egl-load";
inline bool loadEgl()
{
#ifdef __HAIKU__
	static void* image=dlopen("libEGL_n150.so.1",RTLD_NOW|RTLD_LOCAL);
#else
	static void* image=dlopen("libEGL.so.1",RTLD_NOW|RTLD_LOCAL);
#endif
	if (!image) return false;
#define N150_RESOLVE(f) if (!(f=reinterpret_cast<decltype(f)>(dlsym(image,#f)))) { failureStage="egl-symbol-" #f; return false; }
	N150_EGL_CALLS(N150_RESOLVE)
#undef N150_RESOLVE
	return true;
}

inline bool loadGl()
{
	if (eglGetCurrentContext()==EGL_NO_CONTEXT) { failureStage="no-context"; return false; }
#define N150_RESOLVE(f) if (!(f=reinterpret_cast<decltype(f)>(eglGetProcAddress(#f)))) { failureStage="gl-symbol-" #f; return false; }
	N150_GL_CALLS(N150_RESOLVE)
#undef N150_RESOLVE
	return true;
}

#undef N150_VIDEO_EGL
#undef N150_VIDEO_GL
#undef N150_EGL_CALLS
#undef N150_GL_CALLS
}
#endif
