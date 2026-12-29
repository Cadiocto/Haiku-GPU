// SPDX-License-Identifier: MIT
// Model only the state tracker boundary and lifetime, not rendering.
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <mutex>
#include <new>
#include <thread>
#include <vector>
#define N150_IMAGE_FIXTURE
using simple_mtx_t=std::mutex;
#define SIMPLE_MTX_INITIALIZER {}
void simple_mtx_lock(simple_mtx_t* m){m->lock();}
void simple_mtx_unlock(simple_mtx_t* m){m->unlock();}
using EGLint=int;
using EGLenum=unsigned;
using EGLBoolean=unsigned;
using GLuint=unsigned;
using EGLClientBuffer=void*;
enum : unsigned { EGL_TRUE=1,EGL_FALSE=0,EGL_GL_TEXTURE_2D_KHR=0x30b1,
   EGL_BAD_CONTEXT=0x3006,EGL_BAD_PARAMETER=0x300c,EGL_BAD_MATCH=0x3009,
   EGL_BAD_ACCESS=0x3002,EGL_BAD_ALLOC=0x3003,GL_TEXTURE_2D=0x0de1,PIPE_TEXTURE_2D=2 };
constexpr int MAX_TEXTURE_LEVELS=15;
struct _EGLDisplay {struct {bool KHR_image_base,KHR_gl_texture_2D_image;} Extensions;};
struct _EGLImage {struct {_EGLDisplay* Display;} Resource;};
struct _EGLImageAttribs {int GLTextureLevel; unsigned ImagePreserved;};
struct pipe_resource {
   unsigned target=2,format=20,nr_samples=1,last_level=3;
   void* screen=nullptr;
   std::atomic<int> refs{1};
};
struct st_egl_image {
   pipe_resource* texture=nullptr;
   unsigned format=0,internalformat=0,level=0,layer=0;
   bool imported_dmabuf=false;
};
struct pipe_frontend_screen {
   bool (*get_egl_image)(pipe_frontend_screen*,void*,st_egl_image*);
   bool (*validate_egl_image)(pipe_frontend_screen*,void*);
};
struct Object {
   struct {int BaseLevel,MinLayer,MinLevel;} Attrib;
   struct ImageData {pipe_resource* pt; int InternalFormat; unsigned Width,Height;} *Image[1][15];
   bool _BaseComplete,_MipmapComplete,External;
   int _MaxLevel;
   unsigned Target;
};
struct Context {struct SharedData {bool HasExternallySharedImages;} *Shared; Object* tex;};
struct _EGLContext {Context* ctx; void* screen; pipe_frontend_screen* frontend_screen;};
static int last;
void _eglError(int e,const char*){last=e;}
void _eglInitImage(_EGLImage* i,_EGLDisplay* d){i->Resource.Display=d;}
bool _eglParseImageAttribList(_EGLImageAttribs* a,_EGLDisplay*,const int* v) {
   if (v) a->GLTextureLevel=*v;
   return true;
}
void pipe_resource_reference(pipe_resource** out,pipe_resource* p) {
   if (p) assert(p->refs.fetch_add(1)>0);
   if (*out) assert((*out)->refs.fetch_sub(1)>0);
   *out=p;
}
void _mesa_glthread_finish(Context*){}
Object* _mesa_lookup_texture(Context* c,unsigned n){return n==7?c->tex:nullptr;}
void _mesa_test_texobj_completeness(Context*,Object*){}
_EGLContext* n150_context_for_image(_EGLContext* c){return c;}
#include "texture-image.inc"

int main() {
   _EGLDisplay d{},other{};
   pipe_frontend_screen f{},foreign{};
   n150_install_images(&d,&f);
   assert(d.Extensions.KHR_image_base && d.Extensions.KHR_gl_texture_2D_image);
   pipe_resource resource;
   resource.screen=&f;
   Object obj{};
   Object::ImageData pixels{&resource,0x8232,854,480};
   obj.Image[0][0]=obj.Image[0][1]=&pixels;
   obj._BaseComplete=obj._MipmapComplete=true;
   obj.Target=GL_TEXTURE_2D;
   obj._MaxLevel=1;
   Context::SharedData shared{};
   Context ctx{&shared,&obj};
   _EGLContext c{&ctx,&f,&f};
   auto make=[&](int level,uintptr_t id=7) {
      return n150_create_image(&d,&c,EGL_GL_TEXTURE_2D_KHR,reinterpret_cast<void*>(id),&level);
   };
   assert(!make(0,0) && !make(0,1) && !make(-1) && !make(15) && !make(2));
   obj._MipmapComplete=false;
   assert(!make(1));
   obj._MipmapComplete=true;
   resource.screen=&foreign;
   assert(!make(0));
   resource.screen=&f;
   obj.External=true;
   assert(!make(0));
   obj.External=false;
   auto* a=make(0);
   auto* b=make(1);
   assert(a && b && !make(0) && last==EGL_BAD_ACCESS && shared.HasExternallySharedImages);
   assert(!f.validate_egl_image(&foreign,a) && f.validate_egl_image(&f,b));
   assert(!n150_destroy_image(&other,a) && resource.refs==3);
   st_egl_image sibling{};
   assert(f.get_egl_image(&f,b,&sibling) && sibling.texture==&resource && sibling.level==1);
   assert(sibling.internalformat==0x8232 && sibling.format==20 && !sibling.imported_dmabuf);
   pipe_resource_reference(&pixels.pt,nullptr);
   assert(n150_destroy_image(&d,b) && !n150_destroy_image(&d,b) && resource.refs==2);
   std::atomic<unsigned> ready{0},hits{0};
   std::atomic<bool> destroyed{false};
   std::vector<std::thread> threads;
   for (unsigned i=0;i<4;i++) threads.emplace_back([&]{
      st_egl_image hold{};
      assert(f.get_egl_image(&f,a,&hold));
      ++ready;
      while (ready<5) std::this_thread::yield();
      for (unsigned j=0;j<10000;j++) {
         if (j==1000) while (!destroyed) std::this_thread::yield();
         st_egl_image current{};
         if (f.get_egl_image(&f,a,&current)) {
            ++hits;
            pipe_resource_reference(&current.texture,nullptr);
         }
      }
      pipe_resource_reference(&hold.texture,nullptr);
   });
   while (ready<4) std::this_thread::yield();
   ++ready;
   while (hits<256) std::this_thread::yield();
   assert(n150_destroy_image(&d,a));
   destroyed=true;
   for (auto& t:threads) t.join();
   assert(hits>=256 && hits<=4000 && !f.validate_egl_image(&f,a) && !n150_images && resource.refs==1);
   assert(sibling.texture==&resource);
   pipe_resource_reference(&sibling.texture,nullptr);
   assert(resource.refs==0);
   printf("PASS EGL texture lifetime: 2 levels, 4 readers, 40000 lookups, hits=%u refs=0 GPU=NOT_RUN\n",hits.load());
}
