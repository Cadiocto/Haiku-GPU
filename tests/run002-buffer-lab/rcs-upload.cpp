// SPDX-License-Identifier: MIT
#include <initializer_list>
#include "reference-fixture.h"

using namespace n150_copy;
using namespace reference_test;
using UploadStatus=ReferenceResult;

struct FakeDraw {
	unsigned draws=0,waits=0;
	ReferenceWait status=ReferenceWait::Pending;
	bool missing=false;

	static ReferenceWait wait(void* context)
	{
		auto& self=*static_cast<FakeDraw*>(context);
		++self.waits;
		return self.status;
	}
	static ReferenceFence draw(void* context,const void* data,size_t size)
	{
		auto& self=*static_cast<FakeDraw*>(context);
		assert(size==bytes && views==1);
		bool snapshot=false;
		for (const auto& area:pool)
			if (area.allocated && area.view>=0 && area.bytes+offset!=data
				&& !memcmp(area.bytes+offset,data,size)) snapshot=true;
		assert(snapshot);
		++self.draws;
		return {self.missing ? nullptr : context,wait};
	}
};

struct NestedControl {
	Lab& lab;
	const ReferenceImage& image;
	RcsReferenceUpload upload{};
	ReferenceTicket ticket{};
	unsigned calls=0;
	bool inside=false;

	static int32_t control(void* cookie,uint32_t op,void* arg,size_t size)
	{
		auto& self=*static_cast<NestedControl*>(cookie);
		assert(!self.inside);
		self.inside=true;
		++self.calls;
		ReferenceTicket other{};
		const auto io=self.lab.transport();
		assert(self.upload.finish(self.ticket)==UploadStatus::Stale);
		assert(!self.upload.rollback());
		assert(self.upload.submit(io,0,offset,self.image,nullptr,nullptr,other)==UploadStatus::Busy);
		const auto result=io.control(io.cookie,op,arg,size);
		self.inside=false;
		return result;
	}
};

