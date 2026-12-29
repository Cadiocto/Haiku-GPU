# SPDX-License-Identifier: MIT
# Interleaved 1080p24 AVC with reordering and 48 kHz stereo linear PCM.
duration=${N150_TIMELINE_SECONDS:-12}
[[ $duration =~ ^([4-9]|[1-5][0-9]|60)$ ]] || { echo "Expected 4-60 whole seconds" >&2; exit 2; }
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate=24:duration="$duration" \
    -f lavfi -i sine=frequency=997:sample_rate=48000:duration="$duration" -map 0:v -map 1:a \
    -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
    -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 2 \
    -g 24 -keyint_min 24 -sc_threshold 0 -colorspace bt709 -color_trc bt709 -color_range tv \
    -color_primaries bt709 -c:a pcm_s16le -ac 2 timeline.mkv
ffmpeg -v error -xerror -nostdin -y -threads 1 -i timeline.mkv -map 0:a -f s16le reference.raw
touch window hd timeline
N150_TIMELINE="$duration" N150_WINDOW=1 ./player timeline.mkv h264 8 | tee timeline.log
cmp reference.raw pcm.raw
python3 -B "$tests/timeline.py" "$duration"
rm window hd timeline
