# SPDX-License-Identifier: MIT
# Interleaved 1080p AVC with reordering and 48 kHz stereo linear PCM.
duration=${N150_TIMELINE_SECONDS:-12}
[[ $duration =~ ^([4-9]|[1-5][0-9]|60)$ ]] || { echo "Expected 4-60 whole seconds" >&2; exit 2; }
if [[ ${N150_TIMELINE_O2:-0} == 1 ]]; then
    readelf -Wsd player worker plugin.so renku_iHD_drv_video.so > timing-elf.txt
    if grep -E 'NEEDED.*lib(asan|ubsan)\.|UND[[:space:]]+__(asan|ubsan)_' timing-elf.txt; then exit 1; fi
    echo "TIMELINE_BUILD FFmpeg=$version O2=1 ASAN=0 UBSAN=0"
else
    echo "TIMELINE_BUILD FFmpeg=$version O2=1 ASAN=${N150_GL_ASAN:-0} UBSAN=1"
fi
touch window hd timeline
for rate in 24 30; do
    rm -f audio.csv video.csv decoded.csv published.csv rendered.raw
    ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate="$rate":duration="$duration" \
        -f lavfi -i sine=frequency=997:sample_rate=48000:duration="$duration" -map 0:v -map 1:a \
        -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
        -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 2 \
        -g "$rate" -keyint_min "$rate" -sc_threshold 0 -colorspace bt709 -color_trc bt709 -color_range tv \
        -color_primaries bt709 -c:a pcm_s16le -ac 2 timeline.mkv
    ffmpeg -v error -xerror -nostdin -y -threads 1 -i timeline.mkv -map 0:a -f s16le reference.raw
    N150_TIMELINE_FPS="$rate" N150_TIMELINE="$duration" N150_WINDOW=1 ./player timeline.mkv h264 8 | tee timeline.log
    cmp reference.raw pcm.raw
    python3 -B "$tests/timeline.py" "$duration" "$rate"
done
rm window hd timeline
