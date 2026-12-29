# SPDX-License-Identifier: MIT
# Bound the CPU reference cache to one closed GOP; use a continuous
# interleaved stereo track and a fresh PTS for every compressed picture.
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate="$rate":duration=1 \
    -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
    -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 0 -threads 2 \
    -g "$rate" -keyint_min "$rate" -sc_threshold 0 -colorspace bt709 -color_trc bt709 -color_range tv \
    -color_primaries bt709 -video_track_timescale 90000 unit.mp4
ffmpeg -v error -xerror -nostdin -y -stream_loop "$((duration-1))" -i unit.mp4 \
    -f lavfi -i sine=frequency=997:sample_rate=48000:duration="$duration" -map 0:v -map 1:a \
    -c:v copy -c:a pcm_s16le -ac 2 timeline.mkv
ffmpeg -v error -xerror -nostdin -y -threads 1 -i unit.mp4 -pix_fmt nv12 -threads 1 -f rawvideo unit.raw
