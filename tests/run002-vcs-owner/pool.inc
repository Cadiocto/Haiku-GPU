// SPDX-License-Identifier: MIT
// A single merged VT-d image. The queue writes only isolated UC-model
// registers. Inspect the real PPGTT, LRCA, retirement and release paths.
namespace pool {
constexpr unsigned count=20;
bool enabled=false;
const void* changed=nullptr;
bool split=false,shortRun=false;
unsigned queries=0,leaves=0,breaks=0;
uint64_t nextRoot=0;
unsigned published=0;

// Walk the actual detached image built by NativeVtdImage::prepare.
// Device addresses are resolved through the one IGD context in bus 0.
void checkVtd(const AvcMemory& allocation,VtdAw aw)
{
	const auto& v=areas[L::Count+1];
	physical_entry first{};
	assert(get_memory_map(v.cpu,4096,&first,1)==B_OK);
	auto page=[&](uint64_t entry) {
		const auto at=(entry&~UINT64_C(4095))-first.address;
		assert((entry&1) && at<v.bytes);
		return reinterpret_cast<const uint64_t*>(v.cpu+at);
	};
	const auto* root=reinterpret_cast<const uint64_t*>(v.cpu+v.bytes-8192);
	const auto* context=page(root[0]);
	auto* pdp=page(context[32]);
	if (aw==VtdAw::Four) pdp=page(pdp[0]);
	const auto leaf=[&](uint64_t iova) {
		const auto* pd=page(pdp[iova>>30]);
		return page(pd[(iova>>21)&511])[(iova>>12)&511];
	};
	for (unsigned id:{L::Tables,L::Output}) {
		const auto& a=allocation.object[id];
		for (unsigned off=0;off<a.bytes;off+=4096) {
			physical_entry info{};
			assert(get_memory_map(a.cpu+off,4096,&info,1)==B_OK);
			assert(leaf(a.iova+off)==info.address+(id==L::Tables ? 1:3));
		}
		assert(!leaf(a.iova-4096) && !leaf(a.iova+a.bytes));
	}
}

// A queue which cannot prove renewal never gets another LOAD.
// Every preceding command must have been evicted before this callback.
bool renew(void*,uint64_t e,uint64_t root,uint64_t serial)
{
	assert(e==epoch && root==nextRoot && serial==published+1);
	assert(!model.pinned && !model.attached && model.enters==model.leaves);
	if (published) assert(model.unbinds==1 && model.stopped && model.signaled);
	if (serial==4) return false;
	const auto now=model.now;
	model={};
	model.now=now;
	model.expectedRoot=root;
	model.expectedId=++published;
	model.expectedSerial=serial;
	return true;
}

void exercise(uint64_t tableIova,uint64_t outputIova)
{
	auto& api=gN150VideoEngine;
	assert(api.info.ops(B_MODULE_INIT)==B_OK);
	NativeVcsQueue queue;
	NativeVcsDesktop desktop;
	auto lease=queue.prepare(storage,platform());
	assert(lease.cookie && !lease.readyForRoot);
	lease.readyForRoot=renew;
	assert(desktop.attach(storage,lease)==B_OK && references==1);
	using P=AvcIdrProbe;
	using Q=AvcIdrQueue;
	L layout{};
	assert(layout.configure(P::width,P::height));
	Q::Binding binding{7ull<<32,(7ull<<32)|1,0,P::width,P::height,count,{}};
	for (unsigned i=0;i<count;++i) binding.targets[i]=27+i;
	assert(api.bind(epoch,binding)==B_OK && !storage.releasable());
	const unsigned order[]={count-1,0,count-1,0};
	const auto tableBytes=layout.bo[L::Tables].bytes;
	const auto outputBytes=layout.bo[L::Output].bytes;
	for (unsigned seq=1;seq<=4;++seq) {
		const auto slot=order[seq-1];
		const auto id=binding.targets[slot];
		const VideoTag tag{binding.owner,binding.context,seq,id};
		P probe;
		memcpy(probe.picture,&id,sizeof(id));
		uint8_t bits[sizeof(P::nal)]{};
		Q job(binding,bits,sizeof(bits));
		renku_vld_control q{};
		auto& x=q.in;
		x.abi=RENKU_VLD_ABI; x.size=sizeof(q); x.op=RENKU_VLD_SUBMIT;
		x.owner=tag.owner; x.context=tag.context; x.sequence=tag.sequence;
		x.target=id; x.profile=RENKU_AVC_HIGH; x.count=4; x.address=uintptr_t(probe.parts);
		for (const auto& part:probe.parts) x.bytes+=part.bytes;
		assert(job.stage(q,[](void* dst,uint64_t src,size_t size) {
			memcpy(dst,reinterpret_cast<void*>(src),size);
			return true;
		})==Q::Result::Staged);
		AvcMfx commands{};
		assert(commands.encode(job));
		nextRoot=tableIova+slot*tableBytes;
		const auto rc=api.submit(epoch,*job.front(),commands,bits);
		if (seq==4) {
			assert(rc==B_NOT_ALLOWED && published==3 && !model.attached);
			break;
		}
		assert(rc==B_OK && model.issued && model.attached && !model.unbinds);
		assert(desktop.detach()==B_BUSY && storage.discard()==B_BUSY);
		VideoCompletion result{};
		assert(api.wait(epoch,tag,0,result)==B_OK && result.result==RENKU_VLD_PENDING);
		assert(model.attached && !model.stopped);
		// Independent walk of the root named in the published LRCA.
		const auto* cpu=areas[L::Tables].cpu+slot*tableBytes;
		auto table=[&](uint64_t link) {
			assert((link&4095)==3 && link>nextRoot && link-nextRoot<tableBytes);
			return reinterpret_cast<const uint64_t*>(cpu+((link-nextRoot)&~UINT64_C(4095)));
		};
		const auto* pd=table(table(reinterpret_cast<const uint64_t*>(cpu)[0])[0]);
		const auto leaf=[&](unsigned va) { return table(pd[va>>21])[(va>>12)&511]; };
		const auto va=layout.bo[L::Output].va;
		for (unsigned off=0;off<outputBytes;off+=4096)
			assert(leaf(va+off)==outputIova+slot*outputBytes+off+3);
		assert(leaf(va-4096)==nextRoot+6*4096+1 && leaf(va+outputBytes)==leaf(va-4096));
		auto* dst=areas[L::Output].cpu+slot*outputBytes;
		assert(!dst[0] && !dst[outputBytes-1]);
		dst[0]=dst[outputBytes-1]=seq; // CPU sentinel, no device execution
		assert(api.wait(epoch,tag,250000000,result)==B_OK && result.result==RENKU_VLD_VISIBLE);
		assert(!model.attached && model.unbinds==1 && storage.stamped(epoch,seq));
		VideoView frame{};
		assert(api.view(epoch,tag,frame)==B_OK && frame.base==dst && frame.bytes==outputBytes);
		if (seq>1) {
			const auto* prior=areas[L::Output].cpu+order[seq-2]*outputBytes;
			assert(prior[0]==seq-1 && prior[outputBytes-1]==seq-1);
		}
		binding.previous=seq;
	}
	assert(api.unbind(epoch,binding.owner,binding.context)==B_OK && storage.releasable());
	assert(desktop.detach()==B_OK && !references && api.info.ops(B_MODULE_UNINIT)==B_OK);
	for (unsigned i=0;i<count*outputBytes;++i) assert(!areas[L::Output].cpu[i]);
	for (unsigned i=0;i<count*tableBytes;++i) assert(!areas[L::Tables].cpu[i]);
}

void test(VtdAw aw,bool cold=false)
{
	enabled=true;
	split=aw==VtdAw::Four;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	start=maps;
	const NativeVcsBacking::Pool rejected[]={{1920,1088,0},{1920,1088,65},{1920,1080,20},
		{3840,2160,64}};
	for (const auto& budget:rejected) {
		NativeVcsBacking denied;
		assert(denied.extend(d,maps,0,budget)!=B_OK && !n && !memcmp(&start,&maps,sizeof(maps)));
	}
	assert(storage.extend(d,maps,0,{1920,1088,count})==B_OK && storage.hasPool());
	assert(n==L::Count+1 && storage.extend(d,maps,0)==B_BUSY);
	const auto saved=maps;
	NativeVtdImage vtd;
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
	active=true;
	evicted=true;
	L one{},full{};
	assert(one.configure(3840,2160) && full.configure(1920,1088));
	AvcMemory image{};
	assert(storage.borrowPool(epoch,one,2,image)==B_NOT_SUPPORTED);
	assert(storage.borrowPool(epoch,full,count+1,image)==B_NOT_SUPPORTED);
	assert(storage.borrow(epoch,one,image)==B_OK && image.valid(one));
	assert(storage.giveBack(epoch,retired)==B_OK);
	for (unsigned id:{L::Tables,L::Output}) {
		changed=areas[id].cpu+full.bo[id].bytes*count-4096;
		assert(storage.borrowPool(epoch,full,count,image)==B_BAD_DATA && storage.releasable());
	}
	changed=nullptr;
	shortRun=true;
	assert(storage.borrowPool(epoch,full,count,image)==B_BAD_DATA && storage.releasable());
	shortRun=false;
	changed=areas[L::Output].cpu+63*4096;
	const auto priorBreaks=breaks;
	assert(storage.borrowPool(epoch,full,count,image)==B_BAD_DATA && storage.releasable());
	assert(breaks==priorBreaks+1);
	changed=nullptr;
	queries=leaves=0;
	assert(storage.borrowPool(epoch,full,count,image)==B_OK);
	unsigned pages=0;
	for (const auto& a:image.object) pages+=a.bytes/4096;
	assert(pages==leaves && queries && queries*64<leaves);
	printf("PASS VCS VM recheck split=%u leaves=%u queries=%u interior-change=refused short=refused VCS=NOT_RUN\n",
		unsigned(split),leaves,queries);
	checkVtd(image,aw);
	const auto first=image.object[L::Tables].iova;
	const auto stride=full.bo[L::Tables].bytes;
	const auto last=first+(count-1)*stride;
	VcsGlobals g{};
	assert(!storage.globals(epoch,first+4096,0x2000000,g));
	assert(!storage.globals(epoch,first+count*stride,0x2000000,g));
	assert(!storage.globals(epoch+1,last,0x2000000,g));
	assert(storage.globals(epoch,last,0x2000000,g));
	for (unsigned id:{L::Tables,L::Output}) {
		changed=areas[id].cpu+full.bo[id].bytes*count-4096;
		assert(!storage.globals(epoch,last,0x2000000,g));
		assert(storage.globals(epoch,first,0x2000000,g));
	}
	changed=nullptr;
	assert(storage.giveBack(epoch,retired)==B_OK && !storage.acceptsRoot(epoch,first));
	assert(storage.borrowPool(epoch,full,2,image)==B_OK && !storage.acceptsRoot(epoch,last));
	assert(storage.giveBack(epoch,retired)==B_OK);
	if (cold) {
		// Preallocating more RAM alone must never grant a reusable queue.
		auto& api=gN150VideoEngine;
		assert(api.info.ops(B_MODULE_INIT)==B_OK);
		NativeVcsQueue queue;
		NativeVcsDesktop desktop;
		const auto lease=queue.prepare(storage,platform());
		assert(!lease.readyForRoot && desktop.attach(storage,lease)==B_OK);
		AvcIdrQueue::Binding binding{7ull<<32,(7ull<<32)|1,0,144,48,2,{22,23}};
		assert(api.bind(epoch,binding)==B_NOT_SUPPORTED && storage.releasable());
		binding.count=1;
		assert(api.bind(epoch,binding)==B_OK && !storage.releasable());
		assert(api.unbind(epoch,binding.owner,binding.context)==B_OK);
		assert(desktop.detach()==B_OK && !references && api.info.ops(B_MODULE_UNINIT)==B_OK);
	} else exercise(first,image.object[L::Output].iova);
	assert(!memcmp(&saved,&maps,sizeof(maps)) && n==L::Count+2 && storage.discard()==B_BUSY);
	active=false;
	assert(vtd.discard()==B_OK);
	dropped=true;
	assert(storage.discard()==B_OK);
	for (const auto& m:areas) assert(!m.cpu);
	if (cold) puts("PASS pre-seal VCS pool with single-shot queue, extra targets denied, VCS=NOT_RUN");
	else printf("PASS pre-seal VCS pool walk=%u targets=20 capacity=1920x1088 roots=19/0/19 STOP=3 denied=1 UC=model VCS=NOT_RUN\n",
		aw==VtdAw::Three ? 3:4);
}
}
