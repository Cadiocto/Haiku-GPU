# SPDX-License-Identifier: MIT
# Run only in the temporary check-direct.sh harness.
# High 10 and ordinary High with B-frames stay on the CPU. The absence
# of a claim export would instead report direct-unavailable if launch ran.
N150_TEST_IP=1 ./unexported --cpu cpu-high10.mkv cpu-ref.yuv 2>ip-format.log
grep -Fxq 'N150_MEDIAKIT source=cpu reason=unsupported-format codec=h264' ip-format.log
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
    -frames:v 16 -c:v libx264 -profile:v high -pix_fmt yuv420p -bf 2 -threads 1 \
    -x264-params b-adapt=0 ip-b.mkv
ffmpeg -v error -xerror -nostdin -y -threads 1 -i ip-b.mkv -pix_fmt yuv420p \
    -threads 1 -f rawvideo ip-b.yuv
N150_TEST_IP=1 N150_TEST_FALLBACK=1 ./unexported --cpu ip-b.mkv ip-b.yuv 2>ip-b.log
grep -Fxq 'N150_MEDIAKIT source=cpu reason=unsupported-format codec=h264' ip-b.log
touch window ip
for size in 128x80 1920x1080; do
    ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i "testsrc2=size=$size:rate=30" \
        -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
        -frames:v 16 -c:v libx264 -profile:v high -pix_fmt yuv420p -bf 0 -refs 1 -threads 1 \
        -x264-params ref=1:bframes=0:keyint=120:scenecut=0:weightp=0 \
        -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 ip.mkv
    if [[ $size == 1920x1080 ]]; then touch hd; fi
    N150_TEST_IP=1 N150_WINDOW=1 ./player ip.mkv h264 8
    if [[ $size == 128x80 ]]; then
        ffmpeg -v error -xerror -nostdin -y -threads 1 -i ip.mkv -pix_fmt yuv420p \
            -threads 1 -f rawvideo cpu-ref.yuv
        touch ip-error
        for reason in vendor capacity list profile; do
            touch "ip-$reason"
            N150_TEST_IP=1 N150_TEST_FALLBACK=1 ./player --cpu ip.mkv cpu-ref.yuv 2>ip-reject.log
            grep -Fxq 'IP_REJECT submitted=0 published=0' ip-reject.log
            grep -Fxq 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=h264' ip-reject.log
            rm "ip-$reason"
        done
        touch ip-large-pool
        N150_TEST_IP=1 N150_TEST_LOST=1 ./player ip.mkv h264 8 2>ip-pool.log
        grep -Fxq 'IP_INJECT targets=21' ip-pool.log
        grep -Fxq 'IP_REJECT submitted=0 published=0' ip-pool.log
        rm ip-large-pool
        # A caller that incorrectly authorizes an SPS with two references
        # must still hit the worker's own stream gate before BIND.
        ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
            -frames:v 16 -c:v libx264 -profile:v high -pix_fmt yuv420p -bf 0 -threads 1 \
            -x264-params ref=2:bframes=0:weightp=0 ip-two.mkv
        N150_TEST_IP=1 N150_TEST_LOST=1 ./player ip-two.mkv h264 8 2>ip-two.log
        grep -Fxq 'IP_REJECT submitted=0 published=0' ip-two.log
        touch ip-lost
        N150_TEST_IP=1 N150_TEST_LOST=1 ./player ip.mkv h264 8 2>ip-lost.log
        grep -Fxq 'IP_REJECT submitted=1 published=0' ip-lost.log
        rm ip-lost ip-error
    fi
done
rm hd window ip
echo "PASS explicit renku-ip FFmpeg=$version 2 sizes, 4 open faults, 21 targets and 2 refs rejected, lost SUBMIT, VCS=NOT_RUN"
