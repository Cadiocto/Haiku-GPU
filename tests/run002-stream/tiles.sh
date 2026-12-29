# SPDX-License-Identifier: MIT
# Sourced in the disposable FFmpeg 6.1/7.1 VA worker test directory.
# Optional unmodified Intel 24.4.4 Gen12 VDBOX constructor comparison.
intel=()
if [[ -n ${N150_INTEL_TILES:-} ]]; then
    vdbox=$(realpath -e "$N150_INTEL_TILES")
    while read -r sha name; do
        [[ $(git hash-object "$vdbox/$name") == "$sha" ]]
    done <<'PINS'
f38b3f8ca82964c161f1815395a7f7f2939e89f0 mhw_vdbox_avp_hwcmd_g12_X.cpp
abb88b4b5f346b97f25e379942371f24fa0cdd6e mhw_vdbox_avp_hwcmd_g12_X.h
00c2f93e56c077f2fde4e30b3fd57a93276d12b6 mhw_vdbox_hcp_hwcmd_g12_X.cpp
14d17d0269d7cd493b1591aa2130302d3a219361 mhw_vdbox_hcp_hwcmd_g12_X.h
PINS
    intel=(-DRUN002_INTEL_TILE_COMPARE -isystem "$vdbox" "$vdbox"/mhw_vdbox_{avp,hcp}_hwcmd_g12_X.cpp)
fi
tables=()
if [[ -n ${N150_MESA_TABLES:-} ]]; then
    anv=$(realpath -e "$N150_MESA_TABLES")
    while read -r sha name; do
        [[ $(git hash-object "$anv/$name") == "$sha" ]]
    done <<'PINS'
67f8852dd19e9c46699296c18903f97b6e2bd1d4 av1_tables.h
8fe952e92501f0b40fe1a715bb7c737c04484cb4 vp9_tables.h
704bf44c91b79bd4f60482195fca2756ce30994d anv_video.c
PINS
    sed -n '1121,1172p;1201,1285p' "$anv/anv_video.c" >mesa-reference.inc
    # The pinned ANV C functions use byte arithmetic on void*.
    "${CXX:-g++}" "${flags[@]}" -Wno-pointer-arith -Wno-missing-field-initializers \
        -isystem "$anv" -c "$testdir/tables.cpp" -o tables.o
    tables=(-DRUN002_MESA_TABLES tables.o)
fi
"${CXX:-g++}" "${flags[@]}" -no-pie "$testdir/tiles.cpp" "${intel[@]}" "${tables[@]}" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
    ./renku_iHD_drv_video.so "${libs[@]}" -lm -pthread -ldl -o tiles
for bits in 8 10; do
    fmt=yuv420p
    if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
    for codec in av1 vp9; do
        if [[ $codec == av1 ]]; then
            encoder=(libaom-av1 -cpu-used 8 -tiles 2x2)
            if [[ $bits == 10 && ${N150_AV1_SPLIT_GROUPS:-0} == 1 ]]; then
                encoder+=(-aom-params num-tile-groups=2)
            fi
        else
            encoder=(libvpx-vp9 -deadline realtime -speed 8 -tile-columns 1 -tile-rows 1)
        fi
        ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
            -i "testsrc2=size=640x384:rate=30,format=$fmt" -frames:v 6 \
            -c:v "${encoder[@]}" -lag-in-frames 0 -auto-alt-ref 0 -threads 1 -pix_fmt "$fmt" \
            -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
            -fflags +bitexact tiled.mkv
        ./tiles tiled.mkv "$codec" "$bits"
    done
done
