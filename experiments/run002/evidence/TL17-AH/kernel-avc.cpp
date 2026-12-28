#include "RenderAvcIdr.h"
using Queue=n150_media::AvcIdrQueue;
static_assert(sizeof(Queue)<8192 && sizeof(Queue::Frame)<1200);
extern "C" bool copy_user(void*,uint64_t,size_t);
extern "C" int prepare_idr(Queue& q,const renku_vld_control& request)
{
	return int(q.stage(request,copy_user));
}
