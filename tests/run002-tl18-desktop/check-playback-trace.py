#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the trace and actual send/lease branches with mock Media Kit nodes."""
import importlib.util
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
app = Path(sys.argv[1]).resolve() / "src/apps/mediaplayer/media_node_framework"
integration = here.parents[1] / "experiments/run002/integration"
spec = importlib.util.spec_from_file_location("review", integration/"review-playback.py")
review = importlib.util.module_from_spec(spec)
spec.loader.exec_module(review)
assert (app/"N150PlaybackTrace.h").read_bytes() == (integration/"N150PlaybackTrace.h").read_bytes()
audio = (app/"audio/AudioProducer.cpp").read_text()
track = (app.parent/"supplier/MediaTrackAudioSupplier.cpp").read_text()
start = track.index("bool\nMediaTrackAudioSupplier::PrefetchAt(")
prefetch = track[start:track.index("bigtime_t\nMediaTrackAudioSupplier::InitialLatency()", start)]
start = track.index("status_t\nMediaTrackAudioSupplier::Read(void*")
read = track[start:track.index("// InitCheck", start)]
start = audio.index("N150PlaybackTrace::CacheMiss() = false;")
send = audio[start:audio.index("size_t sampleSize =", start)]
start = audio.index("AudioProducer::_FillNextBuffer(bigtime_t eventTime")
wait = audio[audio.index("{", start)+1:audio.index("if (buffer == NULL)", start)]
with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    (tmp/"OS.h").write_text("""
#include <stdint.h>
static inline int64_t system_time() {
    static int64_t value=0;
    return __atomic_add_fetch(&value,10,__ATOMIC_RELAXED);
}
""")
    (tmp/"Referenceable.h").write_text("struct BReferenceable { virtual ~BReferenceable() {} int CountReferences() const { return 1; } };")
    reader = (app/"audio/AudioReader.cpp").read_text()
    cache = reader[reader.index("template<typename sample_t>\ninline void\nfill_buffer"):
                   reader.index("void\nAudioReader::ReverseFrames(")]
    cache += track[track.index("struct MediaTrackAudioSupplier::Buffer {"):
                   track.index("// #pragma mark - MediaTrackAudioSupplier")]
    for token in ("void\nMediaTrackAudioSupplier::_CopyFrames(void*",
                  "MediaTrackAudioSupplier::Buffer*\nMediaTrackAudioSupplier::_BufferAt(",
                  "MediaTrackAudioSupplier::Buffer*\nMediaTrackAudioSupplier::_FindBufferContaining(",
                  "void\nMediaTrackAudioSupplier::_GetBuffersFor(",
                  "void\nMediaTrackAudioSupplier::_ReadCachedFrames("):
        start = track.index(token)
        cache += track[start:track.index("\n}", start)+2]+"\n"
    (tmp/"cache.inc").write_text(cache+read)
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-I", tmp, "-I", app, *shlex.split(os.environ.get("PLAYBACK_FLAGS", "")),
                    here/"audio-cache.cpp", "-o", tmp/"cache"], check=True)
    subprocess.run([tmp/"cache"], check=True)
    cpp = (here/"playback-trace.cpp.in").read_text().replace("// @audio@", send).replace("// @wait@", wait)
    cpp = cpp.replace("// @prefetch@", prefetch).replace("// @read@", read)
    (tmp/"trace.cpp").write_text(cpp)
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-pthread", "-I", tmp, "-I", app, *shlex.split(os.environ.get("PLAYBACK_FLAGS", "")),
                    tmp/"trace.cpp", "-o", tmp/"trace"], check=True)
    data = subprocess.run([tmp/"trace"], text=True, stderr=subprocess.PIPE, check=True).stderr
    lines = data.splitlines()
    regular = [line for line in lines if line.split()[2] != "3"]
    a, b = review.traces(regular).values()
    assert len(b) == 2000 and all(r.type == "VIDEO_SKIP" for r in b)
    for bad in ([], lines, regular[:-1], regular[1:], regular[:1]+regular, regular+regular):
        try:
            review.traces(bad)
        except ValueError:
            continue
        raise AssertionError("accepted incomplete or corrupted trace")
    out = review.summarize(a)
    x, y, z = out["forward_windows"]
    assert x["audio_submit_lead_us"]["p50"] == 1000
    assert x["BITMAP_CALL"]["service_minus_pts_us"]["p99"] == 50
    assert x["BITMAP_CALL"]["audio_pts_covered"] == 1
    assert x["DIRECT_RETURN"]["audio_pts_covered"] == 1
    assert x["DIRECT_RETURN"]["submitted_by_service"] == 1
    assert y["BITMAP_CALL"]["audio_pts_covered"] == 0
    assert z["DIRECT_RETURN"]["audio_pts_covered"] == 0
    assert out["excluded"] == 3 and out["clock_or_order_breaks"] == 1
    assert [r["direction"] for r in out["video_states"]] == [1, 0, 1]
    assert [r["reopen"] for r in out["opens"]] == [False, False, True, False]
    assert out["seek_notifications"] == [dict(requested=480, notified=475, callback_us=20)]
    assert all(out["counts"][kind] == 1 for kind in ("AUDIO_MISS", "AUDIO_DROP", "AUDIO_SILENCE", "AUDIO_CACHE_MISS"))
    assert out["hardware_verdict"] == "NONE"
    print("HOST_PLAYBACK_TRACE=PASS transitions=play-pause-seek-resume reopen=1 replay=1 "
          "concurrent=2000 overflow=REJECTED prefetch=1 cache_miss=1 mixer=MOCK panel=UNMEASURED")
