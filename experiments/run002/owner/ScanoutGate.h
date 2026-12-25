// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_SCANOUT_GATE_H
#define RENKU_CP37D_SCANOUT_GATE_H
#include <stdint.h>
#define RENKU_SCANOUT_GATE_ITEM "renku/n150/scanout-gate/v3"
enum n150_gate_result : int32_t {
    N150_GATE_OK=0, N150_GATE_WRITER=1, N150_GATE_ALIAS=2,
    N150_GATE_LOST=3, N150_GATE_UNAVAILABLE=4, N150_GATE_BUSY=5, N150_GATE_RETURNED_REVOKED=6
};
// Only the locked, normalized GGTT inventory (ScanoutGgtt.h).
// Coordinates remain unqualified until confirm() after a verified TES-off
// handoff. No device addresses are inferred from the BAR2 aperture.
struct n150_gate_range { uint64_t start,bytes; };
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
};
#endif
