// SPDX-License-Identifier: MIT
// Each case gets a fresh simulated desktop park and the real owner,
// queue, context, batch, completion, unpack, compare and release code.
// Only this host fixture writes synthetic pixels. Never used on a GPU.
namespace picture {
enum Case { Good=9, Y, UV, Both, Blank, MfxError, Await, WrongTag, Linear,
	Short, WrongUV, WrongPitch, WrongEpoch, Refused, Release, Count };
static VideoEngine original;
static unsigned binds,submits,unbinds;
constexpr uint32_t serial=0xfedcba98;
void fill()
{
	assert(model.signaled && model.issued && !model.pinned);
	assert(!memcmp(areas[L::Nal].cpu,AvcIdrProbe::nal,sizeof(AvcIdrProbe::nal)));
	if (closeCase==Blank) return;
	auto* out=areas[L::Output].cpu;
	// Fill independent tile-major columns. Padding remains conspicuous.
	for (unsigned plane=0;plane<2;++plane) {
		const unsigned height=plane ? 24:48;
		for (unsigned ty=0;ty<height;ty+=32)
			for (unsigned tx=0;tx<256;tx+=128)
				for (unsigned col=0;col<128;col+=16)
					for (unsigned row=0;row<32;++row)
						for (unsigned k=0;k<16;++k,++out) {
							const auto x=tx+col+k,y=ty+row;
							if (x>=144 || y>=height) { *out=0xee; continue; }
							if (y>=(plane ? 16u:32u) && x>=32 && x<128)
								*out=!plane ? 41:x%2 ? 110:240;
							else if (y<(plane ? 16u:32u) && x>=64)
								*out=!plane ? 81:x%2 ? 81:91;
							else *out=!plane ? 81:x%2 ? 240:90;
							if ((closeCase==Y || closeCase==Both) && !plane && y==47 && x==143) *out^=1;
							if ((closeCase==UV || closeCase==Both) && plane && y==23 && x==143) *out^=1;
						}
	}
	assert(out==areas[L::Output].cpu+24576);
}
void test(NativeVcsBacking& b)
{
	auto& api=gN150VideoEngine;
	original=api;
	assert(api.info.ops(B_MODULE_INIT)==B_OK);
	NativeVcsPark park;
	bootBytes=sizeof(n150_vcs_grant);
	model={};
	if (closeCase==MfxError) model.scenario=QueueModel::Error;
	initGate();
	fillVideo=fill;
	uint32_t y=1,uv=1;
	assert(runVcsPicture(epoch,serial,y,uv)==B_NOT_ALLOWED && y==UINT32_MAX && uv==UINT32_MAX);
	assert(park.start(b,cold())==B_OK && references==1);
	assert(runVcsPicture(epoch,0,y,uv)==B_BAD_VALUE && runVcsPicture(0,serial,y,uv)==B_BAD_VALUE);
	assert(runVcsPicture(epoch,serial,y,y)==B_BAD_VALUE);
	assert(runVcsPicture(epoch+1,serial,y,uv)==B_NOT_ALLOWED && !model.issued);
	api.bind=[](uint64_t e,const AvcIdrQueue::Binding& request)->status_t {
		assert(++binds==1 && e==epoch && request.owner>>32==serial && uint32_t(request.owner));
		assert(request.context>>32==serial && request.width==144 && request.height==48);
		assert(request.count==1 && request.targets[0]==22);
		return closeCase==Refused ? B_NO_MEMORY:original.bind(e,request);
	};
	api.submit=[](uint64_t e,const AvcIdrQueue::Frame& f,const AvcMfx& cmd,const uint8_t* nal) {
		assert(++submits==1 && f.sequence==1 && f.count==1 && f.bytes==68);
		assert(!memcmp(nal,AvcIdrProbe::nal,f.bytes));
		return original.submit(e,f,cmd,nal);
	};
	api.wait=[](uint64_t e,const VideoTag& t,uint64_t ns,VideoCompletion& done)->status_t {
		assert(ns==250000000);
		if (closeCase==Await) {
			// The engine's park path must drain without user WAIT.
			assert(model.issued && !model.signaled);
			done={t,RENKU_VLD_PENDING};
			return B_OK;
		}
		return original.wait(e,t,ns,done);
	};
	api.view=[](uint64_t e,const VideoTag& t,VideoView& v) {
		const auto rc=original.view(e,t,v);
		assert(rc==B_OK && v.tileY && v.pitch==256 && v.uv==16384 && v.bytes==24576);
		if (closeCase==WrongTag) ++v.tag.context;
		if (closeCase==Linear) v.tileY=false;
		if (closeCase==Short) --v.bytes;
		if (closeCase==WrongUV) --v.uv;
		if (closeCase==WrongPitch) ++v.pitch;
		if (closeCase==WrongEpoch)
			gN150VideoEngine.generation=[](const n150_render_service_info*){return epoch+1;};
		return rc;
	};
	api.unbind=[](uint64_t e,uint64_t owner,uint64_t context)->status_t {
		assert(++unbinds==1 && e==epoch && owner>>32==serial && context>>32==serial);
		const auto rc=original.unbind(e,owner,context);
		assert(rc==B_OK);
		return closeCase==Release ? B_BUSY:rc;
	};
	const auto rc=runVcsPicture(epoch,serial,y,uv);
	api=original;
	assert(references==1 && binds==1 && unbinds==1 && submits==unsigned(closeCase!=Refused));
	assert((rc==B_OK)==(closeCase==Good));
	if (closeCase<=Blank || closeCase==Release) {
		assert(y==(closeCase==Blank ? 6912u:unsigned(closeCase==Y || closeCase==Both)));
		assert(uv==(closeCase==Blank ? 3456u:unsigned(closeCase==UV || closeCase==Both)));
	} else assert(y==UINT32_MAX && uv==UINT32_MAX);
	if (closeCase==Release || closeCase==Await) assert(rc==B_BUSY);
	else if (closeCase==WrongEpoch) assert(rc==B_NOT_ALLOWED);
	else if (closeCase==Refused) assert(rc==B_NO_MEMORY);
	else if (closeCase!=Good) assert(rc==B_BAD_DATA);
	assert(!model.attached && b.releasable() && model.unbinds==submits);
	assert(!submits || (model.stopped && model.signaled));
	assert(park.stop()==B_OK && !references && api.info.ops(B_MODULE_UNINIT)==B_OK);
	VcsParkReturn proof{};
	assert(park.receipt(proof)==bool(submits));
	if (submits) assert(proof.valid(epoch) && proof.start==model.g.base);
	finishGate(false);
}
}
