// SPDX-License-Identifier: MIT
// Embedded into the private Haiku EGL translation unit. Texture siblings
// on one Gallium frontend screen only. No native buffers or dma-buf import.
#ifndef N150_IMAGE_FIXTURE
#include "main/glthread.h"
#include "main/texobj.h"
#include "util/simple_mtx.h"
#endif

struct n150_texture_image {
   _EGLImage base;
   struct pipe_frontend_screen *owner;
   struct pipe_resource *resource;
   unsigned level, internal;
   n150_texture_image *next;
};

// GL dispatch may be on a worker with no current EGL context. Pin the
// pipe_resource before dropping the registry lock. Never call GL, destroy
// a resource or wait for another thread with the registry locked.
static simple_mtx_t n150_images_lock = SIMPLE_MTX_INITIALIZER;
static n150_texture_image *n150_images;

static bool
n150_find_image(struct pipe_frontend_screen *owner, void *token,
                struct st_egl_image *out)
{
   if (!owner || !token)
      return false;
   bool found = false;
   simple_mtx_lock(&n150_images_lock);
   for (auto *p = n150_images; p; p = p->next) {
      if (&p->base != token || p->owner != owner)
         continue;
      if (out) {
         // The Gallium state tracker provides a cleared destination.
         pipe_resource_reference(&out->texture, p->resource);
         out->format = p->resource->format;
         out->internalformat = p->internal;
         out->level = p->level;
         out->layer = 0;
         out->imported_dmabuf = false;
      }
      found = true;
      break;
   }
   simple_mtx_unlock(&n150_images_lock);
   return found;
}

static bool
n150_check_image(struct pipe_frontend_screen *owner, void *token)
{
   return n150_find_image(owner, token, nullptr);
}

static _EGLImage *
n150_image_error(EGLint code)
{
   _eglError(code, "eglCreateImageKHR");
   return nullptr;
}

static _EGLImage *
n150_create_image(_EGLDisplay *disp, _EGLContext *context, EGLenum target,
                  EGLClientBuffer buffer, const EGLint *list)
{
   const uintptr_t name = reinterpret_cast<uintptr_t>(buffer);
   if (!context || target != EGL_GL_TEXTURE_2D_KHR || !name || name > UINT32_MAX)
      return n150_image_error(EGL_BAD_PARAMETER);

   _EGLImageAttribs a{};
   if (!_eglParseImageAttribList(&a, disp, list))
      return nullptr;
   const int level = a.GLTextureLevel;
   if (level < 0 || level >= MAX_TEXTURE_LEVELS || a.ImagePreserved > EGL_TRUE)
      return n150_image_error(EGL_BAD_PARAMETER);

   auto *st = n150_context_for_image(context);
   if (!st || !st->ctx || !st->frontend_screen || !st->screen)
      return n150_image_error(EGL_BAD_CONTEXT);
   auto *ctx = st->ctx;
   _mesa_glthread_finish(ctx);
   auto *tex = _mesa_lookup_texture(ctx, static_cast<GLuint>(name));
   if (!tex || tex->Target != GL_TEXTURE_2D)
      return n150_image_error(EGL_BAD_PARAMETER);
   _mesa_test_texobj_completeness(ctx, tex);
   if (!tex->_BaseComplete || (level && !tex->_MipmapComplete))
      return n150_image_error(EGL_BAD_PARAMETER);
   if (level < tex->Attrib.BaseLevel || level > tex->_MaxLevel)
      return n150_image_error(EGL_BAD_MATCH);

   auto *src = tex->Image[0][level];
   if (!src || !src->pt || !src->Width || !src->Height)
      return n150_image_error(EGL_BAD_PARAMETER);
   auto *r = src->pt;
   // Do not reinterpret a layer, view, multisample or foreign resource.
   if (r->target != PIPE_TEXTURE_2D || r->screen != st->screen ||
       tex->Attrib.MinLayer || tex->Attrib.MinLevel || r->nr_samples > 1 ||
       static_cast<unsigned>(level) > r->last_level)
      return n150_image_error(EGL_BAD_MATCH);
   if (tex->External)
      return n150_image_error(EGL_BAD_ACCESS);

   auto *image = new (std::nothrow) n150_texture_image{};
   if (!image)
      return n150_image_error(EGL_BAD_ALLOC);
   image->owner = st->frontend_screen;
   image->level = level;
   image->internal = src->InternalFormat;
   pipe_resource_reference(&image->resource, r);
   _eglInitImage(&image->base, disp);

   simple_mtx_lock(&n150_images_lock);
   bool duplicate = false;
   for (auto *q = n150_images; q; q = q->next) {
      if (q->resource == r && q->level == image->level) {
         duplicate = true;
         break;
      }
   }
   if (!duplicate) {
      image->next = n150_images;
      n150_images = image;
   }
   simple_mtx_unlock(&n150_images_lock);
   if (duplicate) {
      pipe_resource_reference(&image->resource, nullptr);
      delete image;
      return n150_image_error(EGL_BAD_ACCESS);
   }
   ctx->Shared->HasExternallySharedImages = true;
   return &image->base;
}

static EGLBoolean
n150_destroy_image(_EGLDisplay *disp, _EGLImage *base)
{
   simple_mtx_lock(&n150_images_lock);
   auto **link = &n150_images;
   while (*link && &(*link)->base != base)
      link = &(*link)->next;
   auto *p = *link;
   if (p && p->base.Resource.Display == disp)
      *link = p->next;
   else
      p = nullptr;
   simple_mtx_unlock(&n150_images_lock);
   if (!p)
      return EGL_FALSE;
   pipe_resource_reference(&p->resource, nullptr);
   delete p;
   return EGL_TRUE;
}

static void
n150_install_images(_EGLDisplay *disp, struct pipe_frontend_screen *screen)
{
   screen->get_egl_image = n150_find_image;
   screen->validate_egl_image = n150_check_image;
   disp->Extensions.KHR_image_base = EGL_TRUE;
   disp->Extensions.KHR_gl_texture_2D_image = EGL_TRUE;
}
