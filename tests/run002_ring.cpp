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
	assert(buffer[8]==0 && buffer[9]==0x11000001 && buffer[10]==0x22204 && buffer[11]==0x606);
	assert(buffer[12] == 0x50800008 && buffer[16] == kCopyDestination.va + kGuard
		&& buffer[20] == kCopySource.va + kGuard);
	assert(buffer[33]==0x0e40c003 && !buffer[34] && buffer[35]==in.hwsp+0xc8
		&& !buffer[36] && !buffer[37]);
	assert(buffer[26] == 0x13004002 && buffer[27] == (in.hwsp + 0x104)
		&& buffer[29] == in.sequence && buffer[40] == 0x87654321);
	// Parameterized production ring encoder with separate source/destination
	// strides and an offscreen-only fixed operation request.
	const BltRequest rectCopy{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
		3,2,32,48,32,64,uint32_t(kBacking),uint32_t(kBacking),0,0};
	assert(packBcsRing(in,buffer,kRingWords+1,tails,rectCopy));
	assert(tails.normal==152 && tails.workaround==160);
	assert(buffer[12]==0x50800008 && buffer[13]==((3u<<24)|48)
		&& buffer[15]==((2u<<16)|3u)
		&& buffer[16]==kCopyDestination.va+64
		&& buffer[19]==32 && buffer[20]==kCopySource.va+32);
	const BltRequest rectFill{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
		2,3,0,32,0,96,0,uint32_t(kBacking),0x76543210,0};
	assert(packBcsRing(in,buffer,kRingWords+1,tails,rectFill));
	assert(buffer[12]==0x54300005 && buffer[13]==(0x03f00000u|32u)
		&& buffer[15]==((3u<<16)|2u)
		&& buffer[16]==kCopyDestination.va+96 && buffer[18]==rectFill.color);
	auto badRect=rectCopy; badRect.sourceOffset=UINT32_MAX;
	assert(!packBcsRing(in,buffer,kRingWords+1,tails,badRect));
	assert(tails.normal==152 && tails.workaround==160);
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
	assert(buffer[12]==0x54300005 && buffer[13]==0x03f01000
		&& buffer[16]==kCopyDestination.va+kGuard && buffer[17]==0
		&& buffer[18]==solid.pixel && buffer[19]==0 && buffer[21]==0);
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
