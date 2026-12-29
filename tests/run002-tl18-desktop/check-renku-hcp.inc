# SPDX-License-Identifier: MIT
# Private software GL and VLD model with real HEVC bitstreams and FFmpeg.
"${CXX:-g++}" "${flags[@]}" -no-pie -I"$src" "$tests/hcp-track.cpp" -o hcp-track
./hcp-track
touch window hcp
for bits in 8 10; do
    fmt=yuv420p
    if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
    params=log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:bframes=0:scenecut=0:open-gop=0:keyint=120:colorprim=bt709:transfer=bt709:colormatrix=bt709
    ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
        -frames:v 16 -c:v libx265 -pix_fmt "$fmt" -x265-params "$params" -threads 1 \
        -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 hcp.mkv
    N150_TEST_HCP=1 N150_WINDOW=1 ./player hcp.mkv hevc "$bits"
    # Missing scoped claim and incompatible VA display both fall back
    # before the first packet. An accepted SUBMIT must never be replayed.
    N150_TEST_HCP=1 UNEXPORTED=1 ./unexported hcp.mkv hevc "$bits" 2>hcp-client.log
    grep -Fxq 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=hevc' hcp-client.log
    touch ip-error ip-vendor
    N150_TEST_HCP=1 UNEXPORTED=1 ./player hcp.mkv hevc "$bits" 2>hcp-reject.log
    grep -Fxq 'IP_REJECT submitted=0 published=0' hcp-reject.log
    grep -Fxq 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=hevc' hcp-reject.log
    rm ip-vendor
    touch ip-lost
    N150_TEST_HCP=1 N150_TEST_LOST=1 ./player hcp.mkv hevc "$bits" 2>hcp-lost.log
    grep -Fxq 'IP_REJECT submitted=1 published=0' hcp-lost.log
    rm ip-error ip-lost
    ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
        -frames:v 16 -c:v libx265 -pix_fmt "$fmt" -x265-params "$params:bframes=2" -threads 1 hcp-b.mkv
    N150_TEST_HCP=1 UNEXPORTED=1 ./unexported hcp-b.mkv hevc "$bits" 2>hcp-b.log
    grep -Fxq 'N150_MEDIAKIT source=cpu reason=unsupported-format codec=hevc' hcp-b.log
done
rm window hcp
echo "PASS explicit renku-hcp FFmpeg=$version Main/Main10 VCS=NOT_RUN"
