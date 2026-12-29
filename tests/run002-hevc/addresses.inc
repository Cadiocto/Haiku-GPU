// SPDX-License-Identifier: MIT
// Compare all 150 words with the 24.4.4 Gen12 typed constructors and
// walk the table tree without using the driver's index arithmetic.
#include "HevcPrivateVm.h"
namespace addresses {
using A=n150_media::HevcAddresses;
using VM=n150_media::HevcPrivateVm;
using F=Queue::Frame;
static unsigned frames,drifts;
alignas(4096) static uint64_t tables[134*512];

static void intel(const F& f)
{
	const auto& a=f.addresses;
	const auto* b=a.spans;
	G12::HCP_PIPE_BUF_ADDR_STATE_CMD cmd;
	G12::HCP_IND_OBJ_BASE_ADDR_STATE_CMD stream;
	const auto mocs=[](auto& field) { field.DW0.BaseAddressIndexToMemoryObjectControlStateMocsTables=3; };
	const auto bind=[](auto& field,unsigned va) { field.DW0_1.Graphicsaddress476=va>>6; };
	cmd.DecodedPicture.DW0_1.Graphicsaddress4712=b[A::Output].va>>12;
	mocs(cmd.DecodedPictureMemoryAddressAttributes);
	bind(cmd.DeblockingFilterLineBuffer,b[A::Deblock].va);
	mocs(cmd.DeblockingFilterLineBufferMemoryAddressAttributes);
	bind(cmd.DeblockingFilterTileLineBuffer,b[A::DeblockLine].va);
	mocs(cmd.DeblockingFilterTileLineBufferMemoryAddressAttributes);
	bind(cmd.DeblockingFilterTileColumnBuffer,b[A::DeblockColumn].va);
	mocs(cmd.DeblockingFilterTileColumnBufferMemoryAddressAttributes);
	bind(cmd.MetadataLineBuffer,b[A::Metadata].va);
	mocs(cmd.MetadataLineBufferMemoryAddressAttributes);
	bind(cmd.MetadataTileLineBuffer,b[A::MetadataLine].va);
	mocs(cmd.MetadataTileLineBufferMemoryAddressAttributes);
	bind(cmd.MetadataTileColumnBuffer,b[A::MetadataColumn].va);
	mocs(cmd.MetadataTileColumnBufferMemoryAddressAttributes);
	bind(cmd.SaoLineBuffer,b[A::Sao].va);
	mocs(cmd.SaoLineBufferMemoryAddressAttributes);
	bind(cmd.SaoTileLineBuffer,b[A::SaoLine].va);
	mocs(cmd.SaoTileLineBufferMemoryAddressAttributes);
	bind(cmd.SaoTileColumnBuffer,b[A::SaoColumn].va);
	mocs(cmd.SaoTileColumnBufferMemoryAddressAttributes);
	bind(cmd.CurrentMotionVectorTemporalBuffer,b[A::Mv].va);
	mocs(cmd.CurrentMotionVectorTemporalBufferMemoryAddressAttributes);
	mocs(cmd.ReferencePictureBaseAddressMemoryAddressAttributes);
	mocs(cmd.CollocatedMotionVectorTemporalBuffer07MemoryAddressAttributes);
	for (unsigned i=0;i<8;++i) {
		const auto pos=i<f.refCount ? i:f.l0;
		bind(cmd.ReferencePictureBaseAddressRefaddr07[i],b[pos ? A::Ref1:A::Ref0].va);
		bind(cmd.CollocatedMotionVectorTemporalBuffer07[i],b[pos ? A::Col1:A::Col0].va);
	}
	const unsigned pages=(f.bytes+4095)/4096;
	assert(b[A::Nal].bytes==(pages+1)*4096 && !b[A::Nal].write);
	stream.HcpIndirectBitstreamObjectBaseAddress.DW0_1.Graphicsaddress4712=b[A::Nal].va>>12;
	stream.HcpIndirectBitstreamObjectAccessUpperBound.DW0_1.Graphicsaddress4712=(b[A::Nal].va>>12)+pages;
	mocs(stream.HcpIndirectBitstreamObjectMemoryAddressAttributes);
	static_assert(sizeof(cmd)==sizeof(a.pipe) && sizeof(stream)==sizeof(a.indirect));
	assert(!memcmp(&cmd,a.pipe,sizeof(cmd)) && !memcmp(&stream,a.indirect,sizeof(stream)));
}

static VM::Image test(const Queue& q,const Queue::Binding& binding)
{
	const auto& f=*q.front();
	const auto& a=f.addresses;
	intel(f);
	VM::Image img{};
	img.cpu=&tables[0];
	img.root=UINT64_C(0x7000000000);
	img.tables=a.tables;
	img.pat=3;
	img.ticket=f.ticket;
	unsigned refs[2]={A::none,A::none};
	for (unsigned i=0;i<a.count;++i) {
		const auto& span=a.spans[i];
		const bool ref=i>=A::Ref0;
		const unsigned index=ref ? (i-A::Ref0)/2:2;
		const auto target=index<f.refCount ? f.references[index]
			:i==A::Output || i==A::Mv ? f.ticket.output:Queue::Surface{};
		unsigned slot=A::none;
		if (target.target) {
			for (unsigned k=0;k<binding.count;++k) if (binding.targets[k]==target.target) slot=k;
			assert(slot!=A::none);
		}
		if (ref) refs[index]=slot;
		assert(span.slot==slot && span.bytes && span.bytes%4096==0);
		const auto writable=i==A::Stamp || (i>=A::Deblock && i<=A::Mv);
		assert(span.write==writable);
		if (i>=A::Output) {
			const auto size=i%2 ? f.storage.mvBytes:f.storage.surfaceBytes;
			assert(span.bytes==4096*((size+4095)/4096));
		}
		// The same pool slot has identical backing regardless of whether
		// this request selects it as a source or destination.
		const auto id=slot==A::none ? i:32+2*slot+i%2;
		img.memory[i]={UINT64_C(0x100000000)+UINT64_C(0x4000000)*id,span.bytes,slot,writable,target};
	}
	assert(VM::image(q,img,false) && VM::image(q,img,true));
	auto page=[&](uint64_t entry) {
		assert((entry&4095)==3 && entry>=img.root && entry<img.root+4096*img.tables);
		return tables+512*((entry-img.root)>>12);
	};
	const auto entry=[&](uint64_t va) -> uint64_t& {
		const auto pdp=page(tables[(va>>39)&511]);
		const auto pd=page(pdp[(va>>30)&511]);
		const auto pt=page(pd[(va>>21)&511]);
		return pt[(va>>12)&511];
	};
	const auto scratch=img.root+6*4096+0x19;
	assert(entry(0)==scratch && entry(0x40000000)==scratch);
	for (unsigned i=0;i<a.count;++i) {
		const auto& s=a.spans[i];
		assert(entry(s.va-4096)==scratch && entry(s.va+s.bytes)==scratch);
		for (unsigned off=0;off<s.bytes;off+=4096)
			assert(entry(s.va+off)==img.memory[i].iova+off+(s.write ? 0x1b:0x19));
		auto& pte=entry(s.va+s.bytes-4096);
		pte^=2;
		assert(!VM::image(q,img,true));
		pte^=2;
		++drifts;
	}
	const auto reject=[&](auto& field,auto bit) {
		const auto before=field;
		field=before^bit;
		tables[0]^=1;
		assert(!VM::image(q,img,false) && !(tables[0]&1));
		tables[0]^=1;
		field=before;
		++drifts;
	};
	reject(img.ticket.owner,1);
	reject(img.ticket.context,1);
	reject(img.ticket.generation,1);
	reject(img.ticket.output.sequence,1);
	reject(img.tables,1);
	reject(img.pat,4);
	reject(img.root,1);
	reject(img.memory[A::Nal].bytes,4096);
	reject(img.memory[A::Ref0].write,1);
	reject(img.memory[A::Col0].slot,1);
	reject(img.memory[A::Mv].iova,UINT64_C(1)<<39);
	reject(img.memory[A::Ref0].iova,img.memory[A::Ref0].iova^img.memory[A::Output].iova);
	reject(img.memory[A::Output].iova,img.memory[A::Output].iova^img.root);
	reject(img.memory[A::Ref0].surface.sequence,1);
	reject(img.memory[A::Col0].surface.poc,1);
	assert(VM::image(q,img,true));
	A bad{};
	assert(!bad.configure(f.storage,0,0,refs,f.refCount,f.l0));
	assert(!bad.configure(f.storage,1,0,refs,f.refCount,2));
	refs[0]=0;
	assert(!bad.configure(f.storage,1,0,refs,1,0));
	++frames;
	return img;
}
}
