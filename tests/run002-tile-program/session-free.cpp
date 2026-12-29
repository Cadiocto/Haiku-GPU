// SPDX-License-Identifier: MIT
// Force code generation for the kernel adapter independently of the
// platform fixture, including the native admission branch.
#include "NativeTileSession.h"

using namespace n150_tiles;
using Session=NativeTileSession;
using CopyIn=bool (*)(void*,uint64_t,size_t);
status_t filePrepare(Session& s,const NativeTileDesktop::Binding& b,
	NativeTileDesktop::Policy p,NativeTileFile::Access a)
{
	return s.prepare(b,p,a);
}
status_t fileBind(Session& s,n150_media::NativeVcsBacking& b,const n150_media::VcsParkLease& l)
{
	return s.bind(b,l);
}
status_t fileCopy(Session& s,const renku_vld_control& q,CopyIn copy)
{
	return s.snapshot(q,copy);
}
status_t filePost(Session& s,renku_vld_control& q,uint64_t serial,bool wa)
{
	const auto rc=s.submit(q,serial,wa);
	s.clear();
	return rc;
}
status_t filePoll(Session& s,renku_vld_control& q) { return s.wait(q); }
status_t filePixels(Session& s,renku_vld_control& q,uintptr_t address,uint8_t* dst,size_t length)
{
	return s.read(q,address,dst,length);
}
status_t fileStop(Session& s) { return s.close(); }
bool fileReceipt(Session& s,n150_media::VcsParkReturn& proof) { return s.receipt(proof); }
