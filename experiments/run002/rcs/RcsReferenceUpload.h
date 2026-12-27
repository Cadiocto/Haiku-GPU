// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_REFERENCE_UPLOAD_H
#define RENKU_RUN002_RCS_REFERENCE_UPLOAD_H

#include "RcsStage.h"
#include "../render/BufferLabAbi.h"
#include <string.h>

namespace n150_copy {

// One serialized, caller-owned open. Keep it alive through the last reader.
// A native adapter can wrap ioctl. The host test runs the driver's control hook.
struct ReferenceLab {
	void* cookie;
	int32_t (*control)(void*,uint32_t,void*,size_t);
};

struct ReferenceImage {
	const DmaPage (&pages)[kRcsVmPages];
	unsigned pat,variant;
	uint32_t sequence,nonce;
};

struct ReferenceTicket { uint64_t handle,serial; };
enum class ReferenceWait { Pending, Signaled, Failed };
struct ReferenceFence {
	void* token;
	ReferenceWait (*wait)(void*);
};
using ReferenceDraw=ReferenceFence (*)(void*,const void*,size_t);
enum class ReferenceResult { Rejected, Busy, Queued, Stale, Pending, RetryRelease, Complete, Lost };

// A fixed-scene CPU upload to GL. The staged private PPGTT is an independent
// admission check only. Never expose its addresses, accept a client command,
// mark an RCS receipt, or translate a software fence into native retirement.
class RcsReferenceUpload {
public:
	RcsReferenceUpload()=default;
	RcsReferenceUpload(const RcsReferenceUpload&)=delete;
	RcsReferenceUpload& operator=(const RcsReferenceUpload&)=delete;

	ReferenceResult submit(ReferenceLab lab,uint64_t handle,uint32_t offset,
		const ReferenceImage& image,ReferenceDraw draw,void* context,ReferenceTicket& out)
	{
		using UploadStatus=ReferenceResult;
		if (fState==State::Lost) return UploadStatus::Lost;
		if (fState!=State::Idle) return UploadStatus::Busy;
		out={};
		if (!lab.control || !handle || !draw || (offset&3)) return UploadStatus::Rejected;
		fLab=lab;
		fLease={{N150_LAB_MAP_VERSION,0,handle,0,0,0,0,0},0};
		auto& view=fLease.view;
		if (!control(N150_LAB_CPU_MAP,view)) return UploadStatus::Rejected;
		fState=State::Mapped;
		if (view.version!=N150_LAB_MAP_VERSION || view.flags || view.handle!=handle
			|| !view.address || view.area<0 || view.reserved || view.padding
			|| view.length>N150_LAB_MAX_BYTES || offset>view.length
			|| kBytes>view.length-offset || view.address>UINTPTR_MAX-(view.length-1))
			return reject();
		// Copyout can fail even after the driver consumed a serial. Never
		// use the in/out request as our only record of a successful map.
		n150_buffer_cpu_lease published{view,0};
		if (!control(N150_LAB_CPU_PUBLISH,published)) return reject();
		fState=State::Sealed;
		if (!published.serial || memcmp(&view,&published.view,sizeof(view))!=0)
			return lose();
		fLease=published;
		// Read one generation under the driver's lock. Never follow a CPU
		// address from the user mapping after an address-space transition.
		fSnapshot={N150_LAB_VERTEX_VERSION,offset,handle,fLease.serial,{}};
		if (!control(N150_LAB_CPU_VERTEX,fSnapshot)
			|| fSnapshot.version!=N150_LAB_VERTEX_VERSION || fSnapshot.offset!=offset
			|| fSnapshot.handle!=handle || fSnapshot.serial!=fLease.serial) return reject();
		const auto* bytes=fSnapshot.words;
		static_assert(sizeof(fSnapshot.words)==kBytes);
		// Check the complete inactive tree after the final control callback.
		// The caller holds the image exclusively until draw has returned.
		if (!validateRcsProofImage(image.pages,image.pat,image.variant,image.sequence,image.nonce)
			|| memcmp(bytes,image.pages[kRcsBatchPage+3].cpu,kBytes)!=0) return reject();
		fState=State::Submitting;
		fFence=draw(context,bytes,kBytes);
		if (!fFence.token || !fFence.wait) return lose();
		fState=State::Waiting;
		out={handle,fLease.serial};
		return UploadStatus::Queued;
	}

	ReferenceResult finish(ReferenceTicket ticket)
	{
		using UploadStatus=ReferenceResult;
		if (fState==State::Lost) return UploadStatus::Lost;
		if ((fState!=State::Waiting && fState!=State::Ready)
			|| ticket.handle!=fLease.view.handle || ticket.serial!=fLease.serial)
			return UploadStatus::Stale;
		if (fState==State::Waiting) {
			fState=State::Polling;
			const auto result=fFence.wait(fFence.token);
			if (result==ReferenceWait::Pending) {
				fState=State::Waiting;
				return UploadStatus::Pending;
			}
			if (result!=ReferenceWait::Signaled) return lose();
			fState=State::Ready;
		}
		return release() ? UploadStatus::Complete : UploadStatus::RetryRelease;
	}

	// Only a rejected, never-queued upload may be unwound without its fence.
	bool rollback()
	{
		return fState==State::Idle
			|| ((fState==State::Mapped || fState==State::Sealed) && release());
	}

private:
	static constexpr size_t kBytes=3*4*sizeof(uint32_t);
	enum class State { Idle, Mapped, Sealed, Control, Submitting, Waiting, Polling, Ready, Lost };
	State fState=State::Idle;
	ReferenceLab fLab{};
	n150_buffer_cpu_lease fLease{};
	ReferenceFence fFence{};
	n150_buffer_cpu_vertex fSnapshot{};

	template<class T> bool control(uint32_t op,T& arg)
	{
		// Treat transport callbacks like draw and wait. A nested finish
		// inside RELEASE must not consume the lease while the outer owner
		// is still deciding whether it needs a retry.
		const auto previous=fState;
		fState=State::Control;
		const auto result=fLab.control(fLab.cookie,op,&arg,sizeof(arg));
		fState=previous;
		return result==0;
	}
	bool release()
	{
		auto copy=fLease;
		if (!(fState==State::Mapped ? control(N150_LAB_CPU_UNMAP,copy.view)
			: control(N150_LAB_CPU_RELEASE,copy))) return false;
		fState=State::Idle;
		fLab={}; fLease={}; fFence={}; fSnapshot={};
		return true;
	}
	ReferenceResult reject()
	{
		return rollback() ? ReferenceResult::Rejected : ReferenceResult::RetryRelease;
	}
	ReferenceResult lose()
	{
		fState=State::Lost;
		return ReferenceResult::Lost;
	}
};

} // namespace n150_copy
#endif
