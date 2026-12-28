// SPDX-License-Identifier: MIT
// Real NativeRenderDriver, MediaSession, VideoEngine and VCS command image.
// Explicit fixture only below the queue owner: no MMIO or VCS result.
// CPU reference pixels exercise layout and readback, not the decoder.
#include "RenderMediaAbi.h"
#include "N150AvcIdrProbe.h"
#ifdef N150_INTEL_MFX
#include "run002_vcs_intel.inc"
#endif
namespace {
struct ModelVcs {
	using L=AvcLayout;
	enum Case { Good, MissingStamp, NoIdle, BadTag, Error, BadMap, Refuse,
		NoStatus, Revoked, StaleSerial, Count };
	unsigned scenario=0;
	bool granted=true,issued=false,active=false;
	const uint8_t* reference=nullptr;
	uint64_t serial=0;
	VideoTag tag{};
	L layout{};
	AvcMemory image{};
	unsigned polls=0;
	static ModelVcs& get(void* p,uint64_t epoch)
	{
		assert(p && epoch==101);
		return *static_cast<ModelVcs*>(p);
	}
	static bool held(void* p,uint64_t epoch,const AvcMemory* m)
	{
		const auto& v=get(p,epoch);
		return v.granted && (!m || (v.active && m->valid(v.layout)));
	}
	static status_t reserve(void* p,uint64_t epoch,const L& l,AvcMemory& m)
	{
		auto& v=get(p,epoch);
		assert(!v.active);
		v.layout=l;
		uint64_t iova=0x100000000ull;
		for (unsigned i=0;i<L::Count;++i) {
			const auto& a=l.bo[i];
			auto* data=static_cast<uint8_t*>(aligned_alloc(4096,a.bytes));
			assert(data);
			memset(data,0xce,a.bytes);
			m.object[i]={data,iova,a.bytes,a.writable};
			iova+=a.bytes+4096;
		}
		v.active=true;
		v.image=m;
		assert(m.valid(l));
		for (unsigned i=0;i<L::Count;++i) {
			auto bad=m;
			bad.object[i].writable=!l.bo[i].writable;
			assert(!bad.initialize(l));
			bad=m;
			bad.object[i].bytes-=4096;
			assert(!bad.initialize(l));
			bad=m;
			bad.object[i].cpu=bad.object[(i+1)%L::Count].cpu;
			assert(!bad.initialize(l));
			bad=m;
			bad.object[i].iova=bad.object[(i+1)%L::Count].iova;
			assert(!bad.initialize(l) && m.object[i].cpu[0]==0xce);
		}
		if (v.scenario==BadMap) m.object[L::Nal].writable=true;
		return B_OK;
	}
	void checkVm() const
	{
		const auto& root=image.object[L::Tables];
		const auto* entries=reinterpret_cast<const uint64_t*>(root.cpu);
		auto table=[&](uint64_t ptr) {
			assert((ptr&4095)==3 && ptr>root.iova && ptr-root.iova<root.bytes);
			return entries+((ptr-root.iova)>>3);
		};
		const auto* directory=table(table(entries[0])[0]);
		auto leaf=[&](uint32_t va){ return table(directory[va>>21])[(va>>12)&511]; };
		for (unsigned i=L::Batch;i<L::Count;++i) {
			const auto& bo=layout.bo[i];
			const auto& m=image.object[i];
			assert(leaf(bo.va-4096)==(root.iova+6*4096+1));
			assert(leaf(bo.va+bo.bytes)==(root.iova+6*4096+1));
			for (unsigned off=0;off<bo.bytes;off+=4096)
				assert(leaf(bo.va+off)==m.iova+off+(bo.writable ? 3u:1u));
		}
	}
	static status_t publish(void* p,uint64_t epoch,const VideoTag& t,uint64_t n,
		uint64_t root,uint32_t va,uint32_t bytes)
	{
		auto& v=get(p,epoch);
		assert(v.granted && !v.issued && v.active && n);
		v.checkVm();
		v.issued=true;
		v.tag=t;
		v.serial=n;
		assert(root==v.image.object[L::Tables].iova && va==v.layout.bo[L::Batch].va);
		const auto* w=reinterpret_cast<uint32_t*>(v.image.object[L::Batch].cpu);
		const unsigned slices=(captured->in.count-2)/2;
		assert(bytes==(AvcBatch::slices+18*slices+6)*4);
		assert(w[0]==0x68000100 && w[6]==w[0] && w[1]==0x70000003);
		assert(!memcmp(w+AvcBatch::firstImage,expected->image,sizeof(expected->image)));
		assert(!memcmp(w+AvcBatch::firstImage+21,expected->qm,sizeof(expected->qm)));
		assert(!memcmp(w+AvcBatch::slices,expected->pairs,slices*sizeof(expected->pairs[0])));
		const auto* end=w+bytes/4-6;
		assert(end[0]==0x13004083 && end[1]==v.layout.bo[L::Stamp].va && !end[2]);
		assert((uint64_t(end[4])<<32|end[3])==n && end[5]==0x05000000);
		const auto* parts=reinterpret_cast<const renku_vld_part*>(captured->in.address);
		const auto* bits=v.image.object[L::Nal].cpu;
		unsigned sum=0;
		for (unsigned i=0;i<slices;++i) {
			const auto& part=parts[3+i*2];
			assert(!memcmp(bits+sum,reinterpret_cast<const void*>(part.address),part.bytes));
			sum+=part.bytes;
		}
		for (unsigned i=0;i<4096;++i) assert(!bits[sum+i]);
#ifdef N150_INTEL_MFX
		checkAddressPackets(parts,slices,v.layout,w);
#endif
		if (v.scenario==Refuse) return B_BUSY;
		return B_OK;
	}
	static status_t poll(void* p,uint64_t epoch,const VideoTag& t,uint64_t n,
		uint64_t timeout,VcsRetirement& r)
	{
		auto& v=get(p,epoch);
		assert(v.active && v.issued && v.tag.equals(t) && v.serial==n && timeout==250000000);
		r.tag=t;
		r.serial=n;
		if (!v.polls++) return B_OK;
		r.complete=true;
		r.idle=v.scenario!=NoIdle;
		r.statusRead=v.scenario!=NoStatus;
		r.mfxErrors=v.scenario==Error;
		if (v.scenario==BadTag) ++r.tag.target;
		if (v.scenario==StaleSerial) --r.serial;
		if (v.scenario==Revoked) v.granted=false;
		if (v.scenario!=MissingStamp)
			memcpy(v.image.object[L::Stamp].cpu,&n,sizeof(n));
		if (v.scenario==Good) {
			// Independent fixture writes Y tiles in tile-major iteration order.
			const auto& l=v.layout;
			auto* dst=v.image.object[L::Output].cpu;
			for (unsigned plane=0;plane<2;++plane) {
				const unsigned rows=l.height>>plane;
				for (unsigned y=0;y<rows;y+=32) for (unsigned x=0;x<l.pitch;x+=128)
					for (unsigned column=0;column<128;column+=16)
						for (unsigned row=0;row<32;++row,dst+=16) {
							if (x+column>=l.width || y+row>=rows) continue;
							const unsigned line=plane*l.height+y+row;
							memcpy(dst,v.reference+line*l.width+x+column,16);
						}
			}
			assert(dst==v.image.object[L::Output].cpu+v.image.object[L::Output].bytes);
		}
		return B_OK;
	}
	static status_t release(void* p,uint64_t epoch)
	{
		auto& v=get(p,epoch);
		assert(v.active);
		if (refuseReturn) return B_BUSY;
		for (auto& m:v.image.object) free(m.cpu);
		v.active=false;
		return B_OK;
	}
};
void testVcs(const renku_vld_control& raw,const std::vector<uint8_t>& cpu)
{
	useNative=true;
	auto& api=gN150VideoEngine;
	assert(!strcmp(api.info.name,RENKU_N150_VCS_IDR));
	assert(api.info.ops(B_MODULE_INIT)==B_OK && !api.generation(&service));
	ModelVcs model;
	VcsOwner backend{&model,101,ModelVcs::held,ModelVcs::reserve,
		ModelVcs::publish,ModelVcs::poll,ModelVcs::release};
	assert(attachVcsOwner({})==B_NOT_ALLOWED);
	assert(attachVcsOwner(backend)==B_OK && attachVcsOwner(backend)==B_BUSY);
	assert(api.info.ops(B_MODULE_UNINIT)==B_BUSY);
	auto* hooks=find_device(device);
	for (unsigned i=0;i<(width>512 ? 1u:unsigned(ModelVcs::Count));++i) {
		model={};
		model.reference=cpu.data();
		model.scenario=i;
		void* cookie=nullptr;
		assert(hooks->open(device,O_RDWR,&cookie)==B_OK && cookie);
		renku_n150_media_caps caps{};
		caps.version=RENKU_N150_MEDIA_VERSION;
		caps.size=sizeof(caps);
		assert(hooks->control(cookie,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_OK);
		assert(!caps.codecs && !caps.capabilities);
		auto issue=[&](renku_vld_control& q) {
			return hooks->control(cookie,RENKU_N150_MEDIA_VLD,&q,sizeof(q));
		};
		renku_vld_control q{};
		q.in.abi=RENKU_VLD_ABI; q.in.size=sizeof(q); q.in.op=RENKU_VLD_LIMITS;
		assert(issue(q)==B_OK && q.out.profiles==RENKU_AVC_HIGH_IDR);
		const auto owner=q.out.owner;
		q.out={};
		q.in.owner=owner; q.in.op=RENKU_VLD_BIND;
		q.in.profile=RENKU_AVC_HIGH_IDR;
		q.in.width=width; q.in.height=height;
		q.in.count=1; q.in.bytes=4;
		q.in.address=uintptr_t(&raw.in.target);
		const auto br=issue(q);
		assert(detachVcsOwner(&model,101)==B_BUSY);
		if (i==ModelVcs::BadMap) {
			assert(br==B_BAD_DATA && !model.issued && model.image.object[0].cpu[0]==0xce);
		} else {
			assert(br==B_OK && model.active);
			const auto context=q.out.context;
			q=raw;
			q.in.owner=owner; q.in.context=context;
			q.in.profile=RENKU_AVC_HIGH_IDR;
			const auto rc=issue(q);
			assert(model.issued);
			if (i==ModelVcs::Refuse) assert(rc==B_BUSY);
			else {
				assert(rc==B_OK);
				q={};
				q.in.abi=RENKU_VLD_ABI; q.in.size=sizeof(q); q.in.op=RENKU_VLD_WAIT;
				q.in.owner=owner; q.in.context=context;
				q.in.sequence=raw.in.sequence; q.in.target=raw.in.target;
				q.in.timeout_ns=UINT64_MAX;
				assert(issue(q)==B_OK && q.out.result==RENKU_VLD_PENDING);
				q.out={};
				const auto wr=issue(q);
				if (i==ModelVcs::Good) {
					assert(wr==B_OK && q.out.result==RENKU_VLD_VISIBLE);
					std::vector<uint8_t> dst(cpu.size()+32,0xc3);
					q.in.op=RENKU_VLD_READ; q.in.timeout_ns=0;
					q.in.address=uintptr_t(dst.data()+16); q.in.bytes=cpu.size(); q.out={};
					assert(issue(q)==B_OK && q.out.bytes==cpu.size());
					assert(!memcmp(dst.data()+16,cpu.data(),width*height));
					assert(!memcmp(dst.data()+16+width*height,cpu.data()+width*height,width*height/2));
					for (unsigned j=0;j<16;++j)
						assert(dst[j]==0xc3 && dst[16+cpu.size()+j]==0xc3);
				} else if (i==ModelVcs::Error) {
					assert(wr==B_OK && q.out.result==RENKU_VLD_RETIRED_ERROR);
				} else assert(wr==(i==ModelVcs::Revoked ? B_NOT_ALLOWED:B_BAD_DATA));
			}
		}
		assert(hooks->close(cookie)==B_OK);
		if (i==ModelVcs::Good) {
			refuseReturn=true;
			assert(hooks->free(cookie)==B_BUSY && model.active && moduleRefs==1);
			refuseReturn=false;
		}
		assert(hooks->free(cookie)==B_OK && !model.active && !moduleRefs && !opens);
	}
	if (width==128 && raw.in.count==4) {
		AvcIdrProbe probe;
		auto* fp=fopen("probe.nv12","rb");
		assert(fp && fread(probe.pixels,1,probe.size,fp)==probe.size && fgetc(fp)==EOF);
		assert(!fclose(fp) && probe.compare());
		probe.pixels[probe.yBytes-1]^=1;
		probe.pixels[probe.size-1]^=1;
		assert(!probe.compare() && probe.errorsY==1 && probe.errorsUv==1);
		probe.pixels[probe.yBytes-1]^=1;
		probe.pixels[probe.size-1]^=1;
		const std::vector<uint8_t> reference(probe.pixels,probe.pixels+probe.size);
		memset(probe.pixels,0,probe.size);
		model={};
		model.reference=reference.data();
		model.polls=1;
		void* cookie=nullptr;
		assert(hooks->open(device,O_RDWR,&cookie)==B_OK && cookie);
		const auto* saved=captured;
		const auto* state=expected;
		AvcMfx commands{};
		auto run=[&](renku_vld_control& q) {
			if (q.in.op==RENKU_VLD_SUBMIT) {
				captured=&q;
				expected=&commands;
				AvcIdrQueue::Binding b{q.in.owner,q.in.context,0,
					probe.width,probe.height,1,{probe.target}};
				uint8_t bits[sizeof(probe.nal)]{};
				AvcIdrQueue queue(b,bits,sizeof(bits));
				auto input=q;
				input.in.profile=RENKU_AVC_HIGH;
				assert(queue.stage(input,[](void* dst,uint64_t src,size_t size) {
					memcpy(dst,reinterpret_cast<void*>(src),size);
					return true;
				})==AvcIdrQueue::Result::Staged);
				assert(commands.encode(queue));
			}
			return hooks->control(cookie,RENKU_N150_MEDIA_VLD,&q,sizeof(q))==B_OK;
		};
		assert(probe.run(run)==AvcIdrProbe::Passed && model.issued && !model.active);
		assert(hooks->close(cookie)==B_OK && hooks->free(cookie)==B_OK);
		assert(!moduleRefs && !opens);
		captured=saved;
		expected=state;
		puts("PASS IDR client 144x48 Y=6912 UV=3456 reference=FFmpeg_CPU VCS=NOT_RUN");
	}
	assert(detachVcsOwner(&model,101)==B_OK && !api.generation(&service));
	assert(attachVcsOwner(backend)==B_NOT_ALLOWED);
	assert(api.info.ops(B_MODULE_UNINIT)==B_OK);
	useNative=false;
	printf("PASS NativeVcsEngine %ux%u owner=model scenarios=%u PPGTT=checked TileY=CPU_fixture VCS=NOT_RUN\n",
		width,height,width>512 ? 1u:unsigned(ModelVcs::Count));
}
}
