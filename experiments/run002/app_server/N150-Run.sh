#!/bin/bash
# SPDX-License-Identifier: MIT
# Started manually via the desktop app. The boot capture never calls this file.
set -u
set -f
umask 077
export PATH=/bin:/system/bin:/boot/system/bin LC_ALL=C
desk=/boot/home/Desktop
dir=$desk/N150-Results
testdata=/boot/system/data/n150-test
bin=/boot/system/bin/n150_desktop_run
mesa=/boot/system/data/n150-va/iris-client
[[ ! -e $desk/N150-Results.zip && ! -L $desk/N150-Results.zip ]] || exit 73
mkdir "$dir" || exit 73
cd "$dir" || exit 1
cp "$testdata/BUILD.txt" BUILD.txt || exit 1
read -r build <BUILD.txt || exit 1
[[ $build =~ ^[0-9a-f]{40}$ ]] || exit 1
summary() { printf '%s\n' "$*" >>SUMMARY.txt || exit 1; }
log() { printf '%s\n' "$*" >>protocol.txt || exit 1; }
run() {
    local file=$1
    shift
    log "begin $file seconds=$SECONDS"
    "$@" >"$file.log" 2>&1
    rc=$?
    log "end $file rc=$rc seconds=$SECONDS"
}
for file in RENKU-N150-{EARLY,RUN002,ROUTE}.txt; do
    if [[ -f $desk/$file && ! -L $desk/$file ]]; then cp "$desk/$file" . || exit 1; fi
done
# Match the entire tail of each producer's stream, including its last LF.
exact_lines() {
    local expected line
    for expected in "$@"; do
        IFS= read -r line && [[ $line == "$expected" ]] || return 1
    done
    if IFS= read -r line || [[ -n $line ]]; then return 1; fi
}
# Only the desktop boot ledger from this commit and this session.
ledger() {
    local line sid= tag= count=0 half
    local -a stages=(owner_module pci_reserve n150_open attach desktop_start desktop_bind)
    [[ $build != 0000000000000000000000000000000000000000 ]] || return 1
    [[ -s RENKU-N150-ROUTE.txt && -s RENKU-N150-RUN002.txt && -s RENKU-N150-EARLY.txt ]] || return 1
    while IFS= read -r line; do
        case $count in
            0) [[ $line == format=renku_desktop_1 ]] || return 1 ;;
            1) tag=$line ;;
            2) sid=${line#candidate_session_v1=}
               [[ $line == candidate_session_v1=* && $sid =~ ^[0-9a-f]{32}$ &&
                  $tag == "candidate_telemetry=15 build=$build sid=$sid" &&
                  ${sid:0:16} != "${sid:16}" ]] || return 1
               for half in "${sid:0:16}" "${sid:16}"; do
                   [[ $half != 0000000000000000 && $half != ffffffffffffffff ]] || return 1
               done ;;
            [3-8]) [[ $line == "route=${stages[count-3]} status=0" ]] || return 1 ;;
            9) [[ $line == route_capture=complete ]] || return 1 ;;
            10) [[ $line == route_context=end ]] || return 1 ;;
            *) return 1 ;;
        esac
        ((++count))
    done <RENKU-N150-ROUTE.txt
    ((count==11)) && [[ -z $line ]] || return 1
    # EARLY and RUN002 inherit the same successful n150-report bytes.
    # A tag alone cannot override an unsuccessful candidate or an old run.
    local early pci=0
    {
        IFS= read -r early <&3 && [[ $early == capture_stage=early ]] || return 1
        IFS= read -r early <&3 && [[ $early == n150_report_exit=0 ]] || return 1
        while IFS= read -r line; do
            IFS= read -r early <&3 && [[ $early == "$line" ]] || return 1
            case $line in
                "$tag") break ;;
                'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0') ((++pci)) ;;
                pci_8086_*|candidate_*|capture*|n150_report_exit=*|desktop_profile_*|*QUARANTINED*) return 1 ;;
            esac
        done
        [[ $line == "$tag" && $pci == 1 ]] || return 1
        exact_lines "candidate_session_v1=$sid" candidate_early=NOT_RUN <&3 || return 1
        exact_lines "candidate_session_v1=$sid" candidate_execution=NOT_RUN \
            "candidate_m2_v3=NOT_RUN build=$build" "desktop_profile_v1=active build=$build sid=$sid" \
            'capture_stage=final early=recorded session=v1' n150_report_exit=0 candidate_report_exit=0 \
            capture=complete || return 1
    } <RENKU-N150-RUN002.txt 3<RENKU-N150-EARLY.txt
    log "build=$build sid=$sid route=complete"
}