int main()
{
	alignas(4096) static uint64_t storage[kRcsVmPages][512];
	DmaPage pages[kRcsVmPages]{};
	for (unsigned i=0;i<kRcsVmPages;++i) pages[i]={storage[i],0x800000+i*4096};
	const ReferenceImage image{pages,3,2,511,79};
	assert(stageRcsProof(pages,image.pat,image.variant,nullptr,0,image.sequence,image.nonce));
	{
		Lab a;
		const auto bo=a.allocate();
		assert(a.write(bo,2)==B_OK);
		NestedControl owner{a,image};
		FakeDraw fake;
		fake.status=ReferenceWait::Signaled;
		const ReferenceLab io{&owner,NestedControl::control};
		assert(owner.upload.submit(io,bo,offset+4,image,FakeDraw::draw,&fake,owner.ticket)
			==UploadStatus::Rejected && owner.calls==2 && !views);
		assert(owner.upload.submit(io,bo,offset,image,FakeDraw::draw,&fake,owner.ticket)
			==UploadStatus::Queued && owner.calls==5 && views==1);
		revokeFault=true;
		assert(owner.upload.finish(owner.ticket)==UploadStatus::RetryRelease
			&& owner.calls==6 && views==1 && fake.waits==1);
		revokeFault=false;
		assert(owner.upload.finish(owner.ticket)==UploadStatus::Complete
			&& owner.calls==7 && !views && fake.waits==1);
		assert(owner.upload.finish(owner.ticket)==UploadStatus::Stale && a.drop(bo)==B_OK);
	}
	{
		Lab a,b;
		const auto bo=a.allocate();
		FakeDraw fake;
		RcsReferenceUpload upload;
		ReferenceTicket ticket{};
		const auto queue=[&](Lab& owner,uint32_t at=offset) {
			return upload.submit(owner.transport(),bo,at,image,FakeDraw::draw,&fake,ticket);
		};
		assert(a.write(bo,2)==B_OK);
		assert(queue(b)==UploadStatus::Rejected);
		assert(queue(a,offset+4)==UploadStatus::Rejected && queue(a,UINT32_MAX-3)==UploadStatus::Rejected);
		assert(queue(a,offset-1)==UploadStatus::Rejected && !views);
		for (unsigned index:{3u,7u,kRcsBatchPage,kRcsTargetPage,kRcsReceiptPage}) {
			auto& word=pages[index].cpu[index==3 ? 3 : 511];
			word^=2;
			assert(queue(a)==UploadStatus::Rejected && !views);
			word^=2;
		}
		// Fail each MAP, PUBLISH and VERTEX transfer in turn. PUBLISH copyout
		// burns a serial, but its failed output is never used as a lease.
		for (unsigned fault=1;fault<=6;++fault) {
			copyFault=fault;
			assert(queue(a)==UploadStatus::Rejected && !views && a.write(bo,2)==B_OK);
		}
		revokeFault=true;
		assert(queue(a,offset+4)==UploadStatus::RetryRelease && views==1);
		assert(!upload.rollback() && queue(a)==UploadStatus::Busy);
		revokeFault=false;
		assert(upload.rollback() && !views && a.write(bo,3)==B_OK);
		revokeFault=true;
		assert(queue(a)==UploadStatus::RetryRelease && views==1 && a.write(bo,2)==B_BUSY);
		assert(queue(a)==UploadStatus::Busy && !upload.rollback() && !fake.draws);
		revokeFault=false;
		assert(upload.rollback() && !views && a.write(bo,2)==B_OK);
		// Five invalid images, a failed publish copyout and an incorrect
		// vertex set plus two snapshot faults consumed nine serials.
		assert(queue(a)==UploadStatus::Queued && ticket.handle==bo && ticket.serial==10);
		const auto first=ticket;
		const auto reusedView=nextView-1;
		assert(queue(a)==UploadStatus::Busy && !upload.rollback() && fake.draws==1);
		assert(upload.finish({bo+1,ticket.serial})==UploadStatus::Stale && !fake.waits);
		assert(upload.finish(ticket)==UploadStatus::Pending && fake.waits==1 && views==1);
		assert(a.write(bo,1)==B_BUSY && a.drop(bo)==B_BUSY);
		fake.status=ReferenceWait::Signaled;
		revokeFault=true;
		assert(upload.finish(ticket)==UploadStatus::RetryRelease && fake.waits==2 && views==1);
		assert(!upload.rollback() && a.write(bo,1)==B_BUSY && a.drop(bo)==B_BUSY);
		revokeFault=false;
		assert(upload.finish(ticket)==UploadStatus::Complete && fake.waits==2 && !views);
		assert(upload.finish(ticket)==UploadStatus::Stale && a.write(bo,2)==B_OK);
		nextView=reusedView;
		assert(queue(a)==UploadStatus::Queued && ticket.serial>first.serial);
		assert(nextView==reusedView+1);
		assert(upload.finish(first)==UploadStatus::Stale && fake.waits==2 && views==1);
		assert(upload.finish(ticket)==UploadStatus::Complete && fake.waits==3);
		assert(a.drop(bo)==B_OK && !views && !active);
	}
	// The fake reader has ceased before last close. Lost jobs have no
	// ordinary retry or manual rollback, even if a later wait would succeed.
	for (bool missing:{false,true}) {
		Lab lab;
		const auto bo=lab.allocate();
		assert(lab.write(bo,2)==B_OK);
		FakeDraw fake;
		fake.missing=missing;
		fake.status=ReferenceWait::Failed;
		RcsReferenceUpload upload;
		ReferenceTicket ticket{};
		const auto result=upload.submit(lab.transport(),bo,offset,image,FakeDraw::draw,&fake,ticket);
		assert(result==(missing ? UploadStatus::Lost : UploadStatus::Queued));
		assert(upload.finish(ticket)==UploadStatus::Lost);
		fake.status=ReferenceWait::Signaled;
		assert(upload.finish(ticket)==UploadStatus::Lost && !upload.rollback());
		assert(fake.waits==unsigned(!missing) && lab.write(bo,3)==B_BUSY && lab.drop(bo)==B_BUSY);
	}
	assert(!views && !active);
	puts("PASS BufferLab / RCS host upload, 5 image mutations, cross-open and bounds, "
		"6 transfer faults, pending, stale, revoke retry, lost fences, 7 nested controls");
}
