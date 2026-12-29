# SPDX-License-Identifier: MIT
# Run in the disposable check-direct.sh harness.
touch window
for size in 128x80 1920x1080 80x128 128x80; do
    ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i "testsrc2=size=$size:rate=30" \
        -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
        -frames:v 16 -c:v libx264 -profile:v high -pix_fmt yuv420p -bf 2 -threads 1 \
        -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 clip.mkv
    rm -f hd portrait
    if [[ $size == 1920x1080 ]]; then
        touch hd
    elif [[ $size == 80x128 ]]; then
        touch portrait
    else
        ffmpeg -v error -xerror -nostdin -y -threads 1 -i clip.mkv -pix_fmt yuv420p \
            -threads 1 -f rawvideo cpu-ref.yuv
        touch refuse
        for client in player unexported; do
            N150_TEST_FALLBACK=1 "./$client" --cpu clip.mkv cpu-ref.yuv 2>fallback.log
            grep -Fxq 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=h264' fallback.log
        done
        rm refuse
    fi
    N150_WINDOW=1 ./player clip.mkv h264 8
done
rm window
echo 'PASS application window CPU fallback, pause, seek, reopen at 1080p and back, VCS=NOT_RUN'