logdir=$(finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
fatal=
media=unknown
iris=unknown
snapshot() {
    local line body file=$1 re='^([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} )?KERN: (.+)$'
    local -a list=()
    local n=0
    [[ -n $logdir && -r $logdir/syslog ]] || { fatal=syslog_unavailable; return 1; }
    while IFS= read -r line; do
        case $line in
            *"KERN: <DROP>"*|*"DMAR FAULT"*|*"n150_session_refused"*|*"n150_render: "*|*"KERN: N150_BCS_FAILED"*|*"KERN: N150_PEER "*" paused=1 "*|*"KERN: N150_"*" returned=0 "*)
                fatal=lost_or_unsafe_log ;;
        esac
        [[ $line =~ $re ]] || continue
        body=${BASH_REMATCH[2]}
        case $body in
            'N150_IRIS authority=absent delegated=0') iris=absent ;;
            'N150_IRIS authority=ready delegated=0') iris=ready ;;
            'N150_MEDIA authority=absent delegated=0 profiles=0') media=absent ;;
            'N150_MEDIA authority=ready reference_profiles='*' delegated=0') media=ready ;;
            N150_BCS_*|N150_PEER\ *|N150_RENDER_PRE\ *|N150_RCS_*|N150_VCS_*|N150_MEDIA_RETURN\ *|\
            'app_server TL18 frame_'*|'app_server TL18 compose_'*|n150_sid=*" n150_route "*) ;;
            *) continue ;;
        esac
        ((++n<=16000)) || { fatal=log_limit; break; }
        list+=("$body")
    done <"$logdir/syslog"
    printf '%s\n' "${list[@]}" >"$file.log" || exit 1
    [[ -z $fatal ]]
}
# Count only kernel completions for one stable app_server client.
latest() {
    local line re='^N150_BCS_WORK gen=([1-9][0-9]*) client=([1-9][0-9]*) seq=([1-9][0-9]*) fills=([0-9]+) copies=([0-9]+) regions=([0-9]+) verified=1$'
    # app_server snapshots and the kernel's 16-job samples do not align.
    # Match frame_layers to its own frame_total, then wait for a kernel
    # sample covering that completion. Keep pending counts in the baseline.
    local total='^app_server TL18 frame_total gen=([1-9][0-9]*) client=([1-9][0-9]*) src=[0-9]+ dst=[0-9]+ submit=([0-9]+) complete=([0-9]+) ctl=[0-9]+ exec=[0-9]+ verified=([0-9]+) '
    local layer='^app_server TL18 frame_layers requests=([0-9]+) verified=([0-9]+) pixels=[0-9]+ gather_B=[0-9]+ complete=([0-9]+)$'
    local paired=0 pending=0
    gen=0 client=0 seq=0 fills=0 copies=0 regions=0 layers=0 seen_layers=0
    [[ -r $1.log ]] || { fatal=${fatal:-syslog_unavailable}; return 1; }
    while IFS= read -r line; do
        if [[ $line =~ $re ]]; then
            ((gen==0 || (gen==BASH_REMATCH[1] && client==BASH_REMATCH[2] &&
                seq<BASH_REMATCH[3] && fills<=BASH_REMATCH[4] && copies<=BASH_REMATCH[5] &&
                regions<=BASH_REMATCH[6]))) || { fatal=stale_sequence; return 1; }
            gen=${BASH_REMATCH[1]} client=${BASH_REMATCH[2]} seq=${BASH_REMATCH[3]}
            fills=${BASH_REMATCH[4]} copies=${BASH_REMATCH[5]} regions=${BASH_REMATCH[6]}
        elif [[ $line == 'app_server TL18 frame_total '* ]]; then
            paired=0
            if [[ $line =~ $total && ${BASH_REMATCH[1]} == "$gen" && ${BASH_REMATCH[2]} == "$client" &&
                  ${BASH_REMATCH[3]} == "${BASH_REMATCH[4]}" && ${BASH_REMATCH[4]} == "${BASH_REMATCH[5]}" ]]; then
                paired=${BASH_REMATCH[4]}
            fi
        elif [[ $line == 'app_server TL18 frame_layers '* ]]; then
            if [[ $line =~ $layer && ${BASH_REMATCH[3]} == "$paired" ]] &&
                ((paired>0 && BASH_REMATCH[2]>=seen_layers && BASH_REMATCH[2]<=paired &&
                  BASH_REMATCH[2]<=BASH_REMATCH[1])); then
                pending=$paired seen_layers=${BASH_REMATCH[2]}
            fi
            paired=0
        fi
        if ((pending && pending<=seq)); then layers=$seen_layers; pending=0; fi
    done <"$1.log"
    log "$1 gen=$gen client=$client seq=$seq fills=$fills copies=$copies regions=$regions layers=$layers"
}

