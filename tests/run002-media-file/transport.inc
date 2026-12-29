// SPDX-License-Identifier: MIT
// Test-only publisher. The real render node is linked as a separate TU.
// No GPU. The register, power, STOP and client grant models are local.
#include "NativeMediaDesktop.h"
#include <team.h>
#include <fcntl.h>
namespace transport {
using D=NativeMediaDesktop;
unsigned services=0,claims=0,gives=0,returns=0;
team_id team=5;
bool locked=false,denyEnter=false;
unsigned denyGive=0;
bool live=false,claimed=false,denyClaim=false,granted=true;
void* denyCopy=nullptr;
const void* revokeOnCopy=nullptr;
void* fd=nullptr;
device_hooks* hooks=nullptr;
VcsParkLease lease{};
VcsParkReturn proof{};
MediaOffer offer{};
uint64_t serial=UINT64_C(0x200000000);
bool describe(void* p,uint32_t id,uint64_t e,MediaOffer& out)
{
	assert(!locked && p==&storage);
	if (!live || !granted || id!=9 || e!=epoch || returns) return false;
	out=offer;
	return true;
}
status_t claim(void* p,const MediaOffer& expected,uint32_t profile,D::Claim& c)
{
	assert(p==&storage && live && !claimed && !returns && expected.same(offer));
	++claims;
	claimed=true;
	c.ticket=&lease;
	if (denyClaim) return B_NOT_ALLOWED;
	c.backing=&storage;
	c.lease=lease;
	c.hcp={&storage,[](void* p,uint64_t e,uint32_t profile,bool wa){
		return locked && p==&storage && e==epoch && (profile==RENKU_HEVC_MAIN10)==wa;
	},profile==RENKU_HEVC_MAIN10};
	return B_OK;
}
bool enter(void* p,bool recovery)
{
	assert(p==&lease && claimed && live && !locked);
	if (!recovery && (denyEnter || !granted)) return false;
	locked=true;
	return true;
}
void leave(void* p)
{
	assert(p==&lease && claimed && live && locked);
	locked=false;
}
uint64_t next(void* p)
{
	assert(p==&lease && claimed && granted && live && locked);
	return ++serial;
}
status_t give(void* p,const VcsParkReturn* r)
{
	assert(!locked && p==&lease && claimed && !returns && storage.releasable() && !references);
	++gives;
	if (r) {
		assert(r->valid(epoch) && r->start==model.g.base);
		if (proof.epoch) assert(r->same(proof));
		proof=*r;
	}
	if (denyGive) { --denyGive; return B_BUSY; }
	++returns;
	claimed=false;
	return B_OK;
}
D::Policy policy{&storage,describe,claim,enter,leave,next,give};
MediaFileProvider owner=D::provider(policy);
status_t issue(renku_vld_control& q)
{
	return hooks->control(fd,RENKU_N150_MEDIA_VLD,&q,sizeof(q));
}
renku_vld_control make(unsigned op,uint64_t context=0)
{
	renku_vld_control q{};
	q.in.abi=RENKU_VLD_ABI;
	q.in.size=sizeof(q);
	q.in.op=op;
	if (op!=RENKU_VLD_LIMITS) q.in.owner=UINT64_C(9)<<32;
	q.in.context=context;
	return q;
}
void query(uint32_t codecs,status_t result=B_OK)
{
	renku_n150_media_caps c{1,32,0,0,0,0,0,0};
	assert(hooks->control(fd,RENKU_N150_MEDIA_QUERY,&c,sizeof(c))==result);
	assert(c.codecs==codecs && c.capabilities==(codecs ? 15u:0u));
	if (codecs) assert(!memcmp(&c,&offer.caps,sizeof(c)));
	else assert(!c.pci_identity && !c.pci_subsystem);
}
void start(const VcsParkLease& l,unsigned profiles,unsigned width,unsigned height)
{
	lease=l;
	const bool hcp=(profiles&(RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10))!=0;
	offer={epoch,9,{1,32,0x46d48086,0x80391e50,15,
		hcp ? RENKU_N150_CODEC_HCP_IP_ONLY:RENKU_N150_CODEC_AVC_IP_ONLY,0,0},profiles,width,height,20};
	auto& service=gN150RenderService;
	service.execute=[](uint64_t,const n150_render_blt*,const void*,void*)->status_t {
		assert(false);
		return B_NOT_SUPPORTED;
	};
	service.client=[](bool opening,uint32_t* id,bool* delegated)->status_t {
		assert(live!=opening && (opening ? (!*id && !*delegated):(*id==9 && *delegated)));
		if (opening) { *id=9; *delegated=true; }
		else assert(!claimed);
		live=opening;
		return B_OK;
	};
	service.clientAccess=[](uint32_t id,bool video)->uint64_t {
		return video && team==5 && granted && id==9 && live ? epoch:0;
	};
	hooks=find_device("misc/n150_render");
	assert(hooks && hooks->open("misc/n150_render",O_RDWR,&fd)==B_OK);
	assert(live && services==1 && !references);
	auto limits=make(RENKU_VLD_LIMITS);
	query(0);
	assert(issue(limits)==B_NOT_SUPPORTED);
	service.media=&owner;
	team=8;
	assert(issue(limits)==B_NOT_ALLOWED);
	query(0,B_NOT_ALLOWED);
	team=5;
	const auto saved=offer;
	for (unsigned i=0;i<14;++i) {
		switch (i) {
			case 0: ++offer.epoch; break;
			case 1: ++offer.serial; break;
			case 2: ++offer.caps.pci_identity; break;
			case 3: ++offer.caps.pci_subsystem; break;
			case 4: ++offer.caps.revision; break;
			case 5: offer.caps.codecs|=RENKU_N150_CODEC_HEVC; break;
			case 6: offer.caps.codecs=RENKU_N150_CODEC_H264; break;
			case 7: offer.profiles|=RENKU_AVC_HIGH; break;
			case 8: offer.width=4096; break;
			case 9: ++offer.targets; break;
			case 10: offer.caps.capabilities&=~RENKU_N150_MEDIA_RETIREMENT; break;
			case 11: offer.caps.reserved=1; break;
			case 12: offer.profiles=0; break;
			case 13: owner.end=nullptr; break;
		}
		query(0);
		assert(issue(limits)==B_NOT_SUPPORTED);
		offer=saved;
		owner=D::provider(policy);
	}
	query(offer.caps.codecs);
	assert(!references && !claims && !model.issued && !model.attached);
}
void finish(unsigned count)
{
	assert(live && hooks->close(fd)==B_OK);
	team=8;
	const auto failures=denyGive;
	const auto rc=hooks->free(fd);
	fd=nullptr; // devfs never retries Free on this cookie
	if (failures==2) {
		assert(rc==B_BUSY && claimed && live && services==1 && gives==2 && !references);
		void* fresh=nullptr;
		assert(hooks->open("misc/n150_render",O_RDWR,&fresh)==B_OK);
		assert(fresh && !claimed && live && services==1 && gives==3 && !references);
		assert(hooks->close(fresh)==B_OK && hooks->free(fresh)==B_OK);
	} else assert(rc==B_OK && (!failures || gives==2));
	assert(!claimed && !live && !services && !references && claims<=1 && returns==claims);
	assert((count && proof.valid(epoch) && proof.id==count) || (!count && !proof.epoch));
	if (count) sequence::checkTerminal(lease,proof);
	printf("PASS private render file mask=%u frames=%u claims=%u give=%u VCS=NOT_RUN\n",
		offer.caps.codecs,count,claims,gives);
}
}
team_id team_get_current_team_id() { return transport::team; }
