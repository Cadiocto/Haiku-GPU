// SPDX-License-Identifier: MIT
// Build only against the pinned ANV tables. Keep Mesa macros out of the
// service and check their expanded byte images in the host qualification.
#include "Gen12MesaTables.h"
#include "Gen12AvpTable.h"

namespace n150_tiles {
bool loadNativeTileDefaults(Gen12Defaults& out)
{
	if (!loadGen12Defaults(out)) return false;
	for (const auto& c:out.cdf) if (!Gen12AvpTable::valid(c)) return false;
	return true;
}
}