report=$testdata/n150_suite_report
# Same complete records as view-report.py, from the fixed 400x256 scene.
timings() {
    local IFS=/ value total=0 count=0
    [[ $1 =~ ^[0-9]+(/[0-9]+)*$ ]] || return 1
    for value in $1; do
        [[ $value =~ ^(0|[1-9][0-9]{0,7})$ ]] || return 1
        ((total+=value, ++count))
    done
    ((count==$2 && total<=60000000))
}
view_ok() {
    local line sync reads
    local re='^TL18_VIEW_TIMES screen=1920x1200 sync_us=([0-9/]{31,143}) read_us=([0-9/]{33,152})$'
    {
        IFS= read -r line && [[ $line == 'TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 bad_rgb=0 bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED' ]] || return 1
        IFS= read -r line && [[ $line =~ $re ]] || return 1
        sync=${BASH_REMATCH[1]} reads=${BASH_REMATCH[2]}
        if IFS= read -r line || [[ -n $line ]]; then return 1; fi
    } <"$1.log"
    timings "$sync" 16 && timings "$reads" 17
}
bench() {
    local route=view line
    if [[ $1 == cpu ]]; then route=cpu_bitmap; fi
    run "$1" "$bin" "--$1" window 480
    ((rc==0)) && IFS= read -r line <"$1.log" &&
        [[ $line == "TL18_RUN route=$route w=960 h=640 count=480 period_us="* ]] &&
        "$report" "$1" >>metrics.txt
}
stable() { ((gen==g && client==c && seq>0)); }
summary "N150 ${build:0:10}  |  scanout timing unmeasured"
if ! ledger; then fatal=boot_ledger_incomplete; fi
snapshot kernel
if [[ -z $fatal ]]; then
    bench cpu && summary "CPU   SOFTWARE  480 steps" || summary "CPU   FAIL  see cpu.log"
    sleep 1
    snapshot before
    latest before
    g=$gen c=$client first=$seq f=$fills k=$copies r=$regions l=$seen_layers
    if [[ -z $fatal ]]; then
        run view "$bin" --check-view
        if ((rc!=0)) || ! view_ok view; then
            fatal=view_or_orientation
        else
            sleep 1
            if snapshot kernel && latest kernel; then
                if ((g!=0)) && { ! stable || ((seq<first)); }; then fatal=owner_or_log_lost
                elif ! bench server; then fatal=window_benchmark
                fi
            fi
        fi
    fi
    sleep 1
    snapshot desktop
    latest desktop
    if [[ -z $fatal ]] && ((g==0 && gen>0)); then g=$gen c=$client; fi
    if [[ -n $fatal ]]; then
        summary "2D    FAIL  $fatal"
    elif stable && ((seq>first && fills>f && copies>k && regions>r)); then
        summary "2D    PASS  BCS0 $((seq-first)) jobs, fill/copy, RGB checked"
    elif stable && ((seq>first)); then
        summary "2D    BLOCKED  partial GPU coverage, see protocol.txt"
    elif ((gen==0)); then
        summary "2D    SOFTWARE  no BCS0 completion"
        fatal=no_BCS_receipt
    else
        summary "2D    BLOCKED  no fresh BCS0 receipt"
        fatal=stale_BCS
    fi
    if [[ -z $fatal ]] && stable && ((seq>first && layers>l)); then
        summary "Layers PASS  $((layers-l)) verified opaque batches only"
    else
        summary "Layers BLOCKED  no paired layer delta"
    fi
