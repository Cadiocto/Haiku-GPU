#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
s=$r/app_server
os=$(realpath -e "${1:?RenkuOS source}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
work=$tmp/stage
mkdir -p "$work"
while read -r h p; do mkdir -p "$work/$(dirname "$p")"; cp "$os/$p" "$work/$p"; done <tests/run002-m2-desktop/pinned.git
cp "$os"/src/servers/app/{ServerConfig.h,Desktop.cpp,DesktopSettings.cpp,DesktopSettingsPrivate.h,WindowBuffer.cpp,WindowBuffer.h,Jamfile} "$work/src/servers/app/"
python3 -B $r/boot/stage-live-desktop.py "$work" "$work.sha"
python3 -B $r/app_server/stage-desktop-session.py "$work" "$work.sha"
TL18_PROFILE=1 TL18_LATE_ROTATION=1 python3 -B $r/app_server/stage-desktop-run.py "$work" "$work.sha"
app=$work/src/servers/app
sed -n '/^status_t transferRegions(/,/^}/p' "$r/kernel/NativeRenderService.cpp" >"$tmp/transfer.inc"
for item in WindowBuffer:WindowBufferHWInterface::TryDesktopBlt WindowBuffer:WindowBufferHWInterface::TryDesktopBatch \
    WindowBuffer:WindowBufferHWInterface::TryDesktopMove \
    WindowBuffer:WindowBufferHWInterface::_TryWindow Compositor:Compositor::TryWindowBatch \
    drawing/interface/local/AccelerantHWInterface:AccelerantHWInterface::TryWindowBatch; do
    echo bool >>"$tmp/window-methods.inc"
    sed -n "/^${item#*:}(/,/^}/p" "$app/${item%%:*}.cpp" >>"$tmp/window-methods.inc"
done
test "$(grep -c '^}' "$tmp/window-methods.inc")" = 6
flags=(-DWINDOW_TEST -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -I"$s" -I"$r/render" -I"$r"
    -Itests/run002-mock -Itests/run002-buffer-lab -I"$tmp" -no-pie)
if [[ ${SANITIZE:-} ]]; then
    flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
"${CXX:-g++}" "${flags[@]}" "$d/window.cpp" "$d/service.cpp" \
    "$s"/{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=memset -o "$tmp/model"
"$tmp/model" "$tmp/events"
python3 -B "$d/test-window-timeline.py" "$tmp/events"
# Real RC2 hook, both timers, and the same sharing gate as the desktop profile.
rc2=src/add-ons/accelerants/intel_extreme/N150.cpp
echo "98da72b808a6f0f2b9927a1d467e3ebc3400ddb15300449c1beaaad22fa5a822  $rc2" | sha256sum --quiet -c -
accel=$app/drawing/interface/local/AccelerantHWInterface.cpp
{
    sed -n '/^static sem_id panel_retrace()/p' "$rc2"
    echo sem_id
    sed -n '/^AccelerantHWInterface::RetraceSemaphore(/,/^}/p' "$accel"
    echo status_t
    sed -n '/^AccelerantHWInterface::WaitForRetrace(/,/^}/p' "$accel"
    echo void
    sed -n '/^Compositor::_WaitForFrame(/,/^}/p' "$os/src/servers/app/Compositor.cpp" | sed 's/::_WaitForFrame(/::PinnedWait(/'
    echo status_t
    sed -n '/^Compositor::_WaitForFrame(/,/^}/p' "$app/Compositor.cpp"
} > "$tmp/clock.inc"
"${CXX:-g++}" "${flags[@]}" -DN150_DESKTOP_SESSION -I"$r/owner" -I"$r/boot" "$d/window-clock.cpp" -o "$tmp/clock"
"$tmp/clock"
# Original code writes a snapshot with the display lock released. Feed it
# to the Live reporter, including a partial ring overlap and a long stall.
{
    echo 'namespace n150_render {'
    sed -n '/^void FrameLatency::add(/,/^}/p; /^FrameLatency::Report FrameLatency::summarize(/,/^}/p' "$s/N150FrameClient.cpp"
    echo '}'
    echo void
    sed -n '/^AccelerantHWInterface::ReportDesktopTraffic(/,/^}/p' "$accel"
} > "$tmp/cadence.inc"
"${CXX:-g++}" "${flags[@]}" "$d/cadence.cpp" -o "$tmp/cadence"
"$tmp/cadence" > "$tmp/display.log"
python3 -B tests/run002-tl18-desktop/check-suite-pacing.py "$tmp/display.log"
"$tmp/cadence" --capacity > "$tmp/load.log"
python3 -B "$d/check-log-capacity.py" "$os" "$tmp/load.log"
