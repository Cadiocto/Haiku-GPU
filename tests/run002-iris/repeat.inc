// SPDX-License-Identifier: MIT
// CPU trace from the no-op producer. Source for repeat-layout.txt is the
// XREQ, XFENCE and XBO subset of client-repeat-1.txt in run 52554561756.
// repeat-words.txt contains each DRAW_INST followed by its REPEAT_FIELDS
// from repeat-layout-1.txt, in byte-offset order for submissions 2..4.
#include "research/tl18-iris/RepeatTrace.h"

namespace {
namespace trace {
IrisRepeatTrace replay;
NativeRcsIrisVm snapshot;
const bool captured=getenv("N150_IRIS_REPEAT_INPUTS")!=nullptr;

void layout(FILE* plan,unsigned index,Job& job,Binding* bos,Pair* fences) {
	unsigned count=0;
	unsigned long long flags=0;
	assert(fscanf(plan," XREQ %u %u %u %llx %u %u",&job.context,&job.start,
		&job.bytes,&flags,&job.count,&count)==6);
	assert(job.context==1 && !job.start && job.bytes==(index>1?184u:index?768u:448u)
		&& flags==0xc1800+job.slot && job.count==(index?9u:4u) && count==(index>1?2u:1u));
	for (unsigned i=0;i<count;++i)
		assert(fscanf(plan," XFENCE %u %u",&fences[i].id,&fences[i].flags)==2);
	for (unsigned i=0;i<job.count;++i) {
		auto& b=bos[i];
		unsigned at=0,relocs=0,ptr=0,align=0,ext=0;
		unsigned long long va=0;
		assert(fscanf(plan," XBO %u %u %u %llx %llx %u %u %u %u",&at,&b.handle,&b.bytes,
			&va,&flags,&relocs,&ptr,&align,&ext)==9 && at==i && !relocs && !ptr && !align && !ext);
		// In this fixed trace storage is assigned by the original GEM name,
		// not by XBO position. Each submission takes a fresh private copy.
		constexpr unsigned offsets[]={0,33,0,32,0,546,678,545,0,545,0,0,0,694,674,710,0,0,0,0};
		constexpr unsigned pagesById[]={0,512,0,1,0,128,16,1,32,1,32,0,0,16,4,16,0,32,32,32};
		assert(b.handle<20 && b.bytes && b.bytes==pagesById[b.handle]*4096);
		b.gpuVa=va;
		b.storage=file[offsets[b.handle]];
		b.writable=(flags&4)!=0;
		assert(flags==(b.handle==3?0xdcu:(b.handle==7 || b.handle==9 || b.handle==14)?0x5cu:0xd8u));
		if (captured) {
			char name[16];
			assert(snprintf(name,sizeof(name),"repeat/%u%u",index,i)==9);
			cpuResources.read(name,const_cast<void*>(b.storage),b.bytes);
		}
	}
}

void checkChanges(const Job& j,RcsIrisProgram reference,Pair signal,Pair wait) {
	const auto rejected=[&](Pair out,Pair in){ return !replay.observe(snapshot,reference,out,in); };
	assert(rejected(wait,signal) && rejected({0,2},wait)
		&& rejected({wait.id,2},wait) && rejected({2,2},wait)
		&& rejected(signal,{wait.id+1,1}) && rejected(signal,{wait.id,2}));
	const auto* b=j.objects;
	auto* words=static_cast<uint32_t*>(const_cast<void*>(b[0].storage));
	for (unsigned i=0;i<46;++i) {
		words[i]^=1;
		assert(rejected(signal,wait));
		words[i]^=1;
	}
	const unsigned offset=words[3]&65535;
	assert(offset>=192 && offset<=320);
	const unsigned fields[][2]={{1,128},{2,256},{3,65535},{4,128},{4,offset},{4,offset+63},
		{5,0},{5,1535*4},{5,3*4096-1},{6,64},{7,2097151},{8,0},{8,7}};
	for (const auto& field:fields) {
		auto* byte=static_cast<uint8_t*>(const_cast<void*>(b[field[0]].storage))+field[1];
		*byte^=1;
		assert(rejected(signal,wait));
		*byte^=1;
	}
}

void run(unsigned serial=0) {
	if (captured) {
		assert(cpuResources.dir);
		cpuResources.init();
	}
	const RcsIrisProgram reference{cpuResources.reference,sizeof(cpuResources.reference)};
	auto* plan=fopen("tests/run002-iris/repeat-layout.txt","r");
	auto* commands=fopen("tests/run002-iris/repeat-words.txt","r");
	assert(plan && commands);
	memset(file,0,sizeof(file));
	identifier(file[32]);
	RcsIrisStep render{};
	Pair first{};
	for (unsigned i=0;i<5;++i) {
		Binding bos[9]{};
		Pair sync[2]{};
		Job job{42,i+1,0,1,0,0,0,bos,unsigned(i!=0)};
		layout(plan,i,job,bos,sync);
		auto* batch=reinterpret_cast<uint32_t*>(file[0]);
		if (!captured) {
			memset(file[0],0,131072);
			if (i<2) frame(batch,job.slot,job.bytes,bos);
			if (i==1) {
				auto* ssbo=reinterpret_cast<uint32_t*>(file[674]);
				for (unsigned j=0;j<3072;++j) ssbo[j]=j;
				memcpy(file[694],reference.bytes,reference.size);
			}
		}
		if (i>=2) {
			uint32_t expected[46]{};
			unsigned index=0;
			assert(fscanf(commands,"%u",&index)==1 && index==i);
			for (auto& word:expected) assert(fscanf(commands,"%x",&word)==1);
			if (!captured) {
				memcpy(batch,expected,sizeof(expected));
				memcpy(file[710]+8*(i+1),file[710]+8,64);
			}
			assert(!memcmp(batch,expected,sizeof(expected)));
		}
		if (serial) {
			job.generation=serial;
			ctl::issue(job,5*(serial-20)+i+1,true);
			continue;
		}
		assert(snapshot.snapshot(job,pool));
		const Ticket ticket{42,i+1,91+i};
		RcsIrisContext cold;
		if (i<2) {
			assert(cold.stage(profile,ring,ctx,pages,snapshot,ticket));
			if (!i) {
				first=sync[0];
				assert(cold.controlStep(snapshot,ticket,{},{},render));
			} else assert(replay.begin(snapshot,cold,ticket,render,reference,first,sync[0]));
		} else {
			assert(!cold.stage(profile,ring,ctx,pages,snapshot,ticket));
			checkChanges(*snapshot.image(),reference,sync[0],sync[1]);
			assert(replay.observe(snapshot,reference,sync[0],sync[1])
				&& !replay.observe(snapshot,reference,sync[0],sync[1]));
		}
		assert(replay.complete()==(i==4) && snapshot.cancel());
	}
	char extra=0;
	assert(fscanf(plan," %c",&extra)==EOF && fscanf(commands," %c",&extra)==EOF);
	assert(!ferror(plan) && !ferror(commands) && !fclose(plan) && !fclose(commands));
}

void checkChain() {
	win::client=win::use=true;
	old.count=1;
	old.pages[0].physical=0x1000000;
	assert(preserveIdentity(plan,{0xe00000,4096}));
	assert(win::globals.reserve(epoch,win::dma,{exclusions,exclusions})==B_OK);
	assert(owner.reserve(domain,plan,128,1024,128,3)==B_OK && opened==3);
	attached=true;
	cpuResources.init();
	for (unsigned serial=20;serial<=21;++serial) {
		ctl::openClient(serial,{cpuResources.reference,sizeof(cpuResources.reference)});
		run(serial);
		ctl::closeClient(5);
		for (unsigned i=0;i<3;++i)
			for (unsigned j=0;j<nPages[i]*512;++j) assert(!banks[i][j]);
	}
	attached=false;
	assert(win::sets==324 && win::globals.discard()==B_OK && !win::allocated);
	assert(owner.discard()==B_OK && closed==3);
}
}
}
