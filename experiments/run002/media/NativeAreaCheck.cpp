// SPDX-License-Identifier: MIT
// User-space RenkuOS component smoke test. No display, driver, ffmpeg or
// device nodes are needed. Exercise real areas and ports on a native boot.
#include "Run002ForkAreas.h"
#include <stdio.h>

namespace {
using namespace n150_ipc;

Frame format(unsigned g,unsigned serial)
{
    Frame f{};
    f.tag={g,serial,(serial-1)*33333u};
    f.abi=version;
    f.matrix=g==1 ? 601 : 709;
    f.format=g==1 ? nv12 : p010;
    f.width=1920;
    f.height=1088;
    f.yPitch=f.width*g;
    f.uvPitch=f.yPitch+64;
    f.bytes=sizeof(Frame)+f.height*f.yPitch+f.height/2*f.uvPitch;
    f.top=serial;
    f.bottom=8-serial;
    f.left=3;
    f.right=5;
    return f;
}

uint8_t sample(unsigned x,unsigned y,unsigned serial,bool chroma,bool ten)
{
    const unsigned seed=(chroma?127u:31u)+serial*47u+y*11u;
    if (!ten) return uint8_t(seed+x);
    const unsigned word=((seed+x/2)&1023u)<<6;
    return uint8_t(x&1 ? word>>8 : word);
}

bool produce(const area::Endpoint& port)
{
    Order order;
    for (unsigned g=1;g<=2;++g) {
        if (!order.begin(g) || order.begin(g)) return false;
        for (unsigned n=1;n<=3;++n) {
            area::Object object;
            const auto f=format(g,n);
            if (!object.make(f,[&](uint8_t* y,uint8_t* uv) {
                for (unsigned row=0;row<f.height*3/2;++row) {
                    const bool c=row>=f.height;
                    auto* dest=c ? uv+(row-f.height)*f.uvPitch : y+row*f.yPitch;
                    for (unsigned x=0;x<f.width*g;++x)
                        dest[x]=sample(x,row,n,c,g==2);
                }
                return true;
            }) || object.pixels() || !object.publish(port,order,system_time()+5000000)
                || order.busy() || order.take(f.tag)) return false;
        }
    }
    return true;
}

bool consume(const area::Endpoint& port)
{
    Order order;
    for (unsigned g=1;g<=2;++g) {
        if (!order.begin(g)) return false;
        for (unsigned n=1;n<=3;++n) {
            area::Object object;
            const auto expected=format(g,n);
            if (object.pixels() || !object.acquire(port,order,system_time()+5000000)
                || memcmp(&object.frame(),&expected,sizeof(expected)) || !object.pixels()
                || order.begin(g+1)) return false;
            const auto& f=object.frame();
            const auto& l=object.layout();
            auto stale=f.tag;
            --stale.serial;
            if (object.release(order,stale,system_time()+5000000)) return false;
            for (unsigned row=0;row<f.height*3/2;++row) {
                const bool c=row>=f.height;
                const auto* src=object.pixels()+(c ? l.uvOffset+(row-f.height)*l.uvPitch
                                                   : l.yOffset+row*l.yPitch);
                for (unsigned x=0;x<(c?l.uvPitch:l.yPitch);++x) {
                    const auto value=x<f.width*g ? sample(x,row,n,c,g==2) : 0;
                    if (src[x]!=value) return false;
                }
            }
            if (!object.release(order,f.tag,system_time()+5000000) || object.pixels()
                || object.release(order,f.tag,system_time()+5000000) || order.busy())
                return false;
        }
    }
    return true;
}
}

int main()
{
    if (!n150_ipc::area::runPair(produce,consume)) {
        fputs("FAIL N150 area IPC\n",stderr);
        return 1;
    }
    puts("PASS N150 area IPC teams=2 generations=2 frames=6 NV12=3 P010=3 "
         "storage=1920x1088 crop=1912x1080 GPU=NOT_RUN");
    return 0;
}
