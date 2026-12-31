#!/bin/bash
# SPDX-License-Identifier: MIT
# Supplement for tests/run002-stream/check-reply.sh @92cf3520.
# Linux host, FFmpeg 7.1 SDK or N150_DIRECT_FFMPEG6 as for check-reply.sh.
set -euo pipefail
repo=$(realpath -e "${1:?repository}")
sdk=$(realpath -e "${2:?reference/host}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
client="$work/stage/src/add-ons/media/plugins/ffmpeg"
mkdir -p "$client"
cp "$repo/experiments/run002/media/Run002Stream"{Client,Wire}.h "$repo/experiments/run002/app_server/N150Direct"{Slot,Protocol}.h "$client/"
(cd "$work/stage" && git apply --include='*Run002StreamClient.h' --unidiff-zero --whitespace=error-all "$repo/experiments/run002/app_server/direct-video.patch")
grep -q privateFailed "$client/Run002StreamClient.h"
cp "$repo/tests/run002-stream/"{check-reply.sh,reply.cpp} "$work/"
python3 - "$work/reply.cpp" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])
s=p.read_text()
def repl(a,b):
    global s
    if s.count(a)!=1: raise RuntimeError(a)
    s=s.replace(a,b)
repl('&& q.width==32 && q.height==32 && q.codec==2 && q.bytes==1);','&& (q.width==32 || q.width==48) && q.height==32 && q.codec==2 && q.bytes==1);')
a='    if (sample==DirectOpenRefused) return 1;'
repl(a,a+r"""
    if (sample>=20) {
        const auto w=q.width;
        assert(p.start() && p.receive(&q,sizeof(q)) && q.op==Receive && q.serial==2);
        Reply r{};
        r.abi=n150_direct::version;
        r.serial=q.serial;
        r.status=Frame;
        r.width=w;
        r.height=32;
        r.depth=w==32 ? 8:10;
        assert(p.transmit(&r,sizeof(r),emit));
        assert(p.start() && p.receive(&q,sizeof(q)) && q.op==Close && q.serial==3);
        if (sample==23) return 0;
        r={};
        r.abi=n150_direct::version;
        r.serial=q.serial-unsigned(sample==24);
        r.status=sample==21 ? Failed:Success;
        assert(p.transmit(&r,sizeof(r),emit));
        return sample==22 ? 4:0;
    }""")
a='static void directTrial(AVFrame* out,uint8_t sample)'
repl(a,r"""// Leave one metadata lease outstanding when closing the v2 worker.
static void directHeld(AVFrame* out,uint8_t sample,bool bySeek)
{
    AVCodecContext ctx{};
    ctx.codec_id=AV_CODEC_ID_HEVC;
    ctx.width=ctx.height=32;
    ctx.pkt_timebase={1,1000000};
    ctx.extradata=&sample;
    ctx.extradata_size=1;
    Client client;
    assert(client.launch(ctx,true) && client.selected());
    assert(client.receive(out)==0 && client.pending() && out->width==32);
    const unsigned original=sample;
    const bool success=sample==20;
    sample=20;
    ctx.width=48;
    if (bySeek) assert(client.seek(ctx)==success);
    else {
        assert(client.stop()==success);
        assert(client.launch(ctx,true)==success);
    }
    assert(!client.pending() && client.selected() && client.active()==success);
    if (success) {
        assert(client.frames()==0 && client.receive(out)==0 && client.pending());
        assert(out->width==48 && out->height==32 && client.frames()==1);
        assert(client.stop() && !client.pending() && !client.selected());
    } else {
        assert(!client.stop() && !client.seek(ctx) && !client.launch(ctx,true));
        assert(!client.active() && !client.pending() && client.selected());
    }
    fprintf(stderr,"HELD_PASS op=%s sample=%u reopened=%d selected_at_end=%d\n",
        bySeek ? "seek":"stop+launch",original,success,client.selected());
}

"""+a)
a='    for (uint8_t sample=DirectClean;sample<DirectCount;++sample) directTrial(frame,sample);'
repl(a,a+"""
    for (uint8_t sample=20;sample<=24;++sample) {
        directHeld(frame,sample,false);
        directHeld(frame,sample,true);
    }
    puts("PASS v2 held frame close via stop+launch / seek, new pool 32x32x8 to 48x32x10 and four close faults");""")
p.write_text(s)
PY
bash "$work/check-reply.sh" "$sdk" "$client"
