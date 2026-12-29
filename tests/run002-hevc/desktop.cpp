// SPDX-License-Identifier: MIT
// Build all cold entry points with the kernel stack and ABI constraints.
#include "NativeHevcDesktop.h"
#include <new>
using namespace n150_media;
using D=NativeHevcDesktop;
extern "C" bool hcp_budget(unsigned w,unsigned h,unsigned count,NativeVcsBacking::Pool& out)
{
	return D::budget(w,h,count,out);
}
extern "C" status_t hcp_start(D& owner,NativeVcsBacking& b,const VcsParkLease& l)
{
	return owner.start(b,l);
}
extern "C" status_t hcp_submit(D& owner,uint64_t serial) { return owner.submit(serial); }
extern "C" status_t hcp_wait(D& owner,const VideoTag& tag,VideoCompletion& result)
{
	return owner.wait(tag,250000000,result);
}
extern "C" bool hcp_read(D& owner,const VideoTag& tag,const LinearSurface& l,uint8_t* p,size_t n)
{
	return owner.read(tag,l,p,n);
}
extern "C" status_t hcp_close(D& owner,VcsParkReturn& proof)
{
	const auto rc=owner.close();
	return rc==B_OK && owner.receipt(proof) ? B_OK:B_BUSY;
}
extern "C" void hcp_construct(D* p,HevcHcp& queue,const D::Policy& policy)
{
	new (p) D(queue,policy);
}
