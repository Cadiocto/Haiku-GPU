#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage only the CP37-D disposable checkout. Never touch the boot loader."""
import hashlib
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
INCLUDE = '#include <N150GateKernel.h>\n'


def sub(s, old, new, expected=1):
    if s.count(old) != expected:
        raise SystemExit('GOP anchor mismatch: ' + repr(old))
    return s.replace(old, new)


def prepend(s, function, code):
    pos = s.index('\n' + function + '(')
    pos = s.index('\n{\n', pos) + 3
    return s[:pos] + code + s[pos:]


def console(s):
    # This file is also compiled for _BOOT_MODE. Keep every hook out of it.
    s = sub(s, '#include <vesa_info.h>', INCLUDE + '#include <vesa_info.h>')
    s = sub(s, INCLUDE, INCLUDE + """#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)
#include <team.h>
namespace n150_gate { static n150_cpu_display& cpuService(); }
#endif
""")
    for fn in ('console_move_cursor', 'console_put_glyph', 'console_fill_glyph',
               'console_blit', 'console_clear'):
        s = prepend(s, fn, '''#ifndef _BOOT_MODE
	n150_gate::Writer writer;
	if (!writer.active())
		return;
#endif
''')
    s = prepend(s, 'console_get_size', '''#ifndef _BOOT_MODE
	n150_gate::Writer writer;
	if (!writer.active())
		return B_BUSY;
#endif
''')
    span = '#ifndef _BOOT_MODE\n\tn150_gate::StoreSpan stores;\n#endif\n'
    s = prepend(s, 'render_glyph', span)
    s = prepend(s, 'draw_cursor', span)
    for anchor in ('\t\tmemmove((void*)(sConsole.frame_buffer',
                   '\t\t\t\tfor (int32 x = 0; x < sConsole.width; x++)'):
        s = sub(s, anchor, span + anchor)
    s = sub(s, '\t\tcase 1:\n\t\t\tif (sConsole.depth >= 8)',
            '\t\tcase 1:\n\t\t{\n' + span + '\t\t\tif (sConsole.depth >= 8)')
    s = sub(s, '\t\t\tbreak;\n\t\tdefault:\n\t\t{',
            '\t\t\tbreak;\n\t\t}\n\t\tdefault:\n\t\t{')
    s = sub(s, '''		// Try to restore the boot framebuffer, if we can.
		return frame_buffer_update(sBootInfo.frame_buffer, sBootInfo.width,
			sBootInfo.height, sBootInfo.depth, sBootInfo.bytes_per_row);
	}''', '''		baseAddress = sBootInfo.frame_buffer;
		width = sBootInfo.width;
		height = sBootInfo.height;
		depth = sBootInfo.depth;
		bytesPerRow = sBootInfo.bytes_per_row;
	}
	if (n150_gate::enabled() && sBootInfo.frame_buffer != 0
		&& (baseAddress != sBootInfo.frame_buffer || width != sBootInfo.width
			|| height != sBootInfo.height || depth != sBootInfo.depth
			|| bytesPerRow != sBootInfo.bytes_per_row)) {
		n150_gate::emergency();
		return B_NOT_ALLOWED;
	}''')
    s = prepend(s, 'frame_buffer_update', '''#ifndef _BOOT_MODE
	n150_gate::Writer writer;
	if (!writer.active()) {
		n150_gate::emergency();
		return B_BUSY;
	}
#endif
''')
    s = sub(s, '\tvoid* frameBuffer;', '\tvoid* frameBuffer = NULL;')
    s = sub(s, '\treturn sConsole.frame_buffer != 0;', '''#ifndef _BOOT_MODE
	return __atomic_load_n(&sConsole.frame_buffer, __ATOMIC_ACQUIRE) != 0;
#else
	return sConsole.frame_buffer != 0;
#endif''')
    s = sub(s, '\tsConsole.frame_buffer = baseAddress;', '''#ifndef _BOOT_MODE
	__atomic_store_n(&sConsole.frame_buffer, baseAddress, __ATOMIC_RELEASE);
#else
	sConsole.frame_buffer = baseAddress;
#endif''')
    s = sub(s, 'sConsole.area = map_physical_memory("frame buffer",',
            '''sConsole.area = n150_gate::enabled()
		? n150_gate::mapConsole(args->frame_buffer.physical_buffer.start,
			4800 * 1920, &frameBuffer)
		: map_physical_memory("frame buffer",''')
    s = sub(s, '''	frame_buffer_update((addr_t)frameBuffer, args->frame_buffer.width,
		args->frame_buffer.height, args->frame_buffer.depth,
		args->frame_buffer.bytes_per_row);

	sBootInfo.area''', '''	status_t changed = frame_buffer_update((addr_t)frameBuffer,
		args->frame_buffer.width, args->frame_buffer.height,
		args->frame_buffer.depth, args->frame_buffer.bytes_per_row);
	if (changed != B_OK)
		return changed;

	sBootInfo.area''')
    s = sub(s, '''	add_boot_item(FRAME_BUFFER_BOOT_INFO, &sBootInfo,
		sizeof(frame_buffer_boot_info));''', '''	status_t installed = add_boot_item(FRAME_BUFFER_BOOT_INFO, &sBootInfo,
		sizeof(frame_buffer_boot_info));
	if (installed != B_OK)
		return installed;
	if (n150_gate::enabled()) {
		installed = add_boot_item(RENKU_SCANOUT_GATE_ITEM,
			&n150_gate::sService, sizeof(n150_gate::sService));
		if (installed != B_OK)
			return installed;
		installed = add_boot_item(RENKU_GGTT_GATE_ITEM,
			&n150_gate::sGgttService, sizeof(n150_gate::sGgttService));
		if (installed != B_OK)
			return installed;
#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)
        installed = add_boot_item(RENKU_CPU_DISPLAY_ITEM,
            &n150_gate::cpuService(), sizeof(n150_cpu_display));
        if (installed != B_OK)
            return installed;
#endif
	}''')
    # Console-local store primitives. The separate kernel-only CPU service
    # owns their cursors and the immutable staging copy.
    s += '''
#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)
namespace n150_gate {
struct PassiveCursor {
    uint64_t publisher, generation, completed;
    int32_t panel;
};
struct PassiveFrame {
    uint64_t publisher, generation, sequence;
    unsigned count;
    struct Rect { unsigned x, y, width, height; } rect[4];
};

// Console-local only. Both inputs are kernel owned. The caller must hold
// the cursor exclusively for the publisher lifetime. snapshot is immutable
// wired kernel RAM distinct from the user clone and every device mapping.
// It contains already rotated pixels. Do not pass userspace pointers.
static inline status_t
storeSnapshot(PassiveCursor& owner, const PassiveFrame frame,
    const void* snapshot, size_t bytes, uint64_t locked)
{
    constexpr unsigned pitch = 4800, width = 1200, height = 1920;
    const uintptr_t src = reinterpret_cast<uintptr_t>(snapshot);
    if (!enabled() || gKernelStartup || !are_interrupts_enabled()
        || !owner.publisher || frame.publisher != owner.publisher
        || !owner.generation || frame.generation != owner.generation
        || owner.panel < 0 || !frame.sequence || frame.sequence != owner.completed + 1)
        return B_NOT_ALLOWED;
    if (bytes != pitch * height || !src || (src & 4095)
        || src > UINTPTR_MAX - bytes || IS_USER_ADDRESS(src)
        || IS_USER_ADDRESS(src + bytes - 1) || !frame.count || frame.count > 4)
        return B_BAD_VALUE;
    for (unsigned i = 0; i < frame.count; ++i) {
        const auto& r = frame.rect[i];
        if (!r.width || !r.height || r.x >= width || r.y >= height
            || r.width > width - r.x || r.height > height - r.y)
            return B_BAD_VALUE;
    }
    if (!owner.completed && (frame.count != 1 || frame.rect[0].width != width
            || frame.rect[0].height != height))
        return B_BAD_VALUE;

    const uintptr_t dst = sConsole.frame_buffer;
    if (!dst || (dst & 4095) || dst > UINTPTR_MAX - bytes
        || IS_USER_ADDRESS(dst) || IS_USER_ADDRESS(dst + bytes - 1)
        || (src < dst + bytes && dst < src + bytes)
        || get(state.gop) < 0 || get(state.gop) != sConsole.area
        || sBootInfo.area != sConsole.area || get(state.panel) != owner.panel
        || !exact(sBootInfo.physical_frame_buffer, bytes)
        || sBootInfo.frame_buffer != dst || sConsole.width != 1200
        || sConsole.height != 1920 || sConsole.depth != 32
        || sConsole.bytes_per_pixel != 4 || sConsole.bytes_per_row != 4800)
        return B_NOT_ALLOWED;
    for (unsigned i = 0; i < frame.count; ++i) {
        const auto& r = frame.rect[i];
        for (unsigned row = 0; row < r.height; ++row) {
            const unsigned pos = (r.y + row) * pitch + r.x * 4;
            if (sample() != locked)
                return B_NOT_ALLOWED;
            StoreSpan interval;
            __builtin_memcpy(reinterpret_cast<void*>(dst + pos),
                reinterpret_cast<const void*>(src + pos), r.width * 4);
        }
    }
    // A revocation racing the copy may leave partial pixels. Never
    // acknowledge that frame. No rollback or presentation time is implied.
    if (sample() != locked)
        return B_NOT_ALLOWED;
    owner.completed = frame.sequence;
    return B_OK;
}

static inline status_t
publishSnapshot(PassiveCursor& owner, const PassiveFrame frame,
    const void* snapshot, size_t bytes, uint64_t token, uint64_t epoch)
{
    if (!enabled() || gKernelStartup || !are_interrupts_enabled())
        return B_NOT_ALLOWED;
    // Keep normal passive submission restricted to virgin state. Only
    // a separate owner cursor can resume after FINISH. Never strip bits
    // from the generation word, including Shared, Unknown or Revoked.
    if (token > UINT32_MAX || bool(token) != bool(epoch))
        return B_NOT_ALLOWED;
    const uint64_t generation = token * Generation;
    if (sample() != generation)
        return B_BUSY;
    Writer writer;
    const uint64_t locked = generation | Writing | Changing;
    if (!writer.active() || !replace(generation | Writing, locked))
        return B_BUSY;
    struct EndChange { ~EndChange() { clear(Changing); } } change;
    // A remap could have completed while preparing the private copy.
    // Revalidate the incarnation under Changing, not just its area id.
    if (get(state.ramPublisher) && (get(state.ramPublisher) != owner.publisher
        || get(state.ramPanel) != get(state.panelSerial) || get(state.ramPaused)))
        return B_NOT_ALLOWED;
    if (token && (get(state.returnedToken) != token || !state.holderSerial
        || get(state.panelSerial) != state.holderSerial
        || state.publisher != owner.publisher || state.epoch != epoch
        || (state.ggtt.phase != Ggtt::Idle && state.ggtt.phase != Ggtt::Returned)))
        return B_NOT_ALLOWED;
    return storeSnapshot(owner,frame,snapshot,bytes,locked);
}

static inline status_t
publishPassiveFrame(PassiveCursor& owner, const PassiveFrame frame,
    const void* snapshot, size_t bytes)
{
    return publishSnapshot(owner, frame, snapshot, bytes, 0, 0);
}

// A publisher may arm a return only once per generation and only while
// drained. Use a fresh cursor so the first publication must be full.
struct ReturnedCursor {
    PassiveCursor cursor;
    uint64_t token, epoch;
    bool arm(const PassiveCursor& prior, uint64_t next, uint64_t t, uint64_t e)
    {
        if (!prior.publisher || !prior.generation || !prior.completed || prior.panel < 0
            || next <= prior.generation || !e || !t || t > UINT32_MAX
            || token || epoch || sample() != t * Generation
            || get(state.returnedToken) != t) return false;
        if (!replace(t * Generation, t * Generation | Changing)) return false;
        struct EndArm { ~EndArm() { clear(Changing); } } change;
        if (state.epoch != e || state.publisher != prior.publisher
            || state.holderSerial != get(state.panelSerial)
            || prior.panel != get(state.panel)) return false;
        set(state.ramPaused, false);
        cursor = {prior.publisher, next, 0, prior.panel};
        epoch = e;
        token = t;
        return true;
    }
    status_t publish(const PassiveFrame& frame, const void* snapshot, size_t bytes)
    {
        if (!token || !epoch) return B_NOT_ALLOWED;
        return publishSnapshot(cursor, frame, snapshot, bytes, token, epoch);
    }
};
} // namespace n150_gate
#endif
'''
    s += (HERE / 'N150CpuDisplay.inc').read_text()
    # This dedicated map was committed only after strong WC succeeded.
    # Do not request a second memory-type operation after module startup.
    return prepend(s, 'frame_buffer_console_init_post_modules',
                   """	if (n150_gate::enabled()) {
		return sConsole.area >= 0 && sConsole.area == n150_gate::get(n150_gate::state.gop)
			&& n150_gate::exact(args->frame_buffer.physical_buffer.start, 4800 * 1920)
			&& args->frame_buffer.physical_buffer.size >= 4800 * 1920
			? B_OK : B_NOT_ALLOWED;
	}
""")


