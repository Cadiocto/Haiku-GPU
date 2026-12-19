// SPDX-License-Identifier: MIT
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <vm/vm.h>
#include "N150Layout.h"
#include "N150Panel.h"

static bool
is_n150_panel(intel_info* info)
{
	const pci_info& p = *info->pci;
	return n150_board(p.device_id, p.u.h0.subsystem_vendor_id, p.u.h0.subsystem_id);
}

static void
n150_bar(const pci_info& p, int index, uint64& address, uint64& size)
{
	address = p.u.h0.base_registers[index];
	size = p.u.h0.base_register_sizes[index];
	if ((p.u.h0.base_register_flags[index] & PCI_address_type) == PCI_address_type_64) {
		address |= (uint64)p.u.h0.base_registers[index + 1] << 32;
		size |= (uint64)p.u.h0.base_register_sizes[index + 1] << 32;
	}
}

static status_t
n150_open(intel_info* info)
{
	// Keep firmware GGTT mappings intact. Do not initialize GART, rings,
	// interrupts or display power domains on this path.
	size_t length = 0;
	const frame_buffer_boot_info* fb = (const frame_buffer_boot_info*)
		get_boot_item(FRAME_BUFFER_BOOT_INFO, &length);
	if (!fb || length < sizeof(*fb) || fb->area < 0) {
		ERROR("N150: no valid boot framebuffer record\n");
		return B_BAD_DATA;
	}
	uint64 bar, size, mmio, mmioSize;
	n150_bar(*info->pci, 2, bar, size);
	n150_bar(*info->pci, 0, mmio, mmioSize);
	ERROR("N150: GOP %dx%d depth=%d stride=%d\n", (int)fb->width,
		(int)fb->height, (int)fb->depth, (int)fb->bytes_per_row);
	if (!n150_layout(fb->width, fb->height, fb->depth, fb->bytes_per_row,
			bar, size, fb->physical_frame_buffer) || !mmio || mmioSize < 0x74000) {
		ERROR("N150: unsupported boot layout or BAR bounds\n");
		return B_UNSUPPORTED;
	}

	area_info original;
	if (get_area_info(fb->area, &original) != B_OK
		|| (addr_t)original.address != fb->frame_buffer
		|| original.size < (size_t)fb->bytes_per_row * fb->height) {
		ERROR("N150: boot mapping missing or too small\n");
		return B_BAD_DATA;
	}

	void* regs = NULL;
	area_id temp = map_physical_memory("N150 plane check", mmio + 0x70000,
		0x4000, B_ANY_KERNEL_ADDRESS, B_KERNEL_READ_AREA, &regs);
	if (temp < B_OK)
		return temp;
	int enabled = 0, match = -1;
	for (int i = 0; i < 4; i++) {
		volatile const uint32* p = (volatile const uint32*)((uint8*)regs
			+ i * INTEL_DISPLAY_OFFSET + 0x180);
		const uint32 ctl = p[0];
		if (ctl == 0xffffffffU || (ctl & 0x80000000U) == 0)
			continue;
		enabled++;
		const uint32 pitch = p[2], pos = p[3], dim = p[4], surf = p[7], off = p[9];
		ERROR("N150: pipe=%d ctl=%08x pitch64=%u size=%08x pos=%08x off=%08x surfaceMatch=%d\n",
			i, (unsigned)ctl, (unsigned)pitch, (unsigned)dim, (unsigned)pos,
			(unsigned)off, surf == fb->physical_frame_buffer - bar);
		if (n150_plane(ctl, pitch, pos, dim, surf, off,
				fb->physical_frame_buffer - bar, fb->bytes_per_row)
			&& p[0] == ctl && p[2] == pitch && p[3] == pos && p[4] == dim
			&& p[7] == surf && p[9] == off)
			match = i;
	}
	delete_area(temp);
	if (enabled != 1 || match < 0) {
		ERROR("N150: no unique compatible Intel primary plane\n");
		return B_UNSUPPORTED;
	}
	void* mapping = NULL;
	area_id area = map_physical_memory("N150 firmware scanout",
		fb->physical_frame_buffer, (size_t)fb->bytes_per_row * fb->height,
		B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY,
		B_READ_AREA | B_WRITE_AREA, &mapping);
	if (area < 0)
		return area;
	info->panel_area = area;
	info->panel_stride = fb->bytes_per_row;
	ERROR("N150: preserved Intel scanout pipe=%d, mode locked\n", match);
	return B_OK;
}

static status_t
n150_clone(intel_info* info, void* buffer, size_t length)
{
	if (length != sizeof(n150_mapping))
		return B_BAD_VALUE;
	void* address = NULL;
	n150_mapping map = {};
	map.stride = info->panel_stride;
	map.area = vm_clone_area(B_CURRENT_TEAM, "N150 scanout", &address,
		B_ANY_ADDRESS, B_READ_AREA | B_WRITE_AREA, 0, info->panel_area, true);
	if (map.area < B_OK)
		return map.area;
	status_t result = user_memcpy(buffer, &map, sizeof(map));
	if (result != B_OK)
		delete_area(map.area);
	return result;
}
