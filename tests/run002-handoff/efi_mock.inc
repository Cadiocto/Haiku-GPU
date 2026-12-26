// SPDX-License-Identifier: MIT
// This block replaces only setup and logging of the test EFI map.
if (test == NoExit)
	return;
Descriptor descriptor = {0, 0, 0x300000, 0, 4, 0};
if (test == Retry || test == BadInventory)
	descriptor.pages = 0;
auto* memoryMap = &descriptor;
size_t descriptorSize = sizeof(descriptor);
size_t memoryMapSize = sizeof(descriptor);
size_t actualMemoryMapSize = memoryMapSize;
size_t mapKey = 1;
uint32 descriptorVersion = 1;