def vm(s):
    s = sub(s, '#include "VMAddressSpaceLocking.h"', INCLUDE + '#include "VMAddressSpaceLocking.h"')
    start = s.index('area_id\nvm_map_physical_memory(')
    stop = s.index('/*!\tDon\'t use!', start)
    body = s[start:stop]
    signature = body[:body.index('\n{')]
    body = sub(body, signature, 'static ' + signature.replace(
        'vm_map_physical_memory(', 'map_device_pages(')[:-1] + ', bool console, unsigned ggttSlot)')
    body = sub(body, '\t// if the physical address is somewhat inside a page,',
               '''	n150_gate::DeviceMap gate;
	if (!gate.allow(console, team == VMAddressSpace::KernelID(), alreadyWired,
			physicalAddress, size, addressSpec, protection, ggttSlot))
		return B_NOT_ALLOWED;

	// if the physical address is somewhat inside a page,''')
    body = sub(body, """			map->Map(area->Base() + offset, physicalAddress + offset,
				protection, area->MemoryType(), &reservation);""", """			status = map->Map(area->Base() + offset, physicalAddress + offset,
				protection, area->MemoryType(), &reservation);
			if (status != B_OK)
				break;""")
    body = sub(body, '\t\tvm_page_unreserve_pages(&reservation);',
               """		vm_page_unreserve_pages(&reservation);
		if (status != B_OK) {
			delete_area(locker.AddressSpace(), area, false);
			*_address = NULL;
			return status;
		}""")
    body = sub(body, '\treturn area->id;', '''	if (!gate.commit(area->id)) {
		delete_area(locker.AddressSpace(), area, false);
		return B_NOT_ALLOWED;
	}
	return area->id;''')
    s = s[:start] + body + signature + '''
{
	return map_device_pages(team, name, _address, addressSpec, size,
		protection, physicalAddress, alreadyWired, false, n150_gate::kGgttSlots);
}


area_id
n150_gate::mapConsole(phys_addr_t start, size_t size, void** address)
{
	return map_device_pages(VMAddressSpace::KernelID(), "frame buffer",
		address, B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY, size,
		B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA, start, false, true, n150_gate::kGgttSlots);
}


int32_t
n150_gate::mapGgttPage(unsigned slot, uint64_t pa, void** cpu)
{
	if (!activeGgttSlot(slot, pa))
		return B_NOT_ALLOWED;
	const bool ro = inventorySlot(slot);
	const uint64_t bytes = ro ? state.ggtt.seal.bytes : B_PAGE_SIZE;
	for (uint64_t offset = 0; offset < bytes; offset += B_PAGE_SIZE) {
		const vm_page* page = vm_lookup_page((pa + offset) / B_PAGE_SIZE);
		if (page != NULL && page->State() != PAGE_STATE_UNUSED)
			return B_NOT_ALLOWED;
	}
	return map_device_pages(VMAddressSpace::KernelID(),
		ro ? "n150 GGTT inventory UC" : "n150 leased GGTT UC",
		cpu, B_ANY_KERNEL_ADDRESS | B_UNCACHED_MEMORY,
		bytes,
		ro ? B_KERNEL_READ_AREA : B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA,
		pa, false, false, slot);
}


''' + s[stop:]
    s = sub(s, '\t\tif (vecs[i].base % B_PAGE_SIZE != 0',
            """		if (!n150_gate::observePhysical(vecs[i].base, vecs[i].length)
			|| vecs[i].length > SIZE_MAX - size)
			return B_NOT_ALLOWED;
		if (vecs[i].base % B_PAGE_SIZE != 0""")
    # Recheck the exact value consumed by Map, even if a kernel caller
    # changes a vector between the first pass and the mapping loop.
    s = sub(s, 'while (vecOffset >= vecs[vecIndex].length && vecIndex < vecCount)',
            'while (vecIndex < vecCount && vecOffset >= vecs[vecIndex].length)')
    s = sub(s, """		if (vecIndex >= vecCount)
			break;

		map->Map(area->Base() + offset, vecs[vecIndex].base + vecOffset,
			protection, area->MemoryType(), &reservation);""",
            """		if (vecIndex >= vecCount) {
			status = B_BAD_VALUE;
			break;
		}
		const phys_addr_t base = vecs[vecIndex].base;
		const phys_addr_t pageAddress = base + vecOffset;
		if (pageAddress < base || (pageAddress % B_PAGE_SIZE) != 0
			|| !n150_gate::observePhysical(pageAddress, B_PAGE_SIZE)) {
			status = B_NOT_ALLOWED;
			break;
		}
		status = map->Map(area->Base() + offset, pageAddress,
			protection, area->MemoryType(), &reservation);
		if (status != B_OK)
			break;""")
    s = sub(s, '\tif (_size != NULL)\n\t\t*_size = size;',
            """	if (status != B_OK) {
		delete_area(locker.AddressSpace(), area, false);
		*_address = NULL;
		return status;
	}

	if (_size != NULL)
		*_size = size;""")
    s = sub(s, '\t\tsourceArea->protection |= B_SHARED_AREA;',
            """		if (!n150_gate::canClone(sourceID)
			|| (n150_gate::known(sourceID) && mapping == REGION_PRIVATE_MAP))
			return B_NOT_ALLOWED;
		sourceArea->protection |= B_SHARED_AREA;""")
    s = sub(s, '\tAreaCacheLocker cacheLocker(sourceArea);',
            """	AreaCacheLocker cacheLocker(sourceArea);
	if (!n150_gate::canClone(sourceID))
		return B_NOT_ALLOWED;""")
    # A device clone uses the first PA + size, even if the source came
    # from discontiguous vectors. Qualify the actual new range as well.
    s = sub(s, """			map->Query(sourceArea->Base(), &physicalAddress, &oldProtection);

			map->Unlock();""",
            """			status = map->Query(sourceArea->Base(), &physicalAddress, &oldProtection);
			map->Unlock();
			if (status != B_OK || !(oldProtection & PAGE_PRESENT)
				|| (n150_gate::known(sourceID)
					? (!n150_gate::exact(physicalAddress, newArea->Size())
						|| memoryType != B_WRITE_COMBINING_MEMORY)
					: !n150_gate::observePhysical(physicalAddress, newArea->Size()))) {
				cacheLocker.Unlock();
				delete_area(targetAddressSpace, newArea, false);
				*address = NULL;
				return B_NOT_ALLOWED;
			}""")
    s = sub(s, """				map->Map(newArea->Base() + offset, physicalAddress + offset,
					protection, newArea->MemoryType(), &reservation);""",
            """				status = map->Map(newArea->Base() + offset, physicalAddress + offset,
					protection, newArea->MemoryType(), &reservation);
				if (status != B_OK)
					break;""")
    s = sub(s, """			if (memoryType != 0) {
				status = arch_vm_set_memory_type(newArea, physicalAddress,
					memoryType, NULL);

				// Resetting the same memory type on the same physical memory
				// should always succeed.
				ASSERT_ALWAYS(status == B_OK);
			}""",
            """			if (status == B_OK && memoryType != 0) {
				status = arch_vm_set_memory_type(newArea, physicalAddress,
					memoryType, NULL);
			}
			if (status != B_OK) {
				cacheLocker.Unlock();
				delete_area(targetAddressSpace, newArea, false);
				*address = NULL;
				return status;
			}""")
    s = sub(s, '\tVMCache* cache = vm_area_get_locked_cache(fromArea);',
            """	if (n150_gate::known(areaId)
		&& (n150_gate::ggttSlot(areaId) < n150_gate::kGgttSlots
			|| areaId == n150_gate::get(n150_gate::state.gop)
			|| toCache->type != CACHE_TYPE_NULL))
		return B_NOT_ALLOWED;
	VMCache* cache = vm_area_get_locked_cache(fromArea);""")
    s = sub(s, '\tVMArea* area = NULL;\n\tint32 releaseStoreRefs = 0;',
            """	n150_gate::closeClones(areaId);
	VMArea* area = NULL;
	int32 releaseStoreRefs = 0;""")
    s = sub(s, '\t\tarea->cache_type = cache->type;',
            """		area->cache_type = n150_gate::known(areaId) ? toCache->type : cache->type;""")
    for anchor, key in (
            ('\t// Is the area fully covered?', 'area->id'),
            ('\t\tsharedArea = (source->protection & B_SHARED_AREA) != 0;', 'sourceID'),
            ('\t\tareaTeam = area->address_space->ID();', 'areaID'),
            ('\t// set the memory type of the area and the mapped pages', 'id'),
            ('\t\t// enforce restrictions\n\t\tconst team_id team = team_get_current_team_id();', 'areaID')):
        indent = anchor[:len(anchor) - len(anchor.lstrip())]
        s = sub(s, anchor, indent + 'if (n150_gate::known(' + key + '))\n'
                + indent + '\treturn B_NOT_ALLOWED;\n' + anchor)
    s = sub(s, '\tdelete_area(locker.AddressSpace(), area, false);\n\treturn B_OK;',
            '''	const bool pte = n150_gate::ggttSlot(id) < n150_gate::kGgttSlots;
	if (pte && (!kernel || !n150_gate::canRemoveVa()))
		return B_NOT_ALLOWED;
	const bool panel = !pte && n150_gate::known(id);
	if (panel && (!kernel || id == n150_gate::get(n150_gate::state.gop)
		|| !n150_gate::beginChange(true)))
		return B_NOT_ALLOWED;
	delete_area(locker.AddressSpace(), area, false);
	if (pte)
		n150_gate::removedGgttArea(id);
	if (panel) {
		const bool removed = n150_gate::unmapped(id);
		n150_gate::clear(n150_gate::Changing);
		if (!removed)
			return B_BUSY;
	}
	return B_OK;''')
    for fn, address, length in (
            ('vm_get_physical_page', 'paddr', 'B_PAGE_SIZE'),
            ('vm_get_physical_page_current_cpu', 'paddr', 'B_PAGE_SIZE'),
            ('vm_get_physical_page_debug', 'paddr', 'B_PAGE_SIZE'),
            ('vm_memset_physical', 'address', 'length'),
            ('vm_memcpy_to_physical', 'to', 'length')):
        s = prepend(s, fn, f'\tif (!n150_gate::observePhysical({address}, {length}))\n'
                    '\t\treturn B_NOT_ALLOWED;\n')
    return prepend(s, 'vm_memcpy_physical_page', '''	if (!n150_gate::observePhysical(to, B_PAGE_SIZE)) {
		n150_gate::alias();
		return;
	}
''')


