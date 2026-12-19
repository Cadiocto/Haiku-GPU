// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsRing.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	uint32_t buffer[kRingWords + 1]{};
	buffer[kRingWords] = 0x87654321;
	RingTails tails{};
	const RingInput in{0x400000, 0x401000, 0x402000, 0x404000, 93, 0x80e34765};
	assert(packBcsRing(in, buffer, kRingWords + 1, tails));
	assert(tails.normal == 152 && tails.workaround == 160);
	assert(buffer[1] == in.evidence && buffer[3] == in.nonce
		&& buffer[5] == in.evidence + 4 && buffer[7] == ~in.nonce);
	assert(buffer[11] == 0x50800008 && buffer[15] == kCopyDestination.va + kGuard
		&& buffer[19] == kCopySource.va + kGuard);
	assert(buffer[26] == 0x13004002 && buffer[27] == (in.hwsp + 0x104)
		&& buffer[29] == in.sequence && buffer[40] == 0x87654321);
	auto invalid = in;
	invalid.context = in.hwsp;
	assert(!packBcsRing(invalid, buffer, kRingWords, tails));
	invalid = in;
	invalid.context = UINT64_C(0xfffff000);
	assert(!packBcsRing(invalid, buffer, kRingWords, tails));
	assert(!packBcsRing(in, buffer, kRingWords - 1, tails));
	assert(tails.normal == 152);
	const Pattern solid{true,0xfedcba46,true};
	assert(packBcsRing(in,buffer,kRingWords+1,tails,solid));
	assert(buffer[11]==0x54300005 && buffer[12]==0x03f01000
		&& buffer[15]==kCopyDestination.va+kGuard && buffer[16]==0
		&& buffer[17]==solid.pixel && buffer[18]==0 && buffer[20]==0);
	uint8_t src[kStorage],dst[kStorage];
	assert(prepare(src,dst,kStorage,in.nonce,solid));
	for (size_t i=kGuard;i<kGuard+kPayload;++i) dst[i]=src[i];
	const Completion completed{in.sequence,in.sequence,in.nonce,~in.nonce,true,true};
	assert(inspect(src,dst,kStorage,in.nonce,completed,solid).result==Result::WrongDestination);
	for (size_t i=kGuard;i<kGuard+kPayload;++i) dst[i]=src[i]^0xff;
	assert(inspect(src,dst,kStorage,in.nonce,completed,solid).result==Result::Passed);
	BcsLifetime life;
	BcsLifetime::Ticket t{}, old{};
	assert(life.prepare(t) && life.cancelBeforePublish(t));
	old = t;
	assert(life.prepare(t) && !life.publish(old) && life.publish(t));
	assert(!life.retire(t, true, true, false, true));
	assert(!life.cancelBeforePublish(t));
	assert(life.retire(t, true, true, true, true));
	assert(life.prepare(t) && life.publish(t) && life.timeout(t));
	assert(!life.retire(t, true, true, true, true) && !life.prepare(old));
	assert(life.state() == BcsLifetime::Quarantined);
	puts("PASS: BCS ring layout, ordered breadcrumb, ownership and timeout quarantine");
}
