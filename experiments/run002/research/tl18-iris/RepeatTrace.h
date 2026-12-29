// SPDX-License-Identifier: MIT
#ifndef RENKU_TL18_IRIS_REPEAT_TRACE_H
#define RENKU_TL18_IRIS_REPEAT_TRACE_H

#include "NativeRcsIrisVm.h"
#include "rcs/RcsContext.h"
#include <cstring>

namespace n150_copy {
// Offline trace check for the no-op producer. There is deliberately no
// method returning a context, a retirement or a permission to execute.
// The shader and fence have not run, so every input has the original
// SSBO and zero fine fence. A live queue would have different semantics.
class IrisRepeatTrace {
	using Pair=rcs_file::Pair;
	using Binding=rcs_file::Binding;
public:
	bool begin(const NativeRcsIrisVm& vm,const RcsIrisContext& cold,
		const rcs_file::Ticket& ticket,const RcsIrisStep& render,
		RcsIrisProgram reference,Pair first,Pair second)
	{
		const auto* job=vm.image();
		RcsIrisStep initial{};
		if (fNext || !job || job->sequence!=2 || job->bytes!=768 || job->count!=9
			|| !first.id || !second.id || first.id==second.id || first.flags!=2 || second.flags!=2
			|| !cold.intact(vm,ticket) || !cold.controlStep(vm,ticket,render,reference,initial))
			return false;
		const auto* b=job->objects;
		const auto& r=initial.state;
		if (b[0].bytes!=131072 || b[1].handle!=initial.scratchBo || b[2].gpuVa!=r.pool
			|| b[3].handle!=initial.targetBo || b[4].gpuVa+64!=r.surface
			|| b[5].handle!=initial.programBo || b[6].gpuVa+64!=r.curbe || r.idd!=r.curbe+64
			|| b[6].bytes!=65536 || b[7].handle!=initial.auxBo || b[8].handle!=initial.fineBo
			|| initial.scratch!=b[1].gpuVa+128) return false;
		// Copy only the referenced ranges. Never retain pointers into a
		// snapshot after cancel, even when the pool uses the same address.
		if (!save(vm,r.curbe,fParams) || !save(vm,r.idd,fDescriptor)
			|| !save(vm,r.table,fTable) || !save(vm,r.surface,fSurface)) return false;
		memcpy(fScratch,b[1].storage,sizeof(fScratch));
		memcpy(fWords,b[3].storage,sizeof(fWords));
		for (unsigned i=0;i<9;++i) {
			fObjects[i]=b[i];
			fObjects[i].storage=nullptr;
		}
		fVm=&vm;
		fReference=reference.bytes;
		fBatches[1]=b[0].handle;
		fAddresses[1]=b[0].gpuVa;
		fRevision=vm.revision();
		fInitial=initial;
		fSignals[0]=first.id;
		fSignals[1]=second.id;
		fNext=2;
		return true;
	}

	bool observe(const NativeRcsIrisVm& vm,RcsIrisProgram reference,
		const Pair& signal,const Pair& wait)
	{
		const auto* job=vm.image();
		if (!fNext || fNext>4 || fVm!=&vm || !job || vm.revision()<=fRevision
			|| vm.root()!=fInitial.root || !vm.intact() || job->count!=9
			|| job->slot!=1 || job->sequence!=fNext+1 || job->generation!=fInitial.generation
			|| job->context!=fInitial.context || job->vm!=fInitial.vm || job->bytes!=184
			|| signal.flags!=2 || !signal.id || wait.flags!=1 || wait.id!=fSignals[fNext-1])
			return false;
		const auto* b=job->objects;
		if (b[0].bytes!=131072 || b[0].writable) return false;
		for (unsigned i=0;i<fNext;++i)
			if (signal.id==fSignals[i]) return false;
		for (unsigned i=1;i<fNext;++i)
			if (b[0].handle==fBatches[i] || b[0].gpuVa==fAddresses[i]) return false;
		// A fresh batch BO, followed by the same eight data objects in
		// Mesa's repeat ordering. Check each identity as well as the VA.
		constexpr unsigned order[]={0,1,2,5,6,3,4,7,8};
		for (unsigned i=1;i<9;++i) {
			const auto& prev=fObjects[order[i]];
			if (b[i].handle!=prev.handle || b[i].gpuVa!=prev.gpuVa || b[i].bytes!=prev.bytes
				|| b[i].writable!=prev.writable) return false;
		}
		const auto& r=fInitial.state;
		const uint64_t curbe=r.idd+64*(fNext-1);
		if (!packets(vm,b[0],curbe) || !same(vm,curbe,fParams)
			|| !same(vm,r.idd,fDescriptor) || !same(vm,r.table,fTable)
			|| !same(vm,r.surface,fSurface) || reference.size!=65536
			|| reference.bytes!=fReference || !vm.independent(reference.bytes,reference.size)
			|| memcmp(reference.bytes,b[3].storage,reference.size)
			|| memcmp(fScratch,b[1].storage,sizeof(fScratch))
			|| memcmp(fWords,b[5].storage,sizeof(fWords))
			|| *static_cast<const uint64_t*>(b[8].storage)) return false;
		const auto* aux=static_cast<const uint64_t*>(b[7].storage);
		for (unsigned i=0;i<b[7].bytes/8;++i) if (aux[i]) return false;
		fBatches[fNext]=b[0].handle;
		fAddresses[fNext]=b[0].gpuVa;
		fSignals[fNext++]=signal.id;
		fRevision=vm.revision();
		return true;
	}

	bool complete() const { return fNext==5; }

private:
	template<class T> static bool save(const NativeRcsIrisVm& vm,uint64_t va,T& data) {
		const auto* src=vm.input(va,sizeof(data));
		if (!src) return false;
		memcpy(&data,src,sizeof(data));
		return true;
	}
	template<class T> static bool same(const NativeRcsIrisVm& vm,uint64_t va,const T& data) {
		const auto* src=vm.input(va,sizeof(data));
		return src && !memcmp(&data,src,sizeof(data));
	}
	bool packets(const NativeRcsIrisVm& vm,const Binding& b,uint64_t curbe) const {
		const auto fine=fInitial.fine;
		const uint32_t expected[]={
			0x70010002,0,64,uint32_t(curbe),
			0x7105000d,0,0,0,0,0,0,1,0,0,1,0,1,1,0xffffffff,
			0x70040000,0,
			0x7a000004,0x100020,0,0,0,0,
			0x7a000004,0x100202,0,0,0,0,
			0x7a000004,0x100020,0,0,0,0,
			0x7a000004,0x104000,uint32_t(fine),uint32_t(fine>>32),fNext,0,
			0x05000000};
		static_assert(sizeof(expected)==184);
		return same(vm,b.gpuVa,expected);
	}
	const NativeRcsIrisVm* fVm=nullptr;
	const uint8_t* fReference=nullptr;
	uint64_t fRevision=0,fAddresses[5]{};
	uint32_t fBatches[5]{};
	RcsIrisStep fInitial{};
	Binding fObjects[9]{};
	uint32_t fSignals[5]{},fNext=0;
	uint32_t fParams[16]{},fDescriptor[8]{},fTable=0,fSurface[16]{};
	uint32_t fScratch[34]{},fWords[3072]{};
};
}
#endif
