// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_GATE_KERNEL_H
#define RENKU_CP37D_GATE_KERNEL_H
#include <KernelExport.h>
#include <kernel.h>
#include <interrupts.h>
#include <thread.h>
#define N150_GATE_KERNEL
#include "N150GateCore.h"

namespace n150_gate {
// Kernel-only, defined by vm.cpp. No new import for any driver.
area_id mapConsole(phys_addr_t start, size_t size, void** address);

// Only an individual glyph, scanline or splash icon strip. This is separate
// from Writer, whose lifetime includes cursor state and an entire fill.
// In particular no IRQ pin spans a wait, a mode change, or a GPU lease.
class StoreSpan {
    cpu_status fStatus;
public:
    StoreSpan() : fStatus(enabled() ? disable_interrupts() : 0) {}
    ~StoreSpan()
    {
        if (enabled()) {
            asm volatile("sfence" ::: "memory");
            restore_interrupts(fStatus);
        }
    }
};

// Keep the last 16 KiB of diverted screen text in the kernel for diagnosis.
// Serial and syslog retain their existing paths. No lock, replay of stale
// geometry, allocation or recursive dprintf, including on nested panic.
struct Transcript {
    uint64_t count;
    uint8_t bytes[16384];
};
#ifdef N150_GATE_DEFINE
Transcript transcript={};
#else
extern Transcript transcript;
#endif
inline bool divert(const char* text)
{
    if (!enabled() || !(sample()&(Closed|Writing))) return false;
    for (;*text;++text) {
        uint64_t slot=__atomic_fetch_add(&transcript.count,1,__ATOMIC_RELAXED);
        set(transcript.bytes[slot%sizeof(transcript.bytes)],uint8_t(*text));
    }
    return true;
}

// The VM calls this *under* the address-space lock, before allocating a
// cache or inserting any mapping. The only writable mapping is constructed
// through mapConsole(). No name match or driver-supplied "trusted" bit.
class DeviceMap {
    bool fConsole, fReserved;
    unsigned fSlot;
public:
    DeviceMap(): fConsole(false),fReserved(false),fSlot(kGgttSlots) {}
    ~DeviceMap() { if (fReserved) clear(Changing); }
    bool allow(bool console,bool kernel,bool wired,uint64_t pa,uint64_t size,
        uint32_t spec,uint32_t protection,unsigned slot)
    {
        if (slot!=kGgttSlots) {
            if (console || !kernel || wired || !activeGgttSlot(slot,pa)
                || spec!=(B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY)) return false;
            const bool ro=inventorySlot(slot);
            if (size!=(ro ? state.ggtt.seal.bytes:4096)
                || protection!=uint32_t(ro ? B_KERNEL_READ_AREA
                    : B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA)) return false;
            fSlot=slot;
            return true;
        }
        // vm_map_physical_memory adds the page offset *before* rounding.
        // An unaligned zero-length request can still map one whole page.
        if (!size && overlaps(pa,1)) return false;
        if (!overlaps(pa,size)) return !console && observePhysical(pa,size);
        if (!kernel || wired || !exact(pa,size)
            || spec!=(B_ANY_KERNEL_ADDRESS|B_WRITE_COMBINING_MEMORY)
            || protection!=uint32_t(B_KERNEL_READ_AREA|(console?B_KERNEL_WRITE_AREA:0))
            || !beginChange()) return false;
        fReserved=true;
        fConsole=console;
        if (console) return get(state.gop)<0 && get(state.panel)<0;
        return get(state.gop)>=0 && get(state.panel)<0;
    }
    bool commit(int32_t id) {
        if (fSlot!=kGgttSlots) return publishGgttArea(fSlot,id);
        return !fReserved || mapped(fConsole,id);
    }
};
} // namespace n150_gate
#endif
