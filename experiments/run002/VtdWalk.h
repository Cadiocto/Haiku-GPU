// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_WALK_H
#define RENKU_RUN002_VTD_WALK_H
#include <stdint.h>

namespace n150_copy {
// Intel VT-d rev 4.1, CAP.SAGAW, CAP.MGAW and Legacy Context Entry AW.
// These encodings describe the second-level page-table walk only. The
// native IOVA aperture stays below 2^39 and host PA width is independent.
enum class VtdAw : uint8_t { Invalid=0, Three=1, Four=2 };
constexpr uint8_t kVtdThree=1u<<1, kVtdFour=1u<<2;
constexpr uint8_t vtdWalks(uint64_t cap)
{
	return cap==UINT64_MAX || ((cap>>16)&63)<38 ? 0
		: uint8_t((cap>>8)&(kVtdThree|kVtdFour));
}
constexpr bool vtdSupports(uint8_t walks,VtdAw aw)
{
	return (aw==VtdAw::Three && (walks&kVtdThree))
		|| (aw==VtdAw::Four && (walks&kVtdFour));
}
constexpr unsigned vtdMgaWidth(uint64_t cap)
{
	return unsigned((cap>>16)&63)+1;
}
constexpr uint8_t vtdLargePageSupport(uint64_t cap)
{
	return uint8_t((cap>>34)&3);
}
constexpr bool vtdLargePageEncodingValid(uint64_t cap)
{
	const unsigned value=unsigned((cap>>34)&15);
	return value==0 || value==1 || value==3;
}
constexpr bool vtdSnoopControl(uint64_t ecap)
{
	return (ecap&(UINT64_C(1)<<7))!=0;
}
constexpr VtdAw vtdPreferred(uint8_t walks)
{
	// Keep the verified 3-level layout where the unit offers both.
	return (walks&kVtdThree) ? VtdAw::Three
		: (walks&kVtdFour) ? VtdAw::Four : VtdAw::Invalid;
}
}
#endif
