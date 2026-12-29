#!/bin/bash
# SPDX-License-Identifier: MIT
# Read existing Live evidence only. No driver/client execution or network.
# Bash + coreutils are in the Live image. awk, grep and Python are not needed.
set -uCo pipefail
export LC_ALL=C
umask 077
die() { printf '%s\n' "$1" >&2; exit 2; }
usage() { die 'collect.sh NEW_DIRECTORY | --prepare | --snapshot qual-{ip,vcs,rcs}.{before,after} | --saved DESKTOP SYSLOG NEW_DIRECTORY'; }
desktop=/boot/home/Desktop
log=
snapshot=
prepare=0
saved=0
if [[ ${1:-} == --saved ]]; then
    (( $# >= 4 )) || usage
    desktop=$2 log=$3 saved=1
    shift 3
else
    for finder in /system/bin/finddir /boot/system/bin/finddir; do
        [[ -x $finder ]] || continue
        if directory=$("$finder" B_SYSTEM_LOG_DIRECTORY 2>/dev/null) && [[ $directory == /* ]]; then
            log=$directory/syslog
            break
        fi
    done
fi
if [[ ${1:-} == --prepare ]]; then
    (( $# == 1 )) || usage
    prepare=1
elif [[ ${1:-} == --snapshot ]]; then
    (( $# == 2 )) && [[ $2 =~ ^qual-(ip|vcs|rcs)\.(before|after)$ ]] || usage
    snapshot=$2
else
    (( $# == 1 )) && [[ $1 != -* && -n $1 ]] || usage
    dest=$1
fi
[[ -d $desktop && ! -L $desktop ]] || die 'Missing Desktop'
tests=$desktop/N150-MEASURES
[[ ! -L $tests ]] || die 'Refusing linked test directory'
problem=0
# Reject incomplete, binary, special or oversized inputs. Do not copy raw data.
# Freeze an exact byte prefix. The system logger can append while we work.
# A NUL, short read or missing terminal newline invalidates the input.
payload=
readable() {
    local n
    [[ -f $1 && ! -L $1 && -r $1 && -s $1 ]] || return 1
    n=$(wc -c <"$1") || return 1
    (( n > 0 && n <= $2 )) || return 1
    IFS= read -r -d '' -n "$n" payload <"$1" || return 1
    [[ ${#payload} -eq n && $payload == *$'\n' ]]
}
ratios_only() {
    # Diagnostic ratios and hex samples use a slash. No path is expected.
    local field
    [[ $1 == */* ]] || return 0
    local -a words
    IFS=' ' read -r -a words <<<"$1"
    for field in "${words[@]}"; do
        [[ $field != */* || $field =~ ^[A-Za-z0-9_]+=-?[0-9a-fA-F]+(/-?[0-9a-fA-F]+)+$ ]] || return 1
    done
    return 0
}
report_line() {
    local grammar='^[][A-Za-z0-9_ =./:();-]+$'
    [[ $1 =~ $grammar ]] && ratios_only "$1" || return 1
    case $1 in
        'RENKU-N150 RUN002 read-only report v5'|efi_boot_inventory=*|pci_8086_46d4_1e50_8039=*|dmar=*|table_bytes=*|DRHD=*|firmware_scope_0000_00_02_0=*|drhd\[[0-9]*\]:*|vtd_snapshot=*|boot_layout=*|protected_dma_ranges=*|ggtt_scanout_sample=*|native_pin_selftest=*|'probe_only '*) ;;
        desktop_profile_v1=*|candidate_telemetry=*|candidate_session_v1=*|candidate_m2_v3=*|candidate_observation=*|candidate_early=*|candidate_execution=*|m2_job=*|submission_v1=*|platform_v[123]=*|cache_policy_v4=*|scanout_detail_v1=*|capture_stage=*|capture=*|n150_report_exit=*|candidate_report_exit=*) ;;
        candidate_report=INVALID*|candidate_ioctl=*|candidate_primary=*|candidate_wait=*|candidate_retry=*|candidate_result=invalid*) ;;
        format=*|scope=*|app_server_image=*|syslog=*|syslog_scope=*|route=*|'final '*|failure_stage=*|'prepare '*|'origin '*|'submission '*|'cold '*|'csb '*|'timing '*|'proof '*|'windows '*|'grant '*|'scan4 '*|'range '*|'capture '*|platform_marker=*|cache_marker=*|windows_marker=*|exercise_return_marker=*|final_marker=*|route_polls=*|route_capture=*|route_context=*) ;;
        *) return 1 ;;
    esac
}
log_line() {
    # Never carry forward user names, application paths or unrelated log text.
    # Preserve genuine KERN prefixes for the independent source checks.
    local format='^([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} )?KERN: (.+)$'
    local body
    case ${1^^} in
        *'<DROP>'*|*'LAST MESSAGE REPEATED'*|*'VT-D FAULT'*|*'DMAR FAULT'*|*'KERNEL PANIC'*|*N150_SESSION_REFUSED*|*'N150_RENDER:'*|*CANDIDATE_EXECUTION=*|*'TL18_QUAL'*|*'GPU=NOT_RUN'*|*'VCS='*|*'RCS='*) return 2 ;;
    esac
    if [[ ! $1 =~ $format ]]; then
        case ${1^^} in
            *N150_SID=*|*TL17_*|*'APP_SERVER TL1'[68]*|*N150_VCS*|*N150_RCS*|*N150_MEDIA\ *|*N150_IRIS\ *|*COMPLETED_BEFORE=*) return 2 ;;
            *) return 1 ;;
        esac
    fi
    body=${BASH_REMATCH[2]}
    case $body in
        n150_sid=*|'tl17_scope '*|'tl17_service '*|'tl17_poll '*)
            [[ $body =~ ^[A-Za-z0-9_=\ /-]+$ ]] && ratios_only "$body" || return 2 ;;
        'tl17_owner '*|'tl17_platform '*|'tl17_mmio '*)
            [[ $body =~ ^tl17_[a-z]+(\ [a-z_]+=[0-9]+)+$ ]] || return 2 ;;
        'app_server TL16 batches='*|'app_server TL16 queue_total '*|'app_server TL18 frame_'*|'app_server TL18 compose_'*)
            [[ $body =~ ^app_server\ TL1[68]\ ([a-z_]+\ )?([A-Za-z0-9_]+=-?[0-9]+(/[0-9]+)*)(\ [A-Za-z0-9_]+=-?[0-9]+(/[0-9]+)*)*$ ]] || return 2 ;;
        'N150_MEDIA authority=absent delegated=0 profiles=0'|'N150_IRIS authority=absent delegated=0') ;;
        'N150_MEDIA authority=ready '*)
            [[ $body =~ ^N150_MEDIA\ authority=ready\ reference_profiles=[1-9][0-9]{0,3}\ delegated=0$ ]] || return 2 ;;
        'N150_RCS_DRAW '*|'N150_VCS_IDR '*|'N150_VCS_IP '*)
            [[ $body =~ ^N150_[A-Z_]+(\ [A-Za-z0-9_]+=-?[0-9]+)+$ ]] || return 2 ;;
        *) case ${body^^} in
            *N150_SID=*|*TL17_*|*'APP_SERVER TL18 FRAME_'*|*N150_VCS*|*N150_RCS*|*N150_MEDIA\ *|*N150_IRIS\ *|*COMPLETED_BEFORE=*) return 2 ;;
            *) return 1 ;;
        esac ;;
    esac
    return 0
}
test_line() {
    case $1 in
        'N150_BVIEW '*)
            [[ $2 == media && $1 =~ ^N150_BVIEW\ published=[0-9]{1,20}\ retained=[0-9]{1,20}\ source_px=[0-9]{1,20}\ n=[0-9]{1,3}\ publish_p95_us=[0-9]{1,20}\ publish_p99_us=[0-9]{1,20}\ scanout=UNTESTED$ ]] || return 2 ;;
        'TL18_RUN '*|'TL18_STEP '*|'TL18_DONE '*|'TL18_VIEW_CHECK '*|'TL18_VIEW_TIMES '*|'TL18_QUAL op='*|'IRIS_RCS_FRAME='*|'IRIS_RCS_COMPUTE '*|'SSBO_XOR '*|'PASS adapter='*|'UNSUPPORTED stage='*|N150_MESA_LINK=*|N150_WINDOW_LINK=*|N150_PLAYER_LINK=*|'N150_MEDIAKIT source='*|'N150_WINDOW result='*)
            [[ $1 =~ ^[A-Za-z0-9_=,\ /-]+$ ]] && ratios_only "$1" || return 2 ;;
        TL18_*|IRIS_RCS_*|N150_*|FAIL*|*'N150_MEDIAKIT '*|*'N150_WINDOW '*|*'N150_BVIEW '*|*'TL18_QUAL '*|*'PASS adapter='*) return 2 ;;
        *) return 1 ;;
    esac
    return 0
}
filter() {
    local line result count=0 bad=0
    while IFS= read -r line; do
        case $1 in
            log) log_line "$line"; result=$? ;;
            report) report_line "$line" && result=0 || result=2 ;;
            status) [[ $line =~ ^(0|[1-9][0-9]{0,2})$ ]] && result=0 || result=2 ;;
            test|media) test_line "$line" "$1"; result=$? ;;
        esac
        if (( result == 0 )); then
            printf '%s\n' "$line" || return 2
            (( ++count ))
        elif (( result == 2 )); then
            bad=1
        fi
    done
    if [[ $1 == media && $count == 0 && $bad == 0 ]]; then
        printf 'missing_worker_telemetry=1\n' || return 2
        return 0
    fi
    (( count > 0 && !bad ))
}
# Bind measurements to the three immutable reports published by one boot.
# Never write a second set of observations over an earlier one.
seal() (
    cd -- "$1" || exit 1
    sha256sum -- RENKU-N150-{EARLY,RUN002,ROUTE}.txt
)
if (( prepare )); then
    for part in EARLY RUN002 ROUTE; do
        readable "$desktop/RENKU-N150-$part.txt" 16384 || die 'Missing or incomplete boot report'
        case $part in
            EARLY) [[ $payload == *$'\ncandidate_early=NOT_RUN\n' ]] || die 'No idle EARLY' ;;
            RUN002) [[ $payload == *$'\ndesktop_profile_v1=active build='*$'\ncapture=complete\n' ]] || die 'No desktop report' ;;
            ROUTE) [[ $payload == $'format=renku_desktop_1\n'*$'\nroute_capture=complete\nroute_context=end\n' ]] || die 'No complete desktop route' ;;
        esac
    done
    mkdir -- "$tests" || die 'Keep existing measurement directory'
    seal "$desktop" >"$tests/boot.sha256" || die 'Cannot seal boot identity'
    printf 'Saved boot identity only. No test started.\n'
    exit 0
fi
if [[ -n $snapshot ]]; then
    [[ -d $tests ]] && readable "$tests/boot.sha256" 1024 && [[ $payload == "$(seal "$desktop")"$'\n' ]] || die 'Run --prepare for this boot first'
    readable "$log" 16777216 || die 'Incomplete log or missing N150-MEASURES'
    [[ ! -e $tests/$snapshot && ! -L $tests/$snapshot ]] || die 'Keep existing snapshot'
    printf '%s' "$payload" | filter log >"$tests/$snapshot.partial" || die 'Incomplete snapshot. Stop and keep available files.'
    mv -nT -- "$tests/$snapshot.partial" "$tests/$snapshot" && [[ ! -e $tests/$snapshot.partial ]] || die 'Snapshot unavailable'
    exit 0
fi
mkdir -- "$dest" || die 'Use a new writable directory. Existing data kept.'
save() {
    if ! readable "$1" "$4" || ! printf '%s' "$payload" | filter "$3" >"$dest/$2"; then
        printf 'Incomplete or invalid %s\n' "$2" >&2
        problem=1
    fi
}
for part in EARLY RUN002 ROUTE; do
    file=RENKU-N150-$part.txt
    save "$desktop/$file" "$file" report 16384
done
save "$log" syslog log 16777216
labels=(view-check cpu-{full,window,long} view-{full,window,long}
        mesa-{loader,sw,compute-sw,images} player-loader window-loader iris-{draw,compute}
        qual-{vcs,ip,rcs} {h264,hevc,hevc10,vp9,av1}-{24,30,60})
recorded=0
for label in "${labels[@]}"; do
    present=0
    suffixes=(txt rc)
    if [[ $label == qual-* ]]; then suffixes+=(before after); fi
    for suffix in "${suffixes[@]}"; do
        if [[ -e $tests/$label.$suffix || -L $tests/$label.$suffix ]]; then present=1; fi
    done
    if (( present )); then
        recorded=1
        kind=test
        case $label in h264-*|hevc-*|hevc10-*|vp9-*|av1-*) kind=media ;; esac
        if [[ $kind == media && -f $tests/$label.txt && ! -L $tests/$label.txt && ! -s $tests/$label.txt ]]; then
            printf 'missing_worker_telemetry=1\n' >"$dest/$label.txt" || die 'Write error'
        else
            save "$tests/$label.txt" "$label.txt" "$kind" 4194304
        fi
        save "$tests/$label.rc" "$label.rc" status 4
        if [[ $label == qual-* ]]; then
            for suffix in before after; do
                save "$tests/$label.$suffix" "$label.$suffix" log 16777216
            done
        fi
    fi
done
if (( recorded )); then
    if readable "$tests/boot.sha256" 1024 && [[ $payload == "$(seal "$dest")"$'\n' ]]; then
        printf '%s' "$payload" >"$dest/boot.sha256" || die 'Write error'
    else
        printf 'Missing or stale measurement binding\n' >&2
        problem=1
    fi
fi
# Check only the loaded accelerant's basename in the current app_server.
# No team IDs, image addresses or paths are written to the collection.
accelerant=unknown
if (( !saved )) && [[ -x /system/bin/listimage ]]; then
    app=0
    if images=$(/system/bin/listimage app_server 2>/dev/null); then
        while IFS= read -r line; do
            case $line in
                TEAM*' (/system/servers/app_server'*|TEAM*' (/boot/system/servers/app_server'*|TEAM*' (app_server'*) app=1 ;;
                TEAM*|'KERNEL TEAM:'*) app=0 ;;
            esac
            (( app )) || continue
            case $line in
                */intel_extreme_n150.accelerant) seen=intel_extreme_n150 ;;
                */intel_extreme.accelerant) seen=intel_extreme ;;
                */framebuffer.accelerant) seen=framebuffer ;;
                */vesa.accelerant) seen=vesa ;;
                *) continue ;;
            esac
            if [[ $accelerant == unknown || $accelerant == "$seen" ]]; then accelerant=$seen; else accelerant=mixed; fi
        done <<<"$images"
    fi
fi
printf 'format=TL18-2\nfiltered=1\naccelerant=%s\nincomplete=%d\n' "$accelerant" "$problem" >"$dest/collection.txt" || die 'Write error'
( cd -- "$dest" && sha256sum -- * > SHA256SUMS ) || die 'Cannot seal private report'
printf 'Private files only. No device action. A completed collection is not a GPU verdict.\n'
exit "$problem"
