// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RAM_PANEL_ABI
#define RENKU_RUN002_RAM_PANEL_ABI
#include <stdint.h>
#include <Drivers.h>
// For the staged RAM-only candidate and its app_server. Never takes
// addresses, team IDs, area numbers, device registers or GPU commands.
namespace n150_panel {
enum : uint32_t {
    Query=B_DEVICE_OP_CODES_END+0x159, Publish, Start, Stop
};
enum : uint32_t { Version=1, Cpu=1, Online=2, Returned=3 };
struct State {
    uint32_t version, phase;
    uint64_t generation, completed;
    int32_t cloneStatus, startStatus, bindStatus, stopStatus, resumeStatus;
    uint32_t reserved;
};
struct Request {
    uint64_t generation, sequence;
    uint32_t x, y, width, height;
};
static_assert(sizeof(State)==48 && sizeof(Request)==32, "RAM panel ABI mismatch");
} // namespace n150_panel
#endif
