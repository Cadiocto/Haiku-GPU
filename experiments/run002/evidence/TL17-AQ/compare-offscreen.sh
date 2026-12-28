#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from a fresh checkout. The fixture and patched drawing implementations
# come from the selected revision. No device file is opened on the host.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
case "${1:-}" in before|after) ;; *) echo "usage: $0 before|after"; exit 2 ;; esac
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
m=tests/run002-m2-desktop
python3 -B "$m/emit.py" "$work"
sed 's@#include "../run002-m2-desktop/faults.inc"@#include "offscreen.inc"@' \
    tests/run002-tiled/renderer.cpp > "$work/renderer.cpp"
cat >"$work/offscreen.inc" <<'CPP'
static void m2Faults()
{
    constexpr unsigned w=1920,h=1200,p=4*w;
    Bytes logical(p*h);
    for (unsigned i=0;i<w*h;++i) {
        const uint32_t v=0xff000000u|i;
        memcpy(logical.data()+i*4,&v,4);
    }
    const auto frozen=logical;
    BRect touched{1,2,3,4};
    const auto success=n150_try_offscreen_copy(logical.data(),logical.size(),w,h,p,
        B_RGB32,{0,0,w-2,h-2},1,1,touched);
    using U=unsigned long long;
    const auto& m=m2meter::total;
    printf("OFFSCREEN 1919x1199 success=%d attempts=%u controls=%llu upload_B=%llu read_B=%llu\n",
        int(success),attempts,U(m.controls),U(m.upload),U(m.download));
#ifdef BASELINE
    assert(success && attempts==1140 && m.controls==10207);
    for (unsigned y=1;y<h;++y)
        assert(!memcmp(logical.data()+y*p+4,frozen.data()+(y-1)*p,p-4));
#else
    assert(!success && !opens && !attempts && !m.controls && frozen==logical);
    assert(touched.left==1 && touched.top==2 && touched.right==3 && touched.bottom==4);
#endif
    clean();
}
CPP
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -pthread -fsanitize=undefined
    -fno-sanitize-recover=all -Itests/run002-mock -Itests/run002-buffer-lab -Itests/run002-tiled
    -I"$base" -I"$base/render" -I"$base/kernel" -I"$base/app_server" -I"$work")
if [[ $1 == before ]]; then flags+=(-DBASELINE); fi
"${CXX:-g++}" "${flags[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
"${CXX:-g++}" "${flags[@]}" -DTL16_DESKTOP "$work/renderer.cpp" "$m/service.cpp" "$m/bench.cpp" \
    "$work/driver.o" "$base"/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp \
    "$base"/app_server/{N150RenderAdapter,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=malloc -o "$work/check"
"$work/check" --m2-faults
