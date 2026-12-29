#!/bin/bash
# SPDX-License-Identifier: MIT
# Run only from the desktop, after app_server and the registrar are ready.
set -u
export LC_ALL=C
umask 077
[[ $# == 1 && -d $1 ]] || exit 2
# VD0 can be claimed only once in the current owner generation. Across
# reboots, let the operator put another exact profile first in this suite.
clips=(h264-ip hevc-main hevc-main10 vp9-8 vp9-10 av1-8 av1-10)
if [[ -n ${N150_VIDEO_FIRST:-} ]]; then
    for i in "${!clips[@]}"; do
        if [[ ${clips[i]} == "$N150_VIDEO_FIRST" ]]; then
            clips=("${clips[i]}" "${clips[@]:0:i}" "${clips[@]:i+1}")
            break
        fi
    done
    [[ ${clips[0]} == "$N150_VIDEO_FIRST" ]] || exit 2
fi
out=$1/video
/bin/mkdir "$out" || exit 2
summary=$out/SUMMARY.txt
: >"$summary" || exit 2
player=/boot/system/data/n150-direct/N150Player
worker=/boot/system/data/n150-va/n150-va-direct
result=0

# No timeout(1) dependency. Stop this suite on an unresolved operation.
# Never kill a possible owner or submit another clip after that failure.
bounded()
{
    local log=$1 pid ticks=0
    shift
    "$@" </dev/null >"$log" 2>&1 &
    pid=$!
    while kill -0 "$pid" 2>/dev/null; do
        if (( ticks >= 20 )) || ! /bin/sleep 1; then
            printf 'unresolved_pid=%s\n' "$pid" >>"$log"
            return 124
        fi
        (( ++ticks ))
    done
    wait "$pid"
    local status=$?
    printf 'suite_pid=%s\n' "$pid" >>"$log" || return 125
    return "$status"
}

# Report loader failures separately. A broken EGL window or player
# registry must not prevent an independent decode-only measurement.
loader()
{
    local log=$1 expected=$2 rc line hits=0
    shift 2
    bounded "$log" "$@"
    rc=$?
    if (( rc == 124 )); then result=2; return; fi
    while IFS= read -r line; do
        if [[ $line == "$expected" ]]; then (( ++hits )); fi
    done <"$log"
    if (( rc || hits != 1 )); then
        printf 'loader_error rc=%d markers=%d\n' "$rc" "$hits" >>"$log"
        result=1
    fi
}

loader "$out/player.log" \
    'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved unloaded=1 decoder=NOT_RUN GPU=NOT_RUN' \
    "$player" --verify-private-loader
if (( result != 2 )); then
    loader "$out/window.log" \
        'N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN' \
        "$worker" --verify-window-loader
fi

for name in "${clips[@]}"; do
    log=$out/$name.log
    if (( result == 2 )); then
        row="VIDEO $name NOT TESTED reason=previous_operation_unresolved"
    elif [[ ! -x $worker ]]; then
        row="VIDEO $name BLOCKED reason=missing_direct_worker"
    else
        bounded "$log" "$worker" --verify-stream "$name"
        rc=$?
        row=
        hits=0
        if (( rc == 124 )); then
            row="VIDEO $name FAIL reason=watchdog_timeout"
            result=2
        else
            while IFS= read -r line; do
                if [[ $line == VIDEO\ * ]]; then row=$line; (( ++hits )); fi
            done <"$log"
            if (( hits != 1 )); then row=; fi
            # A worker assertion, forged PASS, crash or truncated output can
            # never establish VCS completion. Retain the full raw transcript.
            case "$rc $row" in
                "0 VIDEO $name SOFTWARE reason=VA_unavailable path=CPU "*|\
                "0 VIDEO $name BLOCKED reason=VA_unavailable CPU_decoder_missing="*|\
                "0 VIDEO $name BLOCKED reason=VCS_receipt_missing path=VA "*) ;;
                "1 VIDEO $name FAIL "*) result=1 ;;
                "2 VIDEO $name FAIL "*) result=2 ;;
                *) row="VIDEO $name FAIL reason=worker_protocol rc=$rc"; result=2 ;;
            esac
        fi
    fi
    printf '%s\n' "$row" >>"$summary" || exit 2
    printf '%s\n' "$row"
done
exit "$result"