else
    summary "2D / Layers BLOCKED  $fatal"
fi

# Pair the app_server response with a new engine receipt and BCS0 return.
peer() {
    local label=$1 file=$2 flag=$3 op=$4 proof=$5 redraw=$6
    [[ -z $fatal ]] || { summary "$label NOT TESTED  $fatal"; return; }
    local prev=$seq line answer= actual=0 returned=0 observed=0 responses=0 old=0
    local re="^TL18_QUAL op=$op ok=([01]) completed=([1-9][0-9]*) elapsed_us=([1-9][0-9]*) gen=$g client=$c completed_before=([1-9][0-9]*)$"
    snapshot after
    latest after
    if [[ -n $fatal ]] || ! stable; then
        fatal=owner_or_log_lost
        summary "$label BLOCKED  $fatal"
        return
    fi
    prev=$seq
    while IFS= read -r line; do
        [[ $line == "N150_PEER op=$op "* || $line == "${proof%% *} "* ]] && ((++old))
    done <after.log
    if ((old)); then summary "$label BLOCKED  already exercised"; return; fi
    run "$file" "$bin" "$flag"
    local status=$rc
    while IFS= read -r line; do
        if [[ $line =~ $re ]]; then
            [[ ${BASH_REMATCH[2]} == "${BASH_REMATCH[4]}" ]] || continue
            ((++responses))
            answer=${BASH_REMATCH[2]} actual=${BASH_REMATCH[1]}
        fi
    done <"$file.log"
    sleep 1
    snapshot kernel
    if [[ -n $fatal ]] || ((responses!=1 || answer<prev)); then
        fatal=${fatal:-peer_reply_unknown}
        summary "$label FAIL  $fatal"
        return
    fi
    run "$redraw" "$bin" --check-view
    if ((rc!=0)) || ! view_ok "$redraw"; then
        fatal=redraw_after_peer
        summary "$label FAIL  $fatal"
        return
    fi
    sleep 1
    snapshot kernel
    latest kernel
    local binding="gen=$g client=$c completed_before=$answer"
    local all=0 decisions=0 resumed=0 denied=0
    while IFS= read -r line; do
        case $line in
            "${proof%% *} "*)
                ((++all))
                [[ $line == "$proof $binding" ]] && ((++observed)) ;;
            "N150_PEER op=$op "*)
                ((++decisions))
                [[ $line == "N150_PEER op=$op rc=0 paused=0 $binding" && $observed == 1 ]] && ((++returned))
                [[ $line == "N150_PEER op=$op rc=-"*" paused=0 $binding" ]] && ((++denied)) ;;
            "N150_BCS_WORK gen=$g client=$c seq=$((answer+1)) "*)
                ((decisions==1)) && ((++resumed)) ;;
        esac
    done <kernel.log
    if [[ -n $fatal ]] || ! stable || ((seq<=answer || decisions!=1 || resumed!=1)); then
        fatal=resume_unconfirmed
        summary "$label FAIL  $fatal"
    elif ((actual && status==0 && all==1 && observed==1 && returned==1)); then
        summary "$label PASS  fixed workload, STOP + BCS0 return"
    elif ((!actual && status && all==0 && denied==1)); then
        summary "$label BLOCKED  kernel refused before dispatch"
    else
        summary "$label FAIL  receipt or pixels, see $file.log"
    fi
}
if [[ $iris == ready ]]; then
    summary "RCS0 BLOCKED  private Iris reserved"
else
    peer RCS0 rcs --qualify-rcs 65538 'N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=1' resume
fi
if [[ $media == ready ]]; then
    summary "VCS0 IP BLOCKED  private VD0 reserved"
