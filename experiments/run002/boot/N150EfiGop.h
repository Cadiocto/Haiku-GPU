// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_EFI_GOP_HANDOFF_H
#define RENKU_CP37D_EFI_GOP_HANDOFF_H

#include <boot/n150_efi_message.h>

namespace n150_efi {

// Evidence only of this loader's successful ExitBootServices and retained
// GOP range. No firmware PTE map, GGTT slot rights or DMA authority.
static const char kGopExitField[] = "_boot_efi n150_gop_exit_v1";
static const uint32_t kGopExited = 0x474f5031;
struct GopExit {
	uint64_t physical;
	uint64_t size;
	uint32_t width, height, pitch, depth;
	uint32_t reservations;
	uint32_t exited;
};
static_assert(sizeof(GopExit) == 40, "GOP exit ABI");

template<typename Frame>
inline bool matchesGop(const GopExit& record, const Frame& frame)
{
	return frame.enabled && frame.width == 1200 && frame.height == 1920
		&& frame.bytes_per_row == 4800 && frame.depth == 32
		&& record.width == frame.width && record.height == frame.height
		&& record.pitch == frame.bytes_per_row && record.depth == frame.depth
		&& record.physical && !(record.physical & 4095)
		&& record.physical == frame.physical_buffer.start
		&& record.size == frame.physical_buffer.size
		&& record.size >= 4800 * 1920
		&& record.size <= ~uint64_t(0) - record.physical;
}

// Keep untrusted existing fields out of the handoff. A caller clears the
// cloned slot even if an old field happens to have exactly the right size.
inline bool reserveGopSlot(KMessage& message)
{
	static const GopExit blank = {};
	return message.FindField(kGopExitField, NULL) == B_NAME_NOT_FOUND
		&& message.AddData(kGopExitField, B_RAW_TYPE, &blank, sizeof(blank), true) == B_OK;
}

inline int32 gopSlotOffset(const KMessage& message)
{
	KMessageField field;
	const void* ptr = NULL;
	int32 bytes = 0;
	if (message.FindField(kGopExitField, &field) != B_OK
		|| !field.HasFixedElementSize() || field.CountElements() != 1
		|| field.ElementSize() != int32(sizeof(GopExit))
		|| message.FindData(kGopExitField, B_RAW_TYPE, &ptr, &bytes) != B_OK
		|| !ptr || bytes != int32(sizeof(GopExit)) || message.ContentSize() < bytes)
		return -1;
	const uintptr_t start = reinterpret_cast<uintptr_t>(message.Buffer());
	const uintptr_t at = reinterpret_cast<uintptr_t>(ptr);
	if (at < start || at - start > uintptr_t(message.ContentSize() - bytes))
		return -1;
	return int32(at - start);
}

template<typename Frame>
inline bool importedGop(const KMessage& message, const Inventory& inventory,
	const Frame& frame)
{
	KMessageField field;
	int records = 0, maps = 0;
	status_t status;
	while ((status = message.GetNextField(&field)) == B_OK) {
		if (!strcmp(field.Name(), kGopExitField))
			++records;
		if (!strcmp(field.Name(), kField))
			++maps;
	}
	if (status != B_NAME_NOT_FOUND || records != 1 || maps != 1)
		return false;

	const int32 offset = gopSlotOffset(message);
	if (offset < 0)
		return false;
	// KMessage payloads can be 4-byte aligned.
	GopExit record;
	memcpy(&record, static_cast<const uint8_t*>(message.Buffer()) + offset,
		sizeof(record));
	return record.exited == kGopExited && valid(inventory)
		&& record.reservations == inventory.count && matchesGop(record, frame);
}

} // namespace n150_efi
#endif
