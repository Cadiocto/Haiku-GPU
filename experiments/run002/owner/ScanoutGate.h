// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_SCANOUT_GATE_H
#define RENKU_CP37D_SCANOUT_GATE_H
#include <stdint.h>
// Separate kernel-private service. The scanout v3 and public result ABIs
// do not carry a page address or a writable mapping.
#define RENKU_GGTT_GATE_ITEM "renku/n150/ggtt-gate/v4"
// Exact per-generation VAs, in DMA order. Originals remain kernel-private. No addresses in reports.
enum n150_va_status : uint32_t {
    N150_VA_NONE, N150_VA_NO_OWNER, N150_VA_RESERVED, N150_VA_UNAVAILABLE,
    N150_VA_UNSTABLE, N150_VA_NO_CONTEXT, N150_VA_NO_AUX, N150_VA_BUDGET,
    N150_VA_LOST, N150_VA_ISSUED
};
struct n150_va_scan {
    uint32_t zero, invalid, present, guard, excluded, repeated, maxRepeat;
    uint32_t finalFree, finalSpan, replaced, unstable, unavailable, finalZero, guardZero;
};
struct n150_va_ticket {
    uint64_t epoch, serial;
    uint32_t inventory, eligible;
    uint16_t index, slots[7];
    n150_va_status status;
    // x86_64 v2 tail padding. Positive on timed grants only.
    uint32_t remainingUs;
    uint64_t original[7];
    n150_va_scan scan;
};
static_assert(sizeof(n150_va_ticket)==160);
static_assert(__builtin_offsetof(n150_va_ticket,remainingUs)==44);
enum n150_va_op : uint32_t { N150_VA_CLAIM, N150_VA_HOLDS, N150_VA_RETURN, N150_VA_NEIGHBOURS };
struct n150_gate_range { uint64_t start,bytes; };
struct n150_ggtt_gate {
    uint32_t version,size;
    bool (*permit)(uint64_t epoch,uint64_t ptePhysical);
    int32_t (*map)(uint64_t epoch,uint64_t ptePhysical,void** cpu);
    bool (*bind)(uint64_t epoch,uint64_t bar0,uint32_t ggc)=nullptr;
    bool (*allocate)(uint64_t,uint64_t,n150_va_ticket*)=nullptr;
    bool (*control)(const n150_va_ticket*,n150_va_op)=nullptr;
    int32_t (*attach)(const n150_va_ticket*,void**)=nullptr;
    int32_t (*detach)(const n150_va_ticket*,int32_t)=nullptr;
    bool (*takeover)(uint64_t epoch,uint64_t bar,uint32_t ggc,n150_gate_range aperture,
        n150_gate_range stolen,n150_gate_range primary,uint32_t engines)=nullptr;
};
static_assert(sizeof(n150_ggtt_gate)==72);
static_assert(__builtin_offsetof(n150_ggtt_gate,allocate)==32);
#ifdef N150_DESKTOP_SESSION
#define RENKU_SCANOUT_GATE_ITEM "renku/n150/scanout-gate/v4"
// Separate kernel-only RAM transport. No variant of the scanout grant
// exposes the console's writable mapping or the private snapshot.
#define RENKU_CPU_DISPLAY_ITEM "renku/n150/cpu-display/v2"
struct n150_cpu_binding {
    uint64_t publisher, generation;
    int32_t panel, team;
};
struct n150_cpu_update {
    n150_cpu_binding binding;
    uint64_t sequence;
    uint32_t count;
    struct Rect { uint32_t x,y,width,height; } rect[4];
};
struct n150_cpu_display {
    uint32_t version,size;
    // The display owner supplies identity, not an ioctl payload. Only
    // the anonymous staging area ID is returned to the kernel caller.
    int32_t (*open)(const n150_cpu_binding&,int32_t*);
    int32_t (*publish)(const n150_cpu_update&);
    int32_t (*pause)(const n150_cpu_binding&);
    int32_t (*resume)(const n150_cpu_binding&,uint64_t,uint64_t,uint64_t);
    int32_t (*close)(const n150_cpu_binding&);
    // Only the resident owner calls this after its startup BLT.
    int32_t (*activate)(const n150_cpu_binding&,uint64_t token,uint64_t epoch);
};
constexpr uint32_t kN150ScanoutVersion=4;
#else
#define RENKU_SCANOUT_GATE_ITEM "renku/n150/scanout-gate/v3"
constexpr uint32_t kN150ScanoutVersion=3;
#endif
enum n150_gate_result : int32_t {
    N150_GATE_OK=0, N150_GATE_WRITER=1, N150_GATE_ALIAS=2,
    N150_GATE_LOST=3, N150_GATE_UNAVAILABLE=4, N150_GATE_BUSY=5, N150_GATE_RETURNED_REVOKED=6
};
// Only the locked, normalized GGTT inventory (ScanoutGgtt.h).
// Coordinates remain unqualified until confirm() after a verified TES-off
// handoff. No device addresses are inferred from the BAR2 aperture.
struct n150_gate_backing {
    uint32_t count;
    n150_gate_range ranges[58];
    // Deny alternate GGTT views via other offsets of the mappable BAR.
    n150_gate_range aperture;
};
// Static kernel-owned boot item. No mutable user storage. A failed
// acquire grants nothing. An unconfirmed finish keeps the aperture closed.
struct n150_scanout_gate {
    uint32_t version,size;
    int32_t (*acquire)(uint64_t publisher,uint64_t epoch,uint64_t physical,
        uint64_t bytes,int32_t gopArea,int32_t panelArea,
        const n150_gate_backing* backing,uint64_t* token);
    int32_t (*confirm)(uint64_t token,const n150_gate_backing* backing);
    int32_t (*check)(uint64_t token,bool recovery);
    int32_t (*enter)(uint64_t token,bool recovery);
    int32_t (*leave)(uint64_t token,bool recovery);
    int32_t (*finish)(uint64_t token);
    int32_t (*share)(int32_t panelArea);
#ifdef N150_DESKTOP_SESSION
    int32_t (*present)(uint64_t publisher,uint64_t epoch,uint64_t token,int32_t panel);
#endif
};
#endif