else
    peer "VCS0 IP" vcs --qualify-vcs-ip 65539 'N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1' return
fi

# A previous client may report success just as the owner loses its lease.
# Check the same BCS owner before another dispatch, including on GL rc=77.
owner_snapshot() {
    local previous_seq=$seq
    if snapshot kernel && latest kernel && stable && ((seq>=previous_seq)); then return 0; fi
    fatal=${fatal:-owner_or_log_lost}
    return 1
}
# The Iris client independently validates context identity and fence
# progression around every dispatch/draw, then reads the entire result.
gl() {
    local file=$1 flag=$2 count=$3 mark=$4 result=$5
    local got=0 line matched=0 reason=unsupported bad=0 previous=0 n pixels delta completed
    local compute='^IRIS_RCS_COMPUTE new_requests=([1-9][0-9]{0,17}) completed=([1-9][0-9]{0,17})$'
    local frame="^IRIS_RCS_${mark}([1-9][0-9]?) completed=([1-9][0-9]{0,17}) submitted=([1-9][0-9]{0,17}) pixels=([1-9][0-9]{0,6})"
    if [[ $file == texture ]]; then frame+=' new_requests=([1-9][0-9]{0,17})'; fi
    frame+='$'
    if [[ -n $fatal ]] || ! owner_snapshot; then summary "GL $file NOT TESTED  $fatal"; return; fi
    run "$file" "$mesa" "$flag"
    local status=$rc
    sleep 1
    if ! owner_snapshot; then summary "GL $file FAIL  $fatal"; return; fi
    while IFS= read -r line; do
        case $line in
            "IRIS_RCS_$mark"*)
                ((++got))
                if ((matched)); then bad=1; fi
                if [[ $file == compute ]]; then
                    [[ $line =~ $compute ]] && ((BASH_REMATCH[1]<=BASH_REMATCH[2])) || bad=1
                    continue
                fi
                [[ $line =~ $frame ]] || { bad=1; continue; }
                # Two independent EGL opens. A fresh owner can restart its
                # counter only at the start of each cycle.
                n=$(((got-1)%(count/2)+1))
                if ((n==1)); then previous=0; fi
                completed=${BASH_REMATCH[2]}
                delta=1
                if [[ $file == texture ]]; then
                    pixels=$((n>16?2304000:16384)) delta=${BASH_REMATCH[5]}
                elif ((n>=5 && n<=8)); then pixels=1280
                elif ((n>=9 && n<=12)); then pixels=1152
                else pixels=1024
                fi
                ((BASH_REMATCH[1]==got && completed==BASH_REMATCH[3] && BASH_REMATCH[4]==pixels &&
                   completed-previous>=delta)) || bad=1
                previous=$completed ;;
            "PASS adapter=iris-46d4 cycles=2 $result rcs_receipts=$count scanout=NOT_RUN") ((++matched)) ;;
            "UNSUPPORTED stage="*) reason=${line#*=}; if ((status!=77)); then bad=1; fi ;;
            IRIS_TEXTURE_METRICS*) printf '%s\n' "$line" >>metrics.txt ;;
            IRIS_RCS_*|FAIL*|PASS*) bad=1 ;;
        esac
    done <"$file.log"
    if ((status==0 && !bad && got==count && matched==1)) && [[ $iris == ready ]]; then
        summary "GL $file PASS  $got Iris completions"
    elif ((status==77 && !bad && got==0 && matched==0)); then
        summary "GL $file BLOCKED  iris_authority=$iris $reason"
    else
        summary "GL $file FAIL  rc=$status receipts=$got"
        fatal=Iris_state_uncertain
    fi
}
run loader "$mesa" --verify-loader
loader=$rc
run reference "$mesa" --texture-software
if ((loader==0 && rc==0)) && [[ $(<reference.log) == *'texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN'* ]]; then
    summary "EGL reference SOFTWARE  32 textures, 4 panel frames (NV12/P010)"
elif ((rc==77)); then
    summary "EGL reference BLOCKED  softpipe"
else
    summary "EGL reference FAIL  loader=$loader rc=$rc"
