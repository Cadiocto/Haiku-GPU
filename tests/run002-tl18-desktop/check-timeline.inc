# SPDX-License-Identifier: MIT
# Interleaved 1080p AVC and 48 kHz stereo linear PCM.
duration=${N150_TIMELINE_SECONDS:-12}
[[ $duration =~ ^([4-9]|[1-5][0-9]|60)$ ]] || { echo "Expected 4-60 whole seconds" >&2; exit 2; }
if [[ ${N150_TIMELINE_O2:-0} == 1 ]]; then
    readelf -Wsd player worker plugin.so renku_iHD_drv_video.so > timing-elf.txt
    if grep -E 'NEEDED.*lib(asan|ubsan)\.|UND[[:space:]]+__(asan|ubsan)_' timing-elf.txt; then exit 1; fi
    build="TIMELINE_BUILD FFmpeg=$version O2=1 ASAN=0 UBSAN=0"
else
    build="TIMELINE_BUILD FFmpeg=$version O2=1 ASAN=${N150_GL_ASAN:-0} UBSAN=1"
fi
echo "$build"
touch window hd timeline
rates=(24 30)
if [[ ${N150_TIMELINE_SOAK:-0} == 1 ]]; then
    (( duration >= 45 )) || { echo "Expected at least 45 seconds for soak" >&2; exit 2; }
    case ${N150_SOAK_FPS:-both} in
        both) rates=(30 24);;
        all) rates=(24 30 60);;
        60|30|24) rates=("$N150_SOAK_FPS");;
        *) echo "Expected 24, 30, 60, both or all" >&2; exit 2;;
    esac
    touch soak
else
    unset N150_TIMELINE_SOAK
fi
for rate in "${rates[@]}"; do
    rm -f audio.csv video.csv decoded.csv published.csv worker.csv rendered.raw
    if [[ -f soak ]]; then
        source "$tests/soak-clip.inc"
    else
        ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate="$rate":duration="$duration" \
            -f lavfi -i sine=frequency=997:sample_rate=48000:duration="$duration" -map 0:v -map 1:a \
            -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
            -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 2 \
            -g "$rate" -keyint_min "$rate" -sc_threshold 0 -colorspace bt709 -color_trc bt709 -color_range tv \
            -color_primaries bt709 -c:a pcm_s16le -ac 2 timeline.mkv
    fi
    ffmpeg -v error -xerror -nostdin -y -threads 1 -i timeline.mkv -map 0:a -f s16le reference.raw
    N150_TIMELINE_FPS="$rate" N150_TIMELINE="$duration" N150_WINDOW=1 ./player timeline.mkv h264 8 | tee timeline.log
    cmp reference.raw pcm.raw
    if [[ -f soak ]]; then
        if [[ -n ${N150_SOAK_REPORT:-} ]]; then
            report="$N150_SOAK_REPORT/$rate"
            mkdir "$report"
            echo "$build" > "$report/build.txt"
            cp video.csv audio.csv decoded.csv published.csv worker.csv timeline.log "$report/"
        fi
        python3 -B "$tests/timeline.py" "$duration" "$rate" --soak | tee soak.txt
        if [[ -n ${N150_SOAK_REPORT:-} ]]; then cp soak.txt "$report/"; fi
    else
        python3 -B "$tests/timeline.py" "$duration" "$rate"
    fi
done
rm -f window hd timeline soak
