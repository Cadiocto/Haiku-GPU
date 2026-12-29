# SPDX-License-Identifier: MIT
# Sourced by check.sh in its temporary build directory.
core=$(realpath -e "$here/..")
fixture=$(realpath -e "$tests/../run002-vcs-owner")
for item in mhw_vdbox_avp_interface.h mhw_vdbox_avp_g12_X.cpp; do
    case "$item" in
        *.h) sha=4431eb380731539cf871a7a84c5d33b144e96a64 ;;
        *) sha=9209f5ec484e5732d5b3506424fd91d00f0093bd ;;
    esac
    [[ $(git hash-object "$N150_TILE_OWNER_REFERENCE/$item") == "$sha" ]]
done
[[ $(git hash-object "$vdbox/mhw_vdbox_hcp_g12_X.cpp") == 2028af5db06073a71a404eca05d75a0bc21012d9 ]]
python3 "$tests/owner-reference.py" "$N150_TILE_OWNER_REFERENCE" "$vdbox"
kernel=(-std=c++17 -Wall -Wextra -Werror -O2 -I. -I"$fixture" -I"$tests/../run002-mock"
    -I"$core" -DN150_DESKTOP_SESSION -I"$core"/{boot,owner,kernel,render,media}
    -I"$tests/../run002-buffer-lab" -I"$tests/../run002-tiled" -DB_MODULE_INIT=1
    -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1 -isystem "$va" -isystem "$vdbox")
"${CXX:-g++}" "${kernel[@]}" -ffreestanding -fno-exceptions -fno-rtti -mno-red-zone \
    -Wframe-larger-than=768 -c "$tests/owner-free.cpp" -o owner-free.o
# Also compile the otherwise unreachable polling, writeback and submit paths
# with the private model gate so the stack/symbol checks include their bodies.
"${CXX:-g++}" "${kernel[@]}" -ffreestanding -fno-exceptions -fno-rtti -mno-red-zone \
    -DN150_TILE_OWNER_TEST -Wframe-larger-than=768 -c "$tests/owner-free.cpp" -o owner-model.o
nm -u owner-free.o >free-symbols.txt
nm -u owner-model.o >>free-symbols.txt
if grep -E 'user_memcpy|get_module|put_module|malloc|free|__cxa_' free-symbols.txt; then exit 1; fi
echo 'PASS freestanding owner <=768-byte stack frames, no user copy, allocation or registration'
"${CXX:-g++}" "${kernel[@]}" -ffreestanding -fno-exceptions -fno-rtti -mno-red-zone \
    -isystem "$N150_MESA_TABLES" -Wframe-larger-than=768 \
    -c "$tests/session-free.cpp" "$here/NativeTileDefaults.cpp"
nm -u session-free.o NativeTileDefaults.o >session-symbols.txt
if grep -E 'user_memcpy|get_module|put_module|__cxa_' session-symbols.txt; then exit 1; fi
echo 'PASS freestanding file adapter + ANV <=768-byte stack frames, no implicit user copy'
build=("${kernel[@]}" -DN150_TILE_OWNER_TEST -DN150_TILE_WIDTH="$width"
    -DN150_TILE_HEIGHT="$height" -fsanitize=address,undefined
    -fno-sanitize-recover=all -fno-omit-frame-pointer)
"${CXX:-g++}" "${build[@]}" -c "$tests/owner.cpp" "$core/kernel/"{NativeVcsEngine,NativeVtdImage}.cpp
"${CXX:-g++}" "${build[@]}" -DsyncPinnedFrame=syncActualPixels -c "$core/kernel/NativeCache.cpp"
"${CXX:-g++}" "${build[@]}" -isystem "$N150_MESA_TABLES" -c "$here/NativeTileDefaults.cpp"
owner=(owner.o NativeVcsEngine.o NativeVtdImage.o NativeCache.o NativeTileDefaults.o)
