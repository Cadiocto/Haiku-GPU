// SPDX-License-Identifier: MIT
#include "../experiments/run002/acpi/VtdAmlFence.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	const AmlRange ranges[]{{0xfed90000,4096},{0xfed91000,4096},{0xf8000000,0x1000000}};
	VtdAmlFence gate;
	assert(gate.begin(AmlWriter::SystemMemory,0xfed90018,4));
	assert(!gate.hold(1,ranges,3));
	gate.end();
	assert(gate.hold(1,ranges,3) && gate.live(1));
	assert(!gate.begin(AmlWriter::SystemMemory,0xfed90000-1,2));
	assert(!gate.begin(AmlWriter::SystemMemory,0xfed91018,4));
	assert(!gate.begin(AmlWriter::SystemMemory,0xf8000000,16));
	assert(gate.begin(AmlWriter::SystemMemory,0xfed90000-1,1));
	gate.end();
	assert(!gate.begin(AmlWriter::Pci,0,1) && !gate.begin(AmlWriter::Power,0,1)
		&& !gate.begin(AmlWriter::ConfigPort,0,1));
	assert(!gate.drop(2) && gate.drop(1) && !gate.resident());
	assert(!gate.hold(1,ranges,3) && gate.hold(2,ranges,3));
	gate.terminal();
	assert(!gate.live(2) && !gate.drop(2) && gate.resident());
	assert(gate.begin(AmlWriter::Power,0,1)); // emergency shutdown is not blocked
	gate.end();
	assert(!gate.hold(3,ranges,3));
	puts("PASS: native AML writer exclusion, in-flight drain, wrap/cross-page access, terminal revocation");
}