fi
gl compute --compute-iris 2 'COMPUTE ' 'compute=2 checked_words=6144'
gl draw --require-iris 32 'FRAME=' 'contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32'
gl texture --texture-iris 36 'TEXTURE=' 'contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2'

# A worker alone cannot certify VCS. Join its process ID with the single
# park receipt of the matching profile, epoch and team for this boot.
video_receipt() {
    local id=$1 row=$2 line pid=0 launches=0 matches=0 profile=0 fmt=NV12 n=8
    [[ $media == ready && -z $fatal && -s video/$id.log ]] || return 1
    case $id in
        h264-ip) profile=1024 ;;
        hevc-main) profile=8 ;;
        hevc-main10) profile=16 fmt=P010 ;;
        vp9-8) profile=32 n=9 ;;
        vp9-10) profile=64 n=9 fmt=P010 ;;
        *) return 1 ;; # No independently validated AVP completion on this stepping.
    esac
    [[ $row == "VIDEO $id BLOCKED reason=VCS_receipt_missing path=VA format=$fmt decoded=$n synced=$n retired=$n pixels=OK close=OK drops=0 repeats=$((n-8)) check_fps="* ]] || return 1
    while IFS= read -r line; do
        if [[ $line =~ ^suite_pid=([1-9][0-9]*)$ ]]; then pid=${BASH_REMATCH[1]}; ((++launches)); fi
    done <"video/$id.log"
    ((launches==1)) || return 1
    # NativeMediaPort::nextMedia advances only HCP/tile serials. AVC
    # numbers its eight submissions in NativeVcsEngine instead.
    local last=8 mask=0 avc=1536 allowed=$((1536|8|16|32|64))
    if ((profile==1024)); then last=0; fi
    local expected="^N150_MEDIA_RETURN gen=$g profile=$profile team=$pid file=[1-9][0-9]* last=$last stop=8 returned=1$"
    local reference='^N150_MEDIA authority=ready reference_profiles=([1-9][0-9]{0,3}) delegated=0$'
    while IFS= read -r line; do
        if [[ $line == "N150_MEDIA authority="* ]]; then
            [[ $mask == 0 && $line =~ $reference ]] || return 1
            mask=${BASH_REMATCH[1]}
        elif [[ $line == "N150_MEDIA_RETURN gen=$g "* ]]; then
            [[ $line =~ $expected ]] || return 1
            ((++matches))
        fi
    done <kernel.log
    # Mirror MediaReference::valid. AVC must advertise IDR and IP together.
    ((matches==1 && (mask&profile) && !(mask&~allowed) &&
        (!(mask&avc) || (mask&avc)==avc)))
}
if [[ -z $fatal ]] && owner_snapshot; then
    run video /bin/bash "$testdata/run.sh" "$dir"
    video_rc=$rc
    sleep 1
    snapshot kernel
    log "video_rc=$video_rc media_authority=$media iris_authority=$iris"
    if ((video_rc!=0)); then summary "Video suite FAIL  rc=$video_rc see video.log"; fi
fi
for id in h264-ip hevc-main hevc-main10 vp9-8 vp9-10 av1-8 av1-10; do
    hits=0
    if [[ -s video/SUMMARY.txt ]]; then
        while IFS= read -r line; do
            if [[ $line == "VIDEO $id "* ]]; then row=$line; ((++hits)); fi
        done <video/SUMMARY.txt
    fi
    if ((hits!=1)); then summary "$id NOT TESTED  ${fatal:-video_summary_missing}"; continue; fi
    printf '%s\n' "$row" >>metrics.txt
    case $row in
        *' SOFTWARE '*) summary "$id SOFTWARE  VA unavailable ($media)" ;;
        *' BLOCKED '*)
            if video_receipt "$id" "$row"; then summary "$id PASS  VCS0, pixels, release"
            else detail=${row#*reason=}; summary "$id BLOCKED  ${detail%% *} ($media)"; fi ;;
        *' NOT TESTED '*) summary "$id NOT TESTED  previous operation unresolved" ;;
        *) summary "$id FAIL  see video/$id.log" ;;
    esac
done
log "finished seconds=$SECONDS stop=${fatal:-none}"
"$report" archive || exit 1
exit 0
