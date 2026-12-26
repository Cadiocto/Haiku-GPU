// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_GGTT_GATE_H
#define RENKU_CP37D_GGTT_GATE_H
#include <KernelExport.h>
#include <boot_item.h>
#include "ScanoutGate.h"

namespace n150_copy {
inline const n150_ggtt_gate* ggttGate()
{
    size_t n=0;
    const auto* g=static_cast<const n150_ggtt_gate*>(get_boot_item(RENKU_GGTT_GATE_ITEM,&n));
    return g && n==sizeof(*g) && g->version==1 && g->size==n && g->permit && g->map
        ? g : nullptr;
}
inline bool ggttPermit(uint64_t e,uint64_t physical)
{
    const auto* g=ggttGate();
    return g && g->permit(e,physical);
}
inline area_id ggttMap(uint64_t e,uint64_t physical,void** cpu)
{
    const auto* g=ggttGate();
    if (!cpu) return B_BAD_VALUE;
    *cpu=nullptr;
    return g ? g->map(e,physical,cpu) : B_NOT_ALLOWED;
}
}
#endif