def convert(path, s):
    if path.endswith('/vm.cpp'):
        return vm(s)
    if path.endswith('/frame_buffer_console.cpp'):
        return console(s)
    if path.endswith('/main.cpp'):
        s = sub(s, '#include "vm/VMAnonymousCache.h"',
                '#define N150_GATE_DEFINE\n' + INCLUDE + '#include "vm/VMAnonymousCache.h"')
        return sub(s, '\tsmp_cpu_rendezvous(&sCpuRendezvous2);\n\n\t// do any pre-booting',
                   '''	if (currentCPU == 0 && sKernelArgs.frame_buffer.enabled
		&& sKernelArgs.frame_buffer.width == 1200
		&& sKernelArgs.frame_buffer.height == 1920
		&& sKernelArgs.frame_buffer.depth == 32
		&& sKernelArgs.frame_buffer.bytes_per_row == 4800
		&& sKernelArgs.frame_buffer.physical_buffer.size >= 4800 * 1920)
		n150_gate::init(sKernelArgs.frame_buffer.physical_buffer.start, 4800 * 1920);

	smp_cpu_rendezvous(&sCpuRendezvous2);

	// do any pre-booting''')
    if path.endswith('/boot_splash.cpp'):
        s = sub(s, '#include <boot_splash.h>', INCLUDE + '#include <boot_splash.h>')
        s = prepend(s, 'boot_splash_set_stage', '''	n150_gate::Writer writer;
	if (!writer.active())
		return;
''')
        return sub(s, '\tblit(params, sInfo->depth);',
                   '\tn150_gate::StoreSpan stores;\n\tblit(params, sInfo->depth);')
    if path.endswith('/debug.cpp'):
        s = sub(s, '#include <frame_buffer_console.h>', INCLUDE + '#include <frame_buffer_console.h>')
        # On KDL entry blue_screen_enter may legitimately decline to
        # initialize the screen. Keep debugger text even with serial off.
        s = sub(s, '\t\tblue_screen_puts(string);\n\n\tfor (uint32 i = 0;',
                '''		blue_screen_puts(string);
	else
		n150_gate::divert(string);

	for (uint32 i = 0;''')
        s = sub(s, '\t\tblue_screen_putchar(c);', '''		blue_screen_putchar(c);
	else {
		const char text[] = { c, 0 };
		n150_gate::divert(text);
	}''')
        # Record both real init results outside any console writer or VM
        # lock. An enabled panel must not proceed after a failed check.
        for phase in ('post_vm', 'post_modules'):
            call = f'frame_buffer_console_init_{phase}(args)'
            s = sub(s, '\t' + call + ';', f"""	const status_t n150ConsoleStatus = {call};
	if (n150_gate::enabled()) {{
		if (n150ConsoleStatus != B_OK)
			n150_gate::emergency();
		dprintf("N150_GOP_V3 {phase} status=%d\\n", (int)n150ConsoleStatus);
	}}""")
        return prepend(s, 'kernel_debugger_internal', '\tn150_gate::emergency();\n')
    if path.endswith('/blue_screen.cpp'):
        s = sub(s, '#include <console.h>', INCLUDE + '#include <console.h>')
        s = sub(s, '\tsModule->get_size(&sScreen.columns, &sScreen.rows);',
                '''	if (sModule->get_size(&sScreen.columns, &sScreen.rows) != B_OK)
		return B_BUSY;''')
        s = prepend(s, 'blue_screen_enter',
                    '\tif (n150_gate::enabled() && (n150_gate::sample() & n150_gate::Closed))\n'
                    '\t\treturn B_BUSY;\n')
        s = prepend(s, 'blue_screen_putchar',
                    '\tconst char diverted[] = { c, 0 };\n\tif (n150_gate::divert(diverted))\n\t\treturn;\n')
        return prepend(s, 'blue_screen_puts', '\tif (n150_gate::divert(text))\n\t\treturn;\n')
    if path.endswith(('/framebuffer.cpp', '/vesa.cpp')):
        # The driver may ignore a failed remap and continue with the original
        # GOP ID. Refuse open before shared-area, BIOS and mode setup.
        return sub(s, '\tif (bufferInfo == NULL)\n\t\treturn B_ERROR;',
                   '''	if (bufferInfo == NULL)
		return B_ERROR;
	if (bufferInfo->width == 1200 && bufferInfo->height == 1920
		&& bufferInfo->depth == 32 && bufferInfo->bytes_per_row == 4800)
		return B_NOT_ALLOWED;''')
    raise SystemExit('Unexpected GOP input ' + path)


