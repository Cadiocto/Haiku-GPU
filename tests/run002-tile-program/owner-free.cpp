// SPDX-License-Identifier: MIT
#include "NativeTileDesktop.h"
using namespace n150_tiles;
using CopyIn=bool (*)(void*,uint64_t,unsigned);
bool ownerStage(NativeTileDesktop& d,const DecodeTicket& t,const renku_vld_request& q,CopyIn copy)
{
	return copy && d.stage(t,q,copy) && d.verify(t);
}
status_t ownerStart(NativeTileDesktop& d,n150_media::NativeVcsBacking& b,
	const n150_media::VcsParkLease& l) { return d.start(b,l); }
status_t ownerClose(NativeTileDesktop& d) { return d.close(); }
