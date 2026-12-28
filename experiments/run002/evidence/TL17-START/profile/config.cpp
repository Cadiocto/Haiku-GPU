// SPDX-License-Identifier: MIT
// RAM-only fixture for the functions extracted by config.sh.
#include <cassert>
#include <cstdio>
#include <cstdint>
#include "PciLeaseState.h"
using uint8=uint8_t;
using uint16=uint16_t;
constexpr int B_OK=0,PCI_cap_id_pm=1,PCI_pm_status=4,PCI_command=4;
static int sN150ConfigLock;
struct InterruptsSpinLocker { explicit InterruptsSpinLocker(int&) {} };
static n150_copy::PciLeaseState sN150Config;
static uint32_t mem[64]{};
static unsigned reads,ecam,capabilities,finds,resolves;
struct ModelEcam {
    uint32_t operator[](unsigned i) const {
        assert(i<64); ++ecam;
        return mem[i];
    }
    explicit operator bool() const { return true; }
};
static ModelEcam sN150Ecam;
struct Device { Device* parent; };
struct Bus {
    Device root{nullptr},gpu{&root};
    int ResolveVirtualBus(int id,uint8* d,uint8* b) {
        assert(!id); ++resolves; *d=*b=0; return 0;
    }
    Device* FindDevice(uint8 d,uint8 b,uint8 slot,uint8 f) {
        assert(!d && !b && slot==2 && !f); ++finds; return &gpu;
    }
    int FindCapability(Device* dev,int id,uint8* offset) {
        assert(dev==&gpu && id==PCI_cap_id_pm); ++capabilities; *offset=0x70; return 0;
    }
    uint32_t ReadConfig(Device* dev,uint16 offset,uint8 size) {
        assert(dev==&gpu && !(offset&3) && offset/4<64 && (size==2 || size==4));
        ++reads;
        return mem[offset/4] & (size==2 ? 0xffffu:UINT32_MAX);
    }
} bus;
static Bus* gPCI=&bus;
#include "sample.inc"
int main() {
    mem[0]=0x46d48086; mem[1]=6; mem[2]=0x03000000; mem[4]=0x10000004;
    mem[6]=0x20000004; mem[11]=0x80391e50; mem[0x70/4]=PCI_cap_id_pm;
    uint64_t id=0;
    n150_copy::PciConfig a{},b{};
    assert(n150SampleConfig(a) && n150SampleConfig(b) && sN150Config.acquire(a,b,id));
    reads=ecam=capabilities=finds=resolves=0;
    assert(n150CheckConfig(id));
    assert(reads==24 && ecam==26 && capabilities==2 && finds==2 && resolves==2);
    printf("MODEL one successful check: ReadConfig=%u ECAM=%u FindCapability=%u FindDevice=%u ResolveVirtualBus=%u\n",
        reads,ecam,capabilities,finds,resolves);
    mem[0x50/4]=1;
    assert(!n150CheckConfig(id));
    mem[0x50/4]=0;
    assert(!n150CheckConfig(id) && !sN150Config.release(id));
    puts("PASS changed configuration stays rejected. Local RAM only.");
}
