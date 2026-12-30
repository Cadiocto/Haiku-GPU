# SPDX-License-Identifier: MIT
# Supplement the deterministic 256x144 corpus with five larger, real
# elementary streams. No B-frames, no hidden pictures, one worker per
# open, one reusable image per worker. The VLD ioctl is a host fixture.
# 128 crosses the GOP boundary. 2070 exceeds 2046 serials and 4 GiB
# per worker in both layouts. The count is local to this host fixture.
hd_count=${N150_COPY_HD_FRAMES:-16}
case "$hd_count" in 16|128|2070) ;; *) echo 'Expected 16, 128 or 2070 frames' >&2; exit 2 ;; esac
for codec in h264 hevc vp9; do
    for bits in 8 10; do
        fmt=yuv420p
        if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
        case "$codec" in
            h264)
                if [[ $bits == 10 ]]; then continue; fi
                mode=renku-ip-copy
                encoder=(libx264 -profile:v high -bf 0 -refs 1
                    -x264-params ref=1:bframes=0:keyint=120:scenecut=0:weightp=0)
                ;;
            hevc)
                mode=renku-hcp-copy
                encoder=(libx265 -x265-params log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:bframes=0:scenecut=0:open-gop=0:keyint=120)
                ;;
            vp9)
                mode="renku-vp9-$bits-copy"
                encoder=(libvpx-vp9 -deadline realtime -speed 8 -tile-columns 1 -tile-rows 1
                    -lag-in-frames 0 -auto-alt-ref 0)
                ;;
        esac
        ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi \
            -i "testsrc2=size=1920x1080:rate=30,format=$fmt" -frames:v "$hd_count" \
            -c:v "${encoder[@]}" -threads 1 -pix_fmt "$fmt" -fflags +bitexact \
            -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 copy.mkv
        N150_COPY_COUNT="$hd_count" N150_TEST_COPY_CLIP=1 N150_COPY_MODE="$mode" N150_WINDOW=1 \
            ./unexported copy.mkv "$codec" "$bits"
        if [[ $hd_count == 16 ]]; then
            # The worker inherits no environment. Mark only this private
            # temporary directory, and check its result separately.
            for cause in unmap close; do
                touch "late-$cause"
                N150_COPY_COUNT=16 N150_TEST_COPY_CLIP=1 N150_COPY_MODE="$mode" N150_WINDOW=1 \
                    N150_TEST_COPY_LATE="$cause" ./unexported copy.mkv "$codec" "$bits" 2>late.log
                rm "late-$cause"
                grep -E "^LATE_WORKER cause=$cause issued=[34] destroy_attempts=[01] retry=0 VCS=NOT_RUN$" late.log
                test "$(grep -c '^N150_MEDIAKIT open=OK ' late.log)" = 1
                test "$(grep -c '^N150_MEDIAKIT source=private-va frames=3 ram_bytes=.* close=FAIL$' late.log)" = 1
                if grep -q '^N150_MEDIAKIT source=cpu ' late.log; then exit 1; fi
            done
        fi
        if [[ $codec == vp9 ]]; then
            other=8
            if [[ $bits == 8 ]]; then other=10; fi
            N150_TEST_COPY_CLIP=1 N150_COPY_MODE="renku-vp9-$other-copy" N150_WINDOW=1 \
                N150_TEST_COPY_NEGATIVE=1 ./unexported copy.mkv vp9 "$bits" 2>reject.log
            grep -Fxq 'N150_MEDIAKIT source=cpu reason=unsupported-format codec=vp9' reject.log
        fi
    done
done
