// SPDX-License-Identifier: MIT
#include "../experiments/run002/owner/DisplayOwnerState.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	DisplayOwnerState state;
	uint64_t publisher=0,lease=0,sentinel=17;
	assert(!state.take(1,sentinel) && sentinel==17);
	assert(state.attach(42,publisher) && state.display()==publisher);
	assert(!state.attach(43,sentinel) && state.identity()==42 && sentinel==17);
	assert(state.take(publisher,lease) && state.held(lease));
	assert(!state.take(publisher,sentinel) && !state.drop(lease+1,true));
	assert(state.drop(lease,true) && !state.held(lease));
	const auto stale=lease;
	assert(state.take(publisher,lease) && lease>stale && !state.held(stale));
	assert(!state.drop(lease,false) && state.lost() && state.renderBound());
	assert(state.detach(publisher) && !state.held(lease));
	assert(!state.attach(42,sentinel));
	assert(state.drop(lease,true) && !state.attach(42,sentinel));
	puts("PASS: one display publisher, one live epoch, stale token rejection, permanent loss latch");
}