def stage(root):
    # Compute everything first. No partial transform on source/hash drift.
    outputs = {}
    manifest = (HERE / 'renku-gop-inputs.sha256').read_text().splitlines()
    if len(manifest) != 8 or len({line.split()[1] for line in manifest}) != 8:
        raise SystemExit('GOP manifest requires eight distinct pinned inputs')
    for entry in manifest:
        digest, name = entry.split()
        raw = (root / name).read_bytes()
        if hashlib.sha256(raw).hexdigest() != digest:
            raise SystemExit('GOP input drift: ' + name)
        outputs[root / name] = convert(name, raw.decode()).encode()
    for src in (HERE / 'N150GateCore.h', HERE / 'N150GateKernel.h',
                HERE.parent / 'owner' / 'ScanoutGate.h'):
        dst = root / 'headers/private/kernel' / src.name
        if dst.exists():
            raise SystemExit('GOP header already present: ' + str(dst))
        outputs[dst] = src.read_bytes()
    for path, data in outputs.items():
        path.write_bytes(data)
        print('CP37D_GOP', path.relative_to(root), hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: apply-renku-gop.py DISPOSABLE_RENKUOS_CHECKOUT')
    root = Path(sys.argv[1]).resolve()
    if subprocess.check_output(['git', '-C', str(root), 'rev-parse', 'HEAD'],
                               text=True).strip() != PIN:
        raise SystemExit('GOP transform requires RenkuOS ' + PIN)
    stage(root)
