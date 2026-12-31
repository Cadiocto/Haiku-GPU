// SPDX-License-Identifier: MIT
#include "N150Qualification.h"
#include <cstdio>
struct Service {
	unsigned calls=0,last=0;
	uint64_t completed=72,generation=99,client=31;
	bool accept=true;
	const Service& traffic() const { return *this; }
	bool qualify(unsigned op) { ++calls; last=op; return accept; }
};
int main()
{
	using namespace n150_qualification;
	using namespace porttest;
	Service client;
	for (unsigned op:{N150_FRAME_VCS_IDR,N150_FRAME_RCS_DRAW,N150_FRAME_VCS_IP,
		N150_FRAME_HEVC_MAIN,N150_FRAME_HEVC_MAIN10,N150_FRAME_VP9_0,N150_FRAME_VP9_2,N150_FRAME_FINISH}) {
		for (int test=0;test<=14;++test) {
			self=11;
			invalid=0;
			tick=1000;
			Command cmd;
			assert(cmd.start(op) && !cmd.start(op));
			const auto before=client.calls;
			auto& input=ports[find_port(name(op))];
			auto& reply=ports[find_port("n150.tl18.reply")];
			if (test<=7) invalid=test;
			if (test==8) input.message.sender_team=99;
			if (test==9) ++input.message.size;
			if (test==10) ++input.code;
			if (test==11) tick+=lifetime+1;
			if (test==12) reply.port.team=99;
			if (test==13) input.data[0]^=1;
			self=21;
			service(client);
			service(client);
			self=11;
			Response r{};
			if (!test || test==14) {
				assert(client.calls==before+1 && client.last==op);
				if (test==14) {
					reply.message.sender_team=99;
					assert(cmd.poll(r)==-1);
				} else assert(cmd.poll(r)==1 && r.ok && r.completed==72 && r.generation==99 && r.client==31);
			} else {
				assert(client.calls==before && cmd.poll(r)<=0);
			}
		}
	}
	// A terminal result belongs to one command and cannot be returned
	// twice. An invalid reply must never populate the caller's receipt.
	for (int test=0;test<7;++test) {
		self=11;
		invalid=0;
		tick=1000;
		Command cmd;
		Response r{};
		assert(cmd.start(N150_FRAME_FINISH));
		assert(cmd.poll(r)==0);
		const auto id=find_port("n150.tl18.reply");
		client.accept=test!=1;
		self=21;
		service(client);
		auto& channel=ports[id];
		Response good{};
		memcpy(&good,channel.data,sizeof(good));
		if (test==2) {
			auto bad=good;
			bad.reserved=1;
			memcpy(channel.data,&bad,sizeof(bad));
		}
		if (test==3) ++channel.code;
		if (test==4) channel.message.sender_team=99;
		if (test==5) tick+=lifetime;
		if (test==6) delete_port(id);
		self=11;
		r.ok=17;
		r.generation=88;
		const int result=cmd.poll(r);
		if (test<2) assert(result==1 && r.ok==unsigned(test==0));
		else assert(result==-1 && !r.ok && !r.generation && !r.client);
		r=good;
		assert(cmd.poll(r)==-1 && !r.ok && !r.generation && !r.client);
		if (test<6) {
			// Even a late packet from the expected sender must not
			// revive a completed or lost request.
			channel.port.queue_count=0;
			self=21;
			assert(write_port_etc(id,replyCode,&good,sizeof(good),B_RELATIVE_TIMEOUT,0)==B_OK);
			self=11;
			assert(cmd.poll(r)==-1 && !r.generation && !r.client);
		}
	}
	client.accept=true;
	puts("PASS simulated packagefs identity, sender and expiry checks for RCS and VCS");
	puts("PASS all 8 operations, 7 terminal and late-reply cases, CPU port fixture");
}
