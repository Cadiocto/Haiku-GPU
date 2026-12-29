// SPDX-License-Identifier: MIT
// FFmpeg VA 1.22 controls reach the real MediaSession and VCS provider.
// Host-only queue and memory. TileY pixels are supplied by libavcodec on
// CPU. The model never reads a video device or decodes via MFX.
#include <vector>
void checkLowDelay(const renku_vld_part*,unsigned,const AvcLayout&,const uint32_t*,bool);

namespace ip {
namespace {
NativeVtdImage vtd;
#ifndef N150_DESKTOP_MEDIA_FILE
NativeVcsPark desktop;
MediaSession* session=nullptr;
#endif
uint64_t root0=0,previous=0;
unsigned slot,source,targets,slices,submitted=0,retiredCount=0,refs=0;
bool inter=false,weighted=false;
L layout{};
AvcMemory memory{};
uint32_t ids[RENKU_VLD_MAX_TARGETS]{};
std::vector<uint8_t> pixels;
FILE* stream=nullptr;

status_t issue(renku_vld_control& q)
{
#ifdef N150_DESKTOP_MEDIA_FILE
	return transport::issue(q);
#else
	return MediaSession::control(session,&gN150RenderService,7,&q,sizeof(q));
#endif
}
void expectSubmission()
{
	const auto serial=submitted+1;
	const auto root=root0+layout.bo[L::Tables].bytes*slot;
	assert(!model.attached && !model.pinned && model.enters==model.leaves);
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	if (submitted) assert(model.stopped && model.unbinds==1 && model.signaled);
	// Preserve every hardware register, including the previous disabled
	// ring. Prepare only the model's counters and expected new input.
	const auto now=model.now;
	model={};
	model.now=now;
	model.expectedRoot=root;
	model.expectedId=serial;
	model.expectedSerial=serial;
	model.breadcrumb=AvcBatch::slices+slices*(inter ? (weighted ? 126:28):18);
}
void start()
{
	pool::enabled=true;
	const auto aw=VtdAw::Four;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	assert(storage.extend(d,maps,0,NativeVcsBacking::desktopPool(true))==B_OK && storage.hasPredictionPool());
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
	active=evicted=true;
	assert(AvcBatch::validBytes((AvcBatch::slices+6+28*AvcBatch::maxPSlices)*4,true));
	assert(!AvcBatch::validBytes((AvcBatch::slices+6+28*(AvcBatch::maxPSlices+1))*4,true));
	assert(!AvcBatch::validBytes((AvcBatch::slices+6+28)*4,false));
	assert(AvcBatch::validBytes((AvcBatch::slices+6+126*32)*4,true,true));
	assert(!AvcBatch::validBytes((AvcBatch::slices+6+126*33)*4,true,true));
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	bootBytes=sizeof(n150_vcs_grant);
	auto lease=cold();
	lease.prediction=true;
#ifdef N150_DESKTOP_MEDIA_FILE
	transport::start(lease,RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP,1920,1088);
#else
	assert(desktop.start(storage,lease)==B_OK && references==1);
#endif
	stream=fopen("ip.nv12","rb");
	assert(stream);
}
void bind(const renku_vld_request& x)
{
	assert(x.count>=2 && x.count<=20 && layout.configure(x.width,x.height,true));
	targets=x.count;
	memcpy(ids,reinterpret_cast<void*>(x.address),targets*4);
	L full{};
	assert(full.configure(1920,1088,true));
	assert(storage.borrowPool(epoch,full,20,memory)==B_OK);
	pool::checkVtd(memory,VtdAw::Four);
	assert(storage.giveBack(epoch,retired)==B_OK);
	assert(storage.borrowPool(epoch,layout,targets,memory)==B_OK);
	root0=memory.object[L::Tables].iova;
	// Test drift only on an unpublished detached tree.
	AvcMemory first=memory;
	for (unsigned id:{L::Tables,L::Mv,L::Output}) first.object[id].bytes=layout.bo[id].bytes;
	assert(first.initialize(layout));
	assert(avcReferenceMap(layout,memory,targets,0,1,false));
	const auto priorRoot=root0+layout.bo[L::Tables].bytes;
	assert(storage.references(epoch,layout,root0,priorRoot));
	const auto ref=layout.referenceVa;
	auto* p=reinterpret_cast<uint64_t*>(first.object[L::Tables].cpu);
	const auto link=1024u+(ref>>21);
	const auto leaf=512u*(6+(ref>>21))+((ref>>12)&511);
	for (unsigned pos:{0u,512u,link,leaf}) {
		p[pos]^=2;
		assert(!storage.references(epoch,layout,root0,priorRoot));
		p[pos]^=2;
	}
	assert(storage.references(epoch,layout,root0,priorRoot));
	assert(storage.giveBack(epoch,retired)==B_OK);
	pixels.resize(x.width*x.height*3/2);
}
void checkMapping()
{
	const auto stride=layout.bo[L::Tables].bytes;
	const auto root=root0+slot*stride;
	const auto* cpu=areas[L::Tables].cpu+slot*stride;
	auto table=[&](uint64_t link) {
		assert((link&4095)==3 && link>root && link-root<stride);
		return reinterpret_cast<const uint64_t*>(cpu+((link-root)&~UINT64_C(4095)));
	};
	const auto* pd=table(table(reinterpret_cast<const uint64_t*>(cpu)[0])[0]);
	const auto leaf=[&](unsigned va) { return table(pd[va>>21])[(va>>12)&511]; };
	const auto scratch=root+6*4096+1;
	const auto ref=inter ? previous:0;
	assert(storage.references(epoch,layout,root,ref));
	assert(!storage.references(epoch,layout,root,root));
	for (unsigned id:{L::Output,L::Mv}) {
		const auto& bo=layout.bo[id];
		const auto va=id==L::Output ? layout.referenceVa:layout.referenceMvVa;
		const auto& a=memory.object[id];
		assert(leaf(va-4096)==scratch && leaf(va+bo.bytes)==scratch);
		for (unsigned off=0;off<bo.bytes;off+=4096) {
			assert(leaf(bo.va+off)==a.iova+slot*bo.bytes+off+3);
			assert(leaf(va+off)==(inter ? a.iova+source*bo.bytes+off+1:scratch));
		}
		if (inter) {
			// A stale pin in the reference must invalidate the new root.
			pool::changed=a.cpu+(source+1)*bo.bytes-4096;
			assert(!storage.references(epoch,layout,root,ref));
			pool::changed=nullptr;
			assert(!storage.references(epoch,layout,root,0));
		}
	}
	previous=root;
}
void fixture()
{
	assert(fread(pixels.data(),1,pixels.size(),stream)==pixels.size());
	const auto& bo=layout.bo[L::Output];
	auto* dst=areas[L::Output].cpu+slot*bo.bytes;
	for (unsigned i=0;i<bo.bytes;++i) assert(!dst[i]);
	const auto bytes=layout.bo[L::Mv].bytes;
	auto* mv=areas[L::Mv].cpu;
	if (inter) assert(mv[source*bytes]==uint8_t(submitted));
	assert(!mv[slot*bytes]);
	mv[slot*bytes]=uint8_t(submitted+1);
	for (unsigned plane=0;plane<2;++plane) {
		const auto rows=layout.height>>plane;
		for (unsigned y=0;y<rows;y+=32) for (unsigned x=0;x<layout.pitch;x+=128)
			for (unsigned col=0;col<128;col+=16)
				for (unsigned row=0;row<32;++row,dst+=16) {
					if (x+col>=layout.width || y+row>=rows) continue;
					const auto line=plane*layout.height+y+row;
					memcpy(dst,pixels.data()+line*layout.width+x+col,16);
				}
	}
	assert(dst==areas[L::Output].cpu+(slot+1)*bo.bytes);
}
void submit(renku_vld_control& q)
{
	const auto& x=q.in;
	assert(x.sequence==submitted+1 && submitted==retiredCount);
	auto* part=reinterpret_cast<renku_vld_part*>(x.address);
	inter=reinterpret_cast<uint8_t*>(part[2].address)[16]==0;
	slices=x.count/2-1;
	weighted=(reinterpret_cast<uint8_t*>(part[0].address)[632]&2)!=0;
	source=slot;
	for (slot=0;slot<targets && ids[slot]!=x.target;++slot) {}
	assert(slot<targets && (!inter || (submitted && source!=slot)));
	auto bad=q;
	bad.in.profile=RENKU_AVC_HIGH;
	assert(issue(bad)==B_BAD_VALUE);
	bad=q;
	bad.in.profile=RENKU_AVC_HIGH_IDR;
	assert(issue(bad)==B_BAD_VALUE);
	if (inter) {
		const auto flip=[&](unsigned i,unsigned pos,uint8_t bits) {
			auto& byte=reinterpret_cast<uint8_t*>(part[i].address)[pos];
			byte^=bits;
			auto malformed=q;
			assert(issue(malformed)==B_BAD_DATA && !model.attached);
			byte^=bits;
		};
		flip(0,40,1); // wrong preceding frame_num
		flip(0,44,16); // long-term flag
		flip(0,48,2); // wrong preceding POC
		flip(0,72,1); // unexpected second reference
		flip(0,618,2); // unsupported DPB depth
		flip(0,632,2); // conflicting PPS flag
		if (weighted) {
			flip(2,2332,8);
			flip(2,2333,1);
			flip(2,2334,1);
			flip(2,2336,1);
			flip(2,2401,1);
			flip(2,2464,1);
			flip(2,2468,1);
			flip(x.count-2,2594,1);
		}
		flip(2,16,1); // B slice
		flip(2,18,1); // extra active L0
		flip(2,20,4); // cabac_init_idc out of range
		flip(2,28,1); // stale L0 target
		flip(2,1180,1); // L1 reference
		flip(3,0,4); // IDR header on P slice
		flip(x.count-1,1,128); // damaged last slice
		// Intra-picture checks alone are insufficient. Simulate a
		// stale target and a recycled ID with an older frame / POC.
		AvcIdrQueue::Binding b{x.owner,x.context,x.sequence-1,layout.width,layout.height,targets,{},true};
		memcpy(b.targets,ids,sizeof(ids));
		std::vector<uint8_t> data(x.bytes);
		AvcIdrQueue parsed(b,data.data(),data.size());
		auto raw=q;
		raw.in.profile=RENKU_AVC_HIGH;
		assert(parsed.stage(raw,[](void* dst,uint64_t src,size_t size){
			memcpy(dst,reinterpret_cast<void*>(src),size);
			return true;
		})==AvcIdrQueue::Result::Staged);
		AvcMfx commands{};
		assert(commands.encode(parsed));
		auto stale=*parsed.front();
		const auto reject=[&] {
			assert(gN150VideoEngine.submit(epoch,stale,commands,data.data())==B_BAD_DATA
				&& !model.attached);
			stale=*parsed.front();
		};
		stale.reference=ids[(source+1)%targets];
		reject();
		++stale.referenceNum;
		reject();
		stale.referencePoc^=2;
		reject();
		++stale.pps;
		reject();
		++refs;
	}
	expectSubmission();
	assert(issue(q)==B_OK && model.issued && model.attached);
	assert(gates::vcs::grant.ticket.serial && gates::vcs::grant.ticket.serial==submitted+2);
	auto repeated=q;
	repeated.out={};
	assert(issue(repeated)==B_BUSY);
	const auto* words=reinterpret_cast<uint32_t*>(areas[L::Batch].cpu);
	checkLowDelay(part,slices,layout,words,inter);
	checkMapping();
	fixture();
	++submitted;
}
void wait(renku_vld_control& q)
{
	auto pending=q;
	pending.in.timeout_ns=0;
	assert(issue(pending)==B_OK && pending.out.result==RENKU_VLD_PENDING);
	auto read=q;
	read.in.op=RENKU_VLD_READ;
	read.in.timeout_ns=0;
	std::vector<uint8_t> data(pixels.size()+32,0xad);
	read.in.address=uintptr_t(data.data()+16);
	read.in.bytes=pixels.size();
	assert(issue(read)==B_BUSY);
	assert(issue(q)==B_OK && q.out.result==RENKU_VLD_VISIBLE && !model.attached);
	assert(issue(read)==B_OK && read.out.bytes==pixels.size());
	assert(!memcmp(data.data()+16,pixels.data(),pixels.size()));
	for (unsigned i=0;i<16;++i) assert(data[i]==0xad && data[16+pixels.size()+i]==0xad);
	++retiredCount;
}
}
#ifdef N150_DESKTOP_MEDIA_FILE
void query(renku_n150_media_caps& caps)
{
	if (!transport::fd) start();
	assert(transport::hooks->control(transport::fd,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_OK);
	assert(caps.codecs==RENKU_N150_CODEC_AVC_IP_ONLY && !references && !transport::claims);
}
#endif
void control(renku_vld_control& q)
{
	auto& x=q.in;
	const auto op=x.op;
	if (op==RENKU_VLD_LIMITS) {
#ifndef N150_DESKTOP_MEDIA_FILE
		start();
#endif
		assert(issue(q)==B_OK && q.out.profiles==(RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP));
	} else if (op==RENKU_VLD_WAIT) wait(q);
	else if (op==RENKU_VLD_UNBIND) {
		assert(issue(q)==B_OK && storage.releasable());
#ifdef N150_DESKTOP_MEDIA_FILE
		transport::finish(submitted);
#else
		assert(MediaSession::release(session)==B_OK && !session);
		assert(desktop.stop()==B_OK && !references);
		VcsParkReturn proof{};
		assert(desktop.receipt(proof) && proof.valid(epoch) && proof.start==model.g.base);
#endif
		assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
		finishGate(false);
		assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
		assert(fgetc(stream)==EOF && !fclose(stream));
		active=false;
		dropped=true;
		assert(vtd.discard()==B_OK && storage.discard()==B_OK);
		for (const auto& a:areas) assert(!a.cpu);
		assert(submitted==22 && retiredCount==submitted && refs==20);
		printf("PASS AVC IP owner %ux%u targets=%u slices=%u IDR=2 P=%u "
			"retired=%u weighted=%u refusals=%u NV12=CPU_fixture VCS=NOT_RUN\n",
			layout.width,layout.height,targets,slices,refs,retiredCount,unsigned(weighted),(weighted ? 25:17)*refs);
	} else {
		assert(x.profile==RENKU_AVC_HIGH_IP);
		if (op==RENKU_VLD_BIND) {
			bind(x);
			assert(issue(q)==B_OK);
		} else {
			assert(op==RENKU_VLD_SUBMIT);
			submit(q);
		}
		assert(x.profile==RENKU_AVC_HIGH_IP);
	}
}
}
