// SPDX-License-Identifier: MIT
#include "N150Qualification.h"
#include <cstdio>
struct Service {
	unsigned calls=0,last=0;
	uint64_t completed=72,generation=99,client=31;
	const Service& traffic() const { return *this; }
	bool qualify(unsigned op) { ++calls; last=op; return true; }
};
int main()
{
	using namespace n150_qualification;
	using namespace porttest;
	Service client;
	for (unsigned op:{N150_FRAME_VCS_IDR,N150_FRAME_RCS_DRAW,N150_FRAME_VCS_IP}) {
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
	puts("PASS simulated packagefs identity, sender and expiry checks for RCS and VCS");
}
