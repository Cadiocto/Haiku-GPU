# SPDX-License-Identifier: MIT
# Full --capture-av60-vld action with controller endpoints and VLD ioctl
# substituted, using the same 65 s Live clip. No device or target required.
integration=$here/../integration
mkdir mock
for header in Controller EventQueue FilePlaylistItem VideoView Application Bitmap MediaRoster \
              Screen TimeSource Window OS Referenceable; do
    touch "mock/$header.h"
done
"${CXX:-g++}" "${flags[@]}" -no-pie -I"$integration" -Imock \
    "$tests/av-session.cpp" -Wl,--export-dynamic-symbol=n150_capture_av_v1 ./plugin.so -o av
python3 -B - "$here/../boot/media" <<'PY'
from pathlib import Path
import sys
sys.path.insert(0,sys.argv[1])
import suite_live
Path("minute.mkv").write_bytes(suite_live.av_clip(60))
PY
mkfifo reference.nv12
ffmpeg -v error -xerror -nostdin -y -threads 1 -filter_threads 1 -hwaccel none \
    -i minute.mkv -map 0:v:0 -frames:v 3780 -threads 1 -pix_fmt nv12 -f rawvideo reference.nv12 &
decoder=$!
if ! N150_TIMELINE=1 N150_TIMELINE_FPS=60 ./av ok 60 >vld.log 2>&1; then
    kill "$decoder" 2>/dev/null || true
    tail -n 25 vld.log
    exit 1
fi
wait "$decoder"
grep -E '^(N150_AV_|N150_MEDIAKIT |VLD_MODEL |COPY_V3 )' vld.log
python3 -B "$tests/check-vld-minute.py" vld.log
if [[ -n ${N150_VLD_EVIDENCE:-} ]]; then
    (set -C; cat vld.log > "$N150_VLD_EVIDENCE")
fi
