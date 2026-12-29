// SPDX-License-Identifier: MIT
#include "NativeTileQueue.h"
using namespace n150_tiles;
using CopyIn=bool (*)(void*,uint64_t,unsigned);
bool ownerStage(NativeTileDesktop& d,const DecodeTicket& t,const renku_vld_request& q,CopyIn copy)
{
	return copy && d.stage(t,q,copy) && d.verify(t);
}
status_t ownerStart(NativeTileDesktop& d,n150_media::NativeVcsBacking& b,
	const n150_media::VcsParkLease& l) { return d.start(b,l); }
status_t ownerClose(NativeTileDesktop& d) { return d.close(); }
bool jobPrepare(NativeTileQueue& q,const DecodeTicket& t,uint64_t serial,bool wa)
{
	return q.prepare(t,serial,wa) && q.verify(t,serial);
}
status_t jobPoll(NativeTileQueue& q,const DecodeTicket& t,uint64_t serial,bool& done)
{
	return q.poll(t,serial,0,done);
}
status_t jobStart(NativeTileQueue& q,n150_media::NativeVcsBacking& b,
	const n150_media::VcsParkLease& l) { return q.start(b,l); }
status_t jobSubmit(NativeTileQueue& q,const DecodeTicket& t,uint64_t serial)
{
	return q.submit(t,serial);
}
status_t jobClose(NativeTileQueue& q) { return q.close(); }

#include "NativeTileFile.h"
status_t fileSubmit(NativeTileFile& f,renku_vld_control& q,uint64_t serial,CopyIn copy)
{
	return copy ? f.submit(q,serial,false,copy):B_BAD_VALUE;
}
status_t fileWait(NativeTileFile& f,renku_vld_control& q) { return f.wait(q); }
status_t fileRead(NativeTileFile& f,renku_vld_control& q,uintptr_t address,uint8_t* p,size_t bytes)
{
	return f.read(q,address,p,bytes);
}
status_t fileClose(NativeTileFile& f) { return f.close(); }
