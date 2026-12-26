// SPDX-License-Identifier: MIT
// Execute only the staged source blocks. Firmware, PCI and boot items are synthetic.
#include "os.h"
#include <boot/n150_efi_gop.h>
#include <N150GateCore.h>

enum Case {
	Ok, Larger, Retry, NoExit, BadInventory, InvalidGop, WrongPitch, WrongDepth,
	Unaligned, Truncated, Overflow, Aliased, AtExit, BeforeImport, DamagedRecord,
	WrongCount, WrongSize, BadMessage, ExistingField, Duplicate, PublishError,
	Shadowed, ForeignGate, NotMapped, Revoked, Last
};
static Case test;
static constexpr uint64_t kBase = 0x50000000, kLength = 4800 * 1920;
static KMessage gBootParams;
struct kernel_args {
	struct {
		struct { uint64_t Get() { return 0; } } acpi_root;
	} arch_args;
	void* boot_volume;
	int32 boot_volume_size;
	struct {
		struct { uint64_t start, size; } __attribute__((packed)) physical_buffer;
		uint32 bytes_per_row;
		uint16_t width, height;
		uint8 depth;
		bool enabled;
	} frame_buffer;
} __attribute__((packed)) gKernelArgs;
struct TestInfo {
	uint32 HorizontalResolution, VerticalResolution, PixelsPerScanLine;
	int bits;
} info;
struct TestMode {
	TestInfo* Info;
	uint64_t FrameBufferBase, FrameBufferSize;
} mode;
struct Output { TestMode* Mode; } output;
static Output* sGraphicsOutput;
static uint64_t gFrameBufferAliasOffset;
static bool exited;
static int depth_from_mode_info(TestInfo* i) { assert(!exited); return i->bits; }
static void* kernel_args_malloc(int32 bytes) { return std::malloc(bytes); }
struct Descriptor {
	uint32 type, padding;
	uint64_t base, virt, pages, attrs;
};
static constexpr int EFI_SUCCESS = 0, kImage = 0;
static unsigned attempts;
struct Services {
	int ExitBootServices(int, size_t mapKey)
	{
		assert(!exited);
		++attempts;
		if (test == Retry && mapKey == 1)
			return 1;
		if (test == AtExit)
			++gKernelArgs.frame_buffer.physical_buffer.size;
		exited = true;
		return EFI_SUCCESS;
	}
	int GetMemoryMap(size_t*, Descriptor* d, size_t* key, size_t*, uint32*)
	{
		assert(!exited && test == Retry);
		d->pages = 4;
		++*key;
		return EFI_SUCCESS;
	}
} services;
static Services* kBootServices = &services;
static void serial_kernel_handoff() { assert(exited); }
static int64 sACPIRootPointer, sSMBIOSv2RootPointer, sSMBIOSv3RootPointer;
static constexpr const char* BOOT_EFI_SMBIOS_V2_ROOT = "SMBIOS2";
static constexpr const char* BOOT_EFI_SMBIOS_V3_ROOT = "SMBIOS3";
static void* registered;
static size_t registeredSize;
static status_t add_boot_item(const char* key, void* data, size_t size)
{
	if (!strcmp(key, N150_EFI_INVENTORY_ITEM)) {
		if (test == PublishError)
			return B_NO_MEMORY;
		assert(size == 3088 && !registered);
		registered = data;
		registeredSize = size;
	}
	return B_OK;
}
static void* get_boot_item(const char*, size_t* size)
{
	*size = registeredSize;
	return test == Shadowed ? nullptr : registered;
}
#define dprintf(...) ((void)0)
#include "staged.inc"
#undef dprintf

static void run()
{
	n150_efi::GopExit forged{kBase, kLength, 1200, 1920, 4800, 32, 1,
		n150_efi::kGopExited};
	assert(gBootParams.SetTo(uint32(0)) == B_OK);
	assert(gBootParams.AddInt32("preexisting", 0x5678) == B_OK);
	if (test == ExistingField || test == Duplicate) {
		assert(gBootParams.AddData(n150_efi::kGopExitField, B_RAW_TYPE, &forged,
			sizeof(forged)) == B_OK);
		if (test == Duplicate)
			assert(gBootParams.AddData(n150_efi::kGopExitField, B_RAW_TYPE, &forged,
				sizeof(forged)) == B_OK);
	}
	gKernelArgs = {};
	auto f = gKernelArgs.frame_buffer;
	f = {{kBase, kLength}, 4800, 1200, 1920, 32, true};
	if (test == Larger) f.physical_buffer.size += 2 << 20;
	if (test == Unaligned) ++f.physical_buffer.start;
	if (test == Truncated) --f.physical_buffer.size;
	if (test == Overflow) f.physical_buffer.size = UINT64_MAX;
	gKernelArgs.frame_buffer = f;
	info = {1200, 1920, 1200, 32};
	mode = {&info, f.physical_buffer.start, f.physical_buffer.size};
	output.Mode = &mode;
	sGraphicsOutput = test == InvalidGop ? nullptr : &output;
	gFrameBufferAliasOffset = test == Aliased ? 4096 : 0;
	if (test == WrongPitch) info.PixelsPerScanLine++;
	if (test == WrongDepth) info.bits = 24;
	attempts = 0;
	exited = false;
	registered = nullptr;
	registeredSize = 0;
	memset(&n150_gate::state, 0, sizeof(n150_gate::state));
	assert(n150_gate::init(test == ForeignGate ? kBase + 4096 : kBase, kLength));
	if (test != NotMapped) {
		assert(n150_gate::beginChange() && n150_gate::mapped(true, 23));
		n150_gate::clear(n150_gate::Changing);
	}
	if (test == Revoked) n150_gate::emergency();
	clone_loader_args();
	uint8_t* slot = gN150GopSlot;
	enter_loader();
	assert(exited == (test != NoExit));
	assert(attempts == (test == Retry ? 2 : test == NoExit ? 0 : 1));
	if (exited) assert(!gN150EfiSlot && !gN150GopSlot);
	if (test == DamagedRecord || test == WrongCount) {
		assert(slot);
		slot[test == DamagedRecord ? 36 : 32] ^= 1;
	}
	if (test == WrongSize) --gKernelArgs.boot_volume_size;
	if (test == BadMessage) static_cast<uint8_t*>(gKernelArgs.boot_volume)[0] ^= 1;
	if (test == BeforeImport) ++gKernelArgs.frame_buffer.width;
	assert(arch_platform_init_post_vm(&gKernelArgs) == B_OK);
	std::free(gKernelArgs.boot_volume);
	if (registered) assert(n150_efi::valid(*static_cast<n150_efi::Inventory*>(registered)));
	if (test == Ok || test == Larger || test == Retry) {
		assert(registered && n150_gate::state.ggtt.inherited == f.physical_buffer.size);
		n150_gate::inheritGop(kBase, f.physical_buffer.size);
		assert(n150_gate::state.ggtt.inherited == UINT64_MAX);
	} else {
		assert(n150_gate::state.ggtt.inherited == 0);
	}
}

int main()
{
	for (int i = 0; i < Last; ++i) {
		test = Case(i);
		run();
	}
	printf("GOP_HANDOFF_HOST=PASS cases=%d valid=3 refused=%d KMessage=pinned inventory=3088\n",
		Last, Last - 3);
}
