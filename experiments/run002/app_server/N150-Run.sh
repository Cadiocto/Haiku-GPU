#!/bin/bash
# SPDX-License-Identifier: MIT
# Started manually via the desktop app. The boot capture never calls this file.
set -u
set -f
umask 077
unset N150_WINDOW_OUTPUT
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
    local file=$1 attempt
    shift
    log "begin $file seconds=$SECONDS"
    for ((attempt=0; ; ++attempt)); do
        "$@" >"$file.log" 2>&1
        rc=$?
        # The packaged --check-view reserves 75 for GUI readiness,
        # before creating its window. Never repeat a draw or a peer.
        [[ $rc == 75 && $file != vld* && $1 == "$bin" && $2 == --check-view && $attempt -lt 3 &&
           ! -s $file.log ]] || break
        sleep 1 && snapshot kernel && latest kernel || break
        if ((g!=0)) && ! stable; then fatal=owner_or_log_lost; break; fi
        log "wait $file gui=75 seconds=$SECONDS"
    done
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
    local early last= pci=0 inventory=0 dmar=0 topology=0 screen=0
    local efi='^efi_boot_inventory=valid records=[1-9][0-9]* bytes=[1-9][0-9]* authority=none$'
    {
        IFS= read -r early <&3 && [[ $early == capture_stage=early ]] || return 1
        IFS= read -r early <&3 && [[ $early == n150_report_exit=0 ]] || return 1
        while IFS= read -r line; do
            IFS= read -r early <&3 && [[ $early == "$line" ]] || return 1
            [[ -n $last || $line == 'RENKU-N150 RUN002 read-only report v5' ]] || return 1
            case $line in
                "$tag") break ;;
                efi_boot_inventory=*) [[ $line =~ $efi ]] || return 1; ((++inventory)) ;;
                'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0') ((++pci)) ;;
                'dmar=confirmed source=ACPICA stage=parsed status=0') ((++dmar)) ;;
                'DRHD=2 RMRR=1 address_bits=39') ((++topology)) ;;
                'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed') ((++screen)) ;;
                pci_*|dmar=*|DRHD=*|boot_layout=*|candidate_*|capture*|n150_report_exit=*|desktop_profile_*|submission_*|*QUARANTINED*) return 1 ;;
            esac
            last=$line
        done
        [[ $line == "$tag" && $last == 'probe_only submission_enabled=0 see_candidate_execution=1 '* &&
           $pci == 1 && $inventory == 1 && $dmar == 1 && $topology == 1 && $screen == 1 ]] || return 1
        exact_lines "candidate_session_v1=$sid" candidate_early=NOT_RUN <&3 || return 1
        exact_lines "candidate_session_v1=$sid" candidate_execution=NOT_RUN \
            "candidate_m2_v3=NOT_RUN build=$build" "desktop_profile_v1=active build=$build sid=$sid" \
            'capture_stage=final early=recorded session=v1' n150_report_exit=0 candidate_report_exit=0 \
            capture=complete || return 1
    } <RENKU-N150-RUN002.txt 3<RENKU-N150-EARLY.txt
    session=$sid
    log "build=$build sid=$sid route=complete"
}

logdir=$(finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
fatal=
media=unknown
iris=unknown
board_seen=
continued=0
session=
pci_epoch=0
snapshot() {
    local line body file=$1 re='^([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} )?KERN: (.+)$'
    local -a list=() stages=(owner_module pci_reserve n150_open attach desktop_start desktop_bind)
    local prefix head stamp='[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9] [0-9][0-9]:[0-9][0-9]:[0-9][0-9] '
    local n=0 segment stage=0 current_iris=unknown current_media=unknown mask
    local board= prior= resume_gen= resume_file= resume_seq= r_ok=0 v_ok=0
    local binding='^N150_BOARD_BIND gen=([1-9][0-9]{0,17}) client=([1-9][0-9]{0,9}) seq=([1-9][0-9]{0,17}) iris=([01]) profiles=(0|1536)$'
    local resume='^N150_BCS_WORK gen=([1-9][0-9]*) client=([1-9][0-9]*) seq=([1-9][0-9]*) .* verified=1$'
    local epoch=0 id='([1-9][0-9]{0,17})' flags='([1-9][0-9]{0,2})'
    local pci="^N150_BCS_PCI publisher=$id gen=$id bus=0 slot=2 function=0 class=([1-9][0-9]{0,5}) bar0_flags=$flags bar2_flags=$flags$"
    local ready='^N150_MEDIA authority=ready reference_profiles=([1-9][0-9]{0,3}) delegated=0$'
    [[ -n $logdir ]] || { fatal=syslog_unavailable; return 1; }
    # Keep one rotation as the pinned syslog_daemon does. Never carry a
    # service state across a missing route or a different boot session.
    for segment in "$logdir/syslog.1" "$logdir/syslog"; do
        if [[ $segment == "$logdir/syslog.1" && ! -e $segment ]]; then continue; fi
        [[ -f $segment && -r $segment && ! -L $segment ]] || { fatal=syslog_unavailable; return 1; }
        while IFS= read -r line; do
            # Keep unrelated boot chatter out of the expensive per-row
            # regular expression. A fragment may bisect any marker.
            case $line in
                *n150_*|*N150_*|*"DMAR FAULT"*|*"app_server TL18 "*|\
                *"KERN: <DROP>"*|*"KERN: <TRUNC>"*|*"KERN: "*"KERN: "*) ;;
                *) continue ;;
            esac
            case $line in *"KERN: <DROP>"*|*"KERN: <TRUNC>"*) fatal=lost_or_unsafe_log ;; esac
            # Haiku syslog_sender batches bytes, not lines. At an 8136-byte
            # boundary syslog_daemon adds its header again without a preceding
            # LF. Only remove one such continuation within this physical line.
            case "$line" in
                "KERN: "*"KERN: "*|$stamp"KERN: "*"KERN: "*)
                    prefix=${line%%KERN: *}
                    body=${line#*KERN: }
                    head=${body%%KERN: *}
                    if [ -n "$prefix" ]; then
                        case "$head" in *$stamp) head=${head%$stamp} ;; *) head= ;; esac
                    fi
                    if [ -n "$head" ]; then line="${prefix}KERN: $head${body#*KERN: }"; fi ;;
            esac
            case $line in
                *"KERN: <DROP>"*|*"KERN: <TRUNC>"*|*"DMAR FAULT"*|*"n150_session_refused"*|*"n150_render: "*|\
                *"KERN: app_server TL18 compose_cpu stream_lost=1"|*"KERN: app_server TL18 compose_cpu binding_lost=1"|\
                *"KERN: N150_BCS_FAILED"*|*"KERN: N150_BCS_VD0_UNAVAILABLE "*|*"KERN: N150_BCS_VD0_CACHE "*" pair_ok=0"|\
                *"KERN: N150_PEER "*" paused=1 "*|*"KERN: N150_"*" returned=0 "*|\
                *"KERN: N150_IRIS_RETURN "*" returned=0"|*"KERN: N150_IRIS_DECLINE "*" retained=1")
                    fatal=lost_or_unsafe_log ;;
            esac
            [[ $line =~ $re ]] || continue
            body=${BASH_REMATCH[2]}
            if [[ -n $session && $stage == 0 &&
                  $body != "n150_sid=$session n150_route stage=owner_module status=0 end" ]]; then continue; fi
            case $body in
                n150_sid=*" n150_route "*)
                    if ((stage<6)) && [[ $body == "n150_sid=$session n150_route stage=${stages[stage]} status=0 end" ]]; then
                        ((++stage))
                    elif [[ -n $session && ( $stage != 6 || $body != "n150_sid=$session n150_route stage=desktop_bind status=0 end" ) ]]; then
                        fatal=route_changed
                    fi ;;
                'N150_IRIS '*)
                    [[ $stage == 4 && $current_iris == unknown && $current_media == unknown ]] || fatal=iris_reservation
                    case $body in
                        'N150_IRIS authority=absent delegated=0') current_iris=absent ;;
                        'N150_IRIS authority=ready delegated=0') current_iris=ready ;;
                        *) fatal=iris_reservation ;;
                    esac ;;
                'N150_MEDIA '*)
                    [[ $stage == 4 && $current_iris != unknown && $current_media == unknown ]] || fatal=media_reservation
                    if [[ $body == 'N150_MEDIA authority=absent delegated=0 profiles=0' ]]; then
                        current_media=absent
                    elif [[ $body =~ $ready ]]; then
                        mask=${BASH_REMATCH[1]}
                        ((!(mask&~1656) && (!(mask&1536) || (mask&1536)==1536))) || fatal=media_profile_mask
                        current_media=ready
                    else
                        fatal=media_reservation
                    fi ;;
                N150_BCS_PCI*)
                    if [[ $stage == 4 && $current_media != unknown && $epoch == 0 && $body =~ $pci ]] &&
                        ((BASH_REMATCH[1]<BASH_REMATCH[2] && (BASH_REMATCH[3]>>16)==3 &&
                          BASH_REMATCH[4]<256 && (BASH_REMATCH[4]&7)==4 &&
                          BASH_REMATCH[5]<256 && (BASH_REMATCH[5]&7)==4)); then
                        epoch=${BASH_REMATCH[2]}
                    else fatal=display_PCI_mismatch
                    fi ;;
                N150_BOARD_BIND*)
                    if [[ -z $board && $stage == 6 && $current_iris == absent && $current_media == absent &&
                          $prior =~ $resume ]]; then
                        resume_gen=${BASH_REMATCH[1]} resume_file=${BASH_REMATCH[2]} resume_seq=${BASH_REMATCH[3]}
                    else fatal=board_binding_order; fi
                    if [[ $body =~ $binding && ${BASH_REMATCH[1]} == "$epoch" && $resume_gen == "$epoch" &&
                          ${BASH_REMATCH[2]} == "$resume_file" && ${BASH_REMATCH[3]} == "$resume_seq" ]]; then
                        board=$body
                        if [[ ${BASH_REMATCH[4]} == 1 ]]; then
                            [[ $r_ok == "gen=$epoch client=$resume_file "* ]] || fatal=board_render_source
                            current_iris=ready
                        fi
                        if [[ ${BASH_REMATCH[5]} == 1536 ]]; then
                            [[ $v_ok == "gen=$epoch client=$resume_file completed_before=$((resume_seq-1))" ]] || fatal=board_video_source
                            current_media=ready
                        fi
                    else fatal=board_binding_mismatch; fi ;;
                'N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=1 '*) r_ok=${body#*returned=1 } ;;
                'N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1 '*) v_ok=${body#*returned=1 } ;;
                N150_HCP_*|N150_DESKTOP_END*|N150_IRIS_FILE*|N150_IRIS_RETURN*|N150_IRIS_DECLINE*|N150_BCS_*|N150_PEER_SKIP\ *|N150_PEER\ *|N150_RENDER_PRE\ *|N150_RCS_*|N150_VCS_*|N150_MEDIA_RETURN\ *|\
                'app_server TL18 frame_'*|'app_server TL18 compose_'*|'app_server N150_WINDOW_BLT '*) ;;
                *) continue ;;
            esac
            ((++n<=16000)) || { fatal=log_limit; break 2; }
            list+=("$body")
            prior=$body
        done <"$segment" || { fatal=syslog_unavailable; return 1; }
        # A nonempty tail on the active syslog can still be in flight.
        # Once rotated, a partial KERN line is final. A new file cannot
        # authenticate the missing bytes. Do not lose or splice a receipt.
        if [[ $segment == "$logdir/syslog.1" && -n $line ]] && ((stage)); then
            case $line in
                "KERN: "*|$stamp"KERN: "*) fatal=lost_or_unsafe_log ;;
            esac
        fi
    done
    printf '%s\n' "${list[@]}" >"$file.log" || exit 1
    [[ -n $session ]] || { fatal=boot_ledger_incomplete; return 1; }
    if [[ $stage != 6 || $current_iris == unknown || $current_media == unknown ]]; then
        fatal=${fatal:-route_or_service_missing}
    fi
    if [[ -n $fatal ]]; then return 1; fi
    if [[ $pci_epoch != 0 && $epoch != "$pci_epoch" ]]; then fatal=display_PCI_lost; return 1; fi
    if [[ -n $board_seen && $board_seen != "$board" ]]; then fatal=board_binding_lost; return 1; fi
    board_seen=$board
    if [[ -n $board && $current_media == ready ]]; then continued=1; fi
    iris=$current_iris media=$current_media pci_epoch=$epoch
}
# Count only kernel completions for one stable app_server client.
latest() {
    local line re='^N150_BCS_WORK gen=([1-9][0-9]*) client=([1-9][0-9]*) seq=([1-9][0-9]*) fills=([0-9]+) copies=([0-9]+) regions=([0-9]+) verified=1$'
    # app_server snapshots and the kernel's 16-job samples do not align.
    # Match frame_layers to its own frame_total, then wait for a kernel
    # sample covering that completion. Keep pending counts in the baseline.
    local total='^app_server TL18 frame_total gen=([1-9][0-9]*) client=([1-9][0-9]*) src=([1-9][0-9]+) dst=([1-9][0-9]+) submit=([1-9][0-9]*) complete=([1-9][0-9]*) ctl=[0-9]+ exec=[0-9]+ verified=([1-9][0-9]*) '
    local layer='^app_server TL18 frame_layers requests=([0-9]+) verified=([0-9]+) pixels=[0-9]+ gather_B=[0-9]+ complete=([0-9]+)$'
    local paired=0 pending=0
    if [[ $1 == desktop ]]; then win_seq=0; fi
    gen=0 client=0 seq=0 fills=0 copies=0 regions=0 layers=0 seen_layers=0
    [[ -r $1.log ]] || { fatal=${fatal:-syslog_unavailable}; return 1; }
    while IFS= read -r line; do
        if [[ $line =~ $re ]]; then
            [[ $pci_epoch == 0 || $pci_epoch == "${BASH_REMATCH[1]}" ]] || { fatal=display_generation; return 1; }
            ((gen==0 || (gen==BASH_REMATCH[1] && client==BASH_REMATCH[2] &&
                seq<BASH_REMATCH[3] && fills<=BASH_REMATCH[4] && copies<=BASH_REMATCH[5] &&
                regions<=BASH_REMATCH[6]))) || { fatal=stale_sequence; return 1; }
            gen=${BASH_REMATCH[1]} client=${BASH_REMATCH[2]} seq=${BASH_REMATCH[3]}
            fills=${BASH_REMATCH[4]} copies=${BASH_REMATCH[5]} regions=${BASH_REMATCH[6]}
            # A cumulative sample may cover 15 jobs from before --server.
            # Exclude that first sample from the measured window delta.
            if [[ $1 == desktop ]] && ((seq>checkpoint && !win_seq)); then
                win_seq=$seq win_f=$fills win_c=$copies win_r=$regions
            fi
        elif [[ $line == 'app_server TL18 frame_total '* ]]; then
            paired=0
            if [[ $line == *' failed=0' && $line =~ $total && ${BASH_REMATCH[1]} == "$gen" &&
                  ${BASH_REMATCH[2]} == "$client" && ${BASH_REMATCH[5]} == "${BASH_REMATCH[6]}" &&
                  ${BASH_REMATCH[6]} == "${BASH_REMATCH[7]}" ]] &&
                ((client<4294967296 && BASH_REMATCH[3]==((client+1)<<32)-2 &&
                  BASH_REMATCH[4]==((client+1)<<32)-1)); then
                paired=${BASH_REMATCH[6]}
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

# Kernel output goes through a low-priority sender with a five-second
# wakeup fallback. Wait only for missing records. Never rerun a workload.
wait_work() {
    local file=$1 watermark=$2 attempt
    for ((attempt=0;attempt<6;++attempt)); do
        sleep 1 || { fatal=syslog_wait; return 1; }
        snapshot "$file"
        latest "$file"
        [[ -z $fatal ]] || return 1
        if ((seq>watermark)) && { [[ $file != desktop ]] || ((seq>win_seq)); }; then return 0; fi
    done
    # The caller distinguishes no work, stale work and no BCS return.
}
wait_record() {
    local prefix=$1 suffix=${2:-} attempt line
    for ((attempt=0;attempt<6;++attempt)); do
        sleep 1 || { fatal=syslog_wait; return 1; }
        snapshot kernel || return 1
        while IFS= read -r line; do
            if [[ $line == "$prefix"*"$suffix" ]]; then return 0; fi
        done <kernel.log
    done
    fatal=syslog_timeout
    return 1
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
# A first layer sample can contain only old work from boot or the CPU run.
# Require two samples inside the moving window, using the same system_time()
# clock as TL18_STEP. Match frame_total, frame_clock and frame_layers in
# ReportDesktopTraffic order. The upper completion must be covered by BCS.
window_samples() {
    local row start=0 end=0 at=0 angle=0 complete=0 req=0 prev=0 turn=0
    local low=0 last=0 pixels=0 finish=0 first_seq=0 rows=0 matched=0 expect=0 bad=0
    local f0=0 c0=0 b0=0 p0=0 f1=0 c1=0 b1=0 p1=0
    local total="^app_server TL18 frame_total gen=$g client=$c src=$(((c+1)*4294967296-2)) dst=$(((c+1)*4294967296-1)) submit=([1-9][0-9]*) complete=([1-9][0-9]*) ctl=[0-9]+ exec=[0-9]+ verified=([1-9][0-9]*) .* requests=([1-9][0-9]*) .* failed=0$"
    local clock='^app_server TL18 frame_clock at_us=([1-9][0-9]{0,17}) angle=(90|270) requests=([1-9][0-9]*) complete=([1-9][0-9]*)$'
    local layer='^app_server TL18 frame_layers requests=([0-9]+) verified=([0-9]+) pixels=([0-9]+) gather_B=[0-9]+ complete=([1-9][0-9]*)$'
    local window="^app_server N150_WINDOW_BLT gen=$g client=$c seq=([1-9][0-9]*) fills=([0-9]+) copies=([0-9]+) batches=([0-9]+) pixels=([0-9]+)$"
    while IFS= read -r row; do
        case $row in
            'TL18_STEP n=0 '*) start=${row#* start_us=}; start=${start% end_us=*} ;;
            'TL18_STEP n=479 '*) end=${row##* end_us=} ;;
        esac
    done <server.log
    ((start<end)) || return 1
    while IFS= read -r row; do
        case $row in
            'app_server TL18 frame_total '*)
                expect=0 at=0 complete=0
                if [[ $row =~ $total ]] && ((BASH_REMATCH[1]==BASH_REMATCH[2] &&
                        BASH_REMATCH[2]==BASH_REMATCH[3] && BASH_REMATCH[2]<=seq)); then
                    complete=${BASH_REMATCH[2]} req=${BASH_REMATCH[4]}
                fi ;;
            'app_server TL18 frame_clock '*)
                at=0
                if [[ $row =~ $clock ]] && ((complete==BASH_REMATCH[4] && req==BASH_REMATCH[3] &&
                        start<=BASH_REMATCH[1] && BASH_REMATCH[1]<=end)); then
                    at=${BASH_REMATCH[1]} angle=${BASH_REMATCH[2]}
                fi ;;
            'app_server TL18 frame_layers '*)
                ((at)) || continue
                [[ $row =~ $layer ]] && ((BASH_REMATCH[4]==complete && BASH_REMATCH[1]>=BASH_REMATCH[2] &&
                    BASH_REMATCH[2]<=complete && BASH_REMATCH[3]>=BASH_REMATCH[2])) || return 1
                if ((prev)); then
                    ((at>prev && turn==angle && complete>=finish && BASH_REMATCH[2]>=last &&
                        BASH_REMATCH[2]-last<=complete-finish && BASH_REMATCH[3]>=pixels &&
                        BASH_REMATCH[3]-pixels>=BASH_REMATCH[2]-last)) || return 1
                else
                    low=${BASH_REMATCH[2]} turn=$angle first_seq=$complete
                fi
                prev=$at finish=$complete last=${BASH_REMATCH[2]} pixels=${BASH_REMATCH[3]}
                at=0 complete=0 expect=1
                ((++rows)) ;;
            'app_server N150_WINDOW_BLT '*)
                ((expect)) || continue
                expect=0
                if [[ ! $row =~ $window ]]; then bad=1; continue; fi
                if ((BASH_REMATCH[1]!=finish || BASH_REMATCH[2]<f1 || BASH_REMATCH[3]<c1 ||
                    BASH_REMATCH[4]<b1 || BASH_REMATCH[5]<p1 ||
                    BASH_REMATCH[2]+BASH_REMATCH[3]+BASH_REMATCH[4]+last>finish)); then bad=1; fi
                f1=${BASH_REMATCH[2]} c1=${BASH_REMATCH[3]} b1=${BASH_REMATCH[4]} p1=${BASH_REMATCH[5]}
                if ((!matched)); then f0=$f1 c0=$c1 b0=$b1 p0=$p1; fi
                ((++matched)) ;;
        esac
    done <desktop.log
    ((rows>=2 && last<=layers && low>=l && finish>checkpoint)) || return 1
    win_layers=$((last-low))
    # WindowBuffer copies, single fills and three-rectangle fill batches
    # are distinct from layer jobs. Never infer them from BCS totals alone.
    if ((!bad && matched==rows)); then
        wf=$((f1-f0)) wc=$((c1-c0)) wb=$((b1-b0)) wp=$((p1-p0))
        if ((wf>0 && wf<=120 && wc>0 && wc<=240 && wb>0 && wb<=120 &&
                wf+wc+wb+win_layers<=finish-first_seq &&
                wp==wf*256*128+wc*959*639+wb*(379*32+923*48))); then
            window_ok=1
        fi
    fi
    return 0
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
    g=$gen c=$client first=$seq checkpoint=$seq l=$seen_layers win_seq=0
    if [[ -z $fatal ]]; then
        run view "$bin" --check-view
        if ((rc==75)) && [[ -z $fatal ]]; then
            fatal=GUI_unavailable
        elif ((rc!=0)) || ! view_ok view; then
            fatal=${fatal:-view_or_orientation}
        else
            sleep 1
            if snapshot kernel && latest kernel; then
                checkpoint=$seq
                if ((g!=0)) && { ! stable || ((seq<first)); }; then fatal=owner_or_log_lost
                elif ! bench server; then fatal=window_benchmark
                fi
            fi
        fi
    fi
    wait_work desktop "$checkpoint"
    if [[ -z $fatal ]] && ((g==0 && gen>0)); then g=$gen c=$client; fi
    bcs_ok=0 window_ok=0 win_layers=0
    if [[ $fatal == GUI_unavailable ]]; then
        summary "2D    BLOCKED  $fatal"
    elif [[ -n $fatal ]]; then
        summary "2D    FAIL  $fatal"
    elif stable && ((win_seq>checkpoint && seq>win_seq && fills>win_f && copies>win_c && regions>win_r)); then
        bcs_ok=1
        summary "2D    PASS  BCS0 $((seq-win_seq)) sampled jobs, fill/copy, RGB checked"
    elif stable && ((seq>first && (!win_seq || seq<=win_seq))); then
        summary "2D    BLOCKED  need two BCS0 samples after view"
    elif stable && ((seq>first)); then
        summary "2D    BLOCKED  partial GPU coverage, see protocol.txt"
    elif ((gen==0)); then
        summary "2D    SOFTWARE  no BCS0 completion"
        fatal=no_BCS_receipt
    else
        summary "2D    BLOCKED  no fresh BCS0 receipt"
        fatal=stale_BCS
    fi
    if [[ -z $fatal ]] && stable && ((seq>checkpoint)); then window_samples; fi
    if [[ -z $fatal ]]; then
        "$report" pacing >>metrics.txt || printf 'N150_PACING status=BLOCKED\n' >>metrics.txt
        "$report" traffic >>metrics.txt || printf 'N150_COPIES status=BLOCKED\n' >>metrics.txt
    fi
    if ((bcs_ok && window_ok)); then
        summary "Window PASS  fills=$wf copies=$wc batches=$wb pixels=$wp"
    else
        summary "Window BLOCKED  need verified window fill, copy and batch deltas"
    fi
    if ((win_layers>0)); then
        summary "Layers PASS  $win_layers verified opaque batches only"
    else
        summary "Layers BLOCKED  need a paired in-window layer delta"
    fi
else
    summary "CPU NOT TESTED  $fatal"
    summary "2D BLOCKED  $fatal"
    summary "Window NOT TESTED  $fatal"
    summary "Layers NOT TESTED  $fatal"
fi

# Independent of the draw completion. Do not claim a usable fixed RCS
# trial when the captured rate brackets cannot agree on any clock.
clock_ok() {
    local elapsed=$1 line pre=0 draw=0 n=0 begin end ticks first=0 a=0 b=0 previous=0
    local lower upper delta lo hi minimum=1 maximum=2147483647 topo=0 enabled=0 i topology
    local power="^N150_RENDER_PRE gen=$g backing=1 pat=3 wa=1 aux=1 dss=([1-9][0-9]?) eu1=([0-9]{1,10}) eu2=([0-9]{1,10}) slices1=([0-9]{1,10}) slices2=([0-9]{1,10})$"
    local read="^N150_RCS_CLOCK gen=$g sample=([0-2]) begin_us=([1-9][0-9]{0,17}) end_us=([1-9][0-9]{0,17}) ticks=(0|[1-9][0-9]{0,19}) valid=1$"
    while IFS= read -r line; do
        case $line in
            N150_RENDER_PRE*)
                [[ $line =~ $power ]] || return 1
                ((!pre && BASH_REMATCH[1]<=63 && BASH_REMATCH[2]==BASH_REMATCH[3] &&
                    BASH_REMATCH[2]<4294967296 && (BASH_REMATCH[2]&255)!=255 &&
                    BASH_REMATCH[4]==BASH_REMATCH[5] && BASH_REMATCH[4]<4294967296 &&
                    (BASH_REMATCH[4]&255)==1)) || return 1
                pre=1
                for ((i=0;i<8;i++)); do
                    if ((!(BASH_REMATCH[2] & (1<<i)))); then ((enabled |= 3<<(2*i))); fi
                done
                topology="^N150_RCS_TOPO gen=$g dss_mask=${BASH_REMATCH[1]} eu_mask_per_dss=$enabled vcs_mask=[15] vecs_mask=[01]$" ;;
            N150_RCS_TOPO*)
                ((pre && !topo && !n && pci_epoch)) && [[ $line =~ $topology ]] || return 1
                topo=1 ;;
            N150_RCS_CLOCK*)
                [[ $line =~ $read ]] || return 1
                ((pre && (!pci_epoch || topo) && n==BASH_REMATCH[1])) || return 1
                begin=${BASH_REMATCH[2]} end=${BASH_REMATCH[3]} ticks=${BASH_REMATCH[4]}
                ((begin<=end && end-begin<=50)) || return 1
                [[ ${#ticks} -lt 20 || $ticks < 18446744069414584320 ]] || return 1
                if ((n==0)); then first=$begin
                else
                    [[ ${#ticks} -gt ${#previous} || ( ${#ticks} == ${#previous} && $ticks > $previous ) ]] || return 1
                    lower=$((begin-b)) upper=$((end-a)) delta=$((ticks-previous))
                    ((lower>=10000 && upper<=1000000 && delta>=1000 && delta<=((upper+1)*2147483647+999999)/1000000)) || return 1
                    # Invert the integer floor/ceil bounds from NativeRcsIrisMeasurements::rate.
                    lo=$(((delta-1)*1000000/(upper+1)+1))
                    hi=$((((delta+1)*1000000-1)/(lower-1)))
                    if ((lo>minimum)); then minimum=$lo; fi
                    if ((hi<maximum)); then maximum=$hi; fi
                fi
                a=$begin b=$end previous=$ticks
                ((++n)) ;;
            N150_RCS_DRAW*) ((n==3 && !draw)) || return 1; draw=1 ;;
        esac
    done <kernel.log
    ((draw && minimum<=maximum && b-first<=elapsed && elapsed<=15000000))
}

# Reconcile the two STOP samples, four cache reads and the return
# with the exact current workload. The repeat display has no new LOAD.
vd0_ok() {
    local expected=$1 row phase sample mi el gfx tag=0 i=0 previous=0 split=0 last_el=0
    local end=$expected
    local input=${2:-kernel} turn=0
    local -a stops=(3 11 19 22 25 33 41 44 47 55 63)
    if [[ $input == vld-kernel ]]; then
        case $vld_base in
            19) stops=("${stops[@]:0:3}") ;;
            41) stops=("${stops[@]:0:7}") ;;
            63) ;;
            *) return 1 ;;
        esac
        ((end>=vld_base && end<=vld_base+3900)) || return 1
        if ((end>vld_base)); then stops+=("$end"); fi
    fi
    if ((expected==11)) || [[ $input != kernel ]]; then expected=3; fi
    local ring="^N150_BCS_VD0_RING gen=$g phase=([01]) mi=([a-f0-9]{8}) gfx=([a-f0-9]{8}) el=([a-f0-9]{8}) ctl=00000000 serial=([0-9]{1,4}) id=([0-9]{1,4})$"
    local cache="mocs3=00000005 l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1"
    while IFS= read -r row; do
        if [[ $row == N150_BOARD_BIND* && $expected == 3 && $end -ge 11 ]]; then
            ((i==7 && !split && tag==3)) && [[ $row == "$board_seen" ]] || return 1
            previous=3 expected=11 split=1 turn=1 i=0
        fi
        [[ $row == N150_BCS_VD0_* ]] || continue
        if ((i==7 && split && expected<end && turn+1<${#stops[@]})); then
            ((tag==expected)) || return 1
            previous=$expected
            ((++turn))
            expected=${stops[turn]} i=0
        fi
        case $i in
            0|5)
                [[ $row =~ $ring ]] || return 1
                phase=$((i/5)) mi=$((16#${BASH_REMATCH[2]})) gfx=$((16#${BASH_REMATCH[3]})) el=$((16#${BASH_REMATCH[4]}))
                ((phase==BASH_REMATCH[1] && mi!=0xffffffff && gfx!=0xffffffff &&
                  (mi&0x300)==0x300 && (gfx&8) && !(el&((1<<30)|(1<<7)|(15<<1)|(15<<17))))) || return 1
                if ((i==0)); then
                    [[ ${BASH_REMATCH[5]} == "$previous" && ${BASH_REMATCH[6]} == "$previous" ]] || return 1
                    if ((previous)); then
                        ((el==last_el && el&1 && (!(el&0xc000) || (!(el&0x3000) && (el&0x8000))))) || return 1
                    else ((!(el&0xc000))) || return 1; fi
                else
                    tag=${BASH_REMATCH[6]} last_el=$el
                    [[ ${BASH_REMATCH[5]} == "$expected" && $tag =~ ^[1-9][0-9]{0,3}$ ]] &&
                        ((tag==(expected-1)%2046+1 && (el&1) &&
                        (!(el&0xc000) || (!(el&0x3000) && (el&0x8000))))) || return 1
                fi ;;
            1|2|3|4)
                phase=$(((i-1)/2)) sample=$(((i-1)%2))
                [[ $row == "N150_BCS_VD0_CACHE gen=$g phase=$phase sample=$sample $cache" ]] || return 1 ;;
            6) [[ $row == "N150_BCS_VD0_BACK gen=$g proof=1 serial=$expected id=$tag" ]] || return 1 ;;
            *) return 1 ;;
        esac
        ((++i))
    done <"$input.log"
    ((i==7 && expected==end && (end<11 || (split && tag==(end-1)%2046+1))))
}

# Pair the app_server response with a new engine receipt and BCS0 return.
peer() {
    local label=$1 file=$2 flag=$3 op=$4 proof=$5 redraw=$6
    [[ -z $fatal ]] || { summary "$label NOT TESTED  $fatal"; return; }
    local prev=$seq line answer= elapsed=0 actual=0 returned=0 observed=0 responses=0 old=0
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
            answer=${BASH_REMATCH[2]} elapsed=${BASH_REMATCH[3]} actual=${BASH_REMATCH[1]}
        fi
    done <"$file.log"
    wait_record "N150_PEER op=$op rc=" " paused=0 gen=$g client=$c completed_before=$answer"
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
    wait_work kernel "$answer"
    local binding="gen=$g client=$c completed_before=$answer"
    local all=0 decisions=0 resumed=0 denied=0
    local skipped=0 why= engine=1
    if [[ $file == vcs ]]; then engine=2; fi
    while IFS= read -r line; do
        case $line in
            "${proof%% *} "*)
                ((++all))
                [[ $line == "$proof $binding" ]] && ((++observed)) ;;
            "N150_PEER_SKIP engine=$engine "*)
                ((++skipped))
                if [[ $line == "N150_PEER_SKIP engine=$engine reason=legacy loaded=0 returned=1 $binding" ]]; then
                    why=legacy
                elif [[ $engine == 1 && $line == "N150_PEER_SKIP engine=1 reason=cold_el loaded=0 returned=1 $binding" ]]; then
                    why=cold_el
                fi ;;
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
    elif ((skipped)); then
        if ((!actual && status && all==0 && denied==1 && skipped==1)) && [[ -n $why ]]; then
            summary "$label BLOCKED  $why before LOAD, BCS0 restored"
        else
            fatal=conflicting_preflight
            summary "$label FAIL  $fatal"
        fi
    elif ((actual && status==0 && all==1 && observed==1 && returned==1)); then
        if [[ $file == rcs ]] && ! clock_ok "$elapsed"; then
            summary "$label BLOCKED  RCS power, topology or clock inconclusive"
        elif [[ $file == vcs ]] && ! vd0_ok 3; then
            summary "$label BLOCKED  VD0 STOP, cache or serial inconclusive"
            fatal=VD0_proof_incomplete
        else
            summary "$label PASS  fixed workload, STOP + BCS0 return"
        fi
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
# Require two fresh measured files and a complete per-file sequence.
# Initializers alone never demonstrate a shader dispatch or a drawn image.
iris_trace() {
    local row stage=0 active=0 team=0 id=0 jobs=0 prefix pos=0 renders=0
    local first_bytes=3032 first_objects=14
    if [[ $file == blend ]]; then first_bytes=2192; fi
    if [[ $file == depth ]]; then first_bytes=3984 first_objects=13; fi
    local start="^N150_IRIS_FILE gen=$g team=([1-9][0-9]{0,9}) file=([1-9][0-9]{0,9}) measure=0 issued=1$"
    local job='^seq=([1-9][0-9]{0,3}) slot=([01]) bytes=([1-9][0-9]{0,7}) objects=([1-9][0-9]{0,4}) returned=1 state=completed stage=return$'
    while IFS= read -r row; do
        ((++pos>baseline)) || continue
        case $row in
            N150_IRIS_FILE*)
                [[ $row =~ $start ]] && ((stage<2 && !active && BASH_REMATCH[2]==opened[stage] &&
                    BASH_REMATCH[1]<2147483648 && (!team || team==BASH_REMATCH[1]) &&
                    BASH_REMATCH[2]>id && BASH_REMATCH[2]>c)) || return 1
                team=${BASH_REMATCH[1]} id=${BASH_REMATCH[2]} active=1 jobs=0 renders=0
                prefix="N150_RCS_IRIS gen=$g team=$team file=$id " ;;
            N150_RCS_IRIS*)
                ((active)) && [[ $row == "$prefix"* && ${row#"$prefix"} =~ $job ]] &&
                    ((BASH_REMATCH[1]==jobs+1 && (jobs>=2 || BASH_REMATCH[2]==jobs) &&
                    BASH_REMATCH[3]%4==0)) || return 1
                if [[ $file == triangle || $file == blend || $file == depth ]]; then
                    (( (jobs==0 && BASH_REMATCH[3]==first_bytes && BASH_REMATCH[4]==first_objects) ||
                       (jobs==1 && BASH_REMATCH[3]==360 && BASH_REMATCH[4]==4) )) || return 1
                    if ((jobs==0)); then renders=1; fi
                elif ((jobs==0)); then ((BASH_REMATCH[3]==448)) || return 1
                elif ((jobs==1)); then
                    if [[ $file == compute ]]; then ((BASH_REMATCH[3]==768)) || return 1
                    else ((BASH_REMATCH[3]==360)) || return 1; fi
                fi
                if ((jobs>=2 && BASH_REMATCH[2]==0)); then ((++renders)); fi
                ((++jobs)) ;;
            N150_IRIS_RETURN*)
                ((active && jobs>=2 && jobs==done_count[stage])) && [[ $file == compute || $renders -gt 0 ]] &&
                    [[ $row == "N150_IRIS_RETURN gen=$g team=$team file=$id returned=1" ]] || return 1
                active=0
                ((++stage)) ;;
            N150_IRIS_DECLINE*) return 1 ;;
        esac
    done <kernel.log
    ((stage==2 && !active))
}
# Before a context exists an unsupported operation may still have opened and
# immediately closed one render file. A missing close is not an idle GPU.
iris_unstarted() {
    local row pos=0 state=0 team=0 id=0
    local start="^N150_IRIS_FILE gen=$g team=([1-9][0-9]{0,9}) file=([1-9][0-9]{0,9}) measure=0 issued=1$"
    while IFS= read -r row; do
        ((++pos>baseline)) || continue
        case $row in
            N150_IRIS_FILE*)
                [[ $row =~ $start ]] && ((state==0 && BASH_REMATCH[1]<2147483648 &&
                    BASH_REMATCH[2]>c && BASH_REMATCH[2]<4294967296)) || return 1
                team=${BASH_REMATCH[1]} id=${BASH_REMATCH[2]} state=1 ;;
            N150_IRIS_RETURN*)
                ((state==1)) && [[ $row == "N150_IRIS_RETURN gen=$g team=$team file=$id returned=1" ]] || return 1
                state=2 ;;
            N150_RCS_IRIS*) return 1 ;;
        esac
    done <kernel.log
    ((state!=1))
}
# Only an explicit pre-submission refusal and a matching kernel
# retirement allow another independent client. No graphics credit.
iris_rejected() {
    local row pos=0 step=0 id=0 team=0 prefix jobs=0 size shape shared=0
    local start="^N150_IRIS_FILE gen=$g team=([1-9][0-9]{0,9}) file=([1-9][0-9]{0,9}) measure=0 issued=1$"
    local job='^seq=([1-6]) slot=([01]) bytes=([1-9][0-9]{0,7}) objects=([1-9][0-9]{0,4}) returned=1 state=(completed|refused) stage=(return|profile|command)$'
    [[ -n $board_seen && $iris == ready ]] && ((status==1 && fd_count==1 && !bad && !matched && !words && failures==1)) || return 1
    # Reader setup, writer draw and setup, then the first reader PBO.
    local -a completed_jobs=('0:448:4' '1:360:4' '0:2464:12' '1:360:4' '0:1288:12')
    if [[ $file == draw || $file == texture ]]; then shared=1; fi
    if [[ $file == texture ]]; then completed_jobs[2]='0:1624:12'; fi
    while IFS= read -r row; do
        ((++pos>baseline)) || continue
        case $row in
            N150_IRIS_FILE*)
                [[ $row =~ $start ]] && ((step==0 && BASH_REMATCH[2]==opened[0] &&
                    BASH_REMATCH[2]>c && BASH_REMATCH[1]<2147483648)) || return 1
                team=${BASH_REMATCH[1]} id=${BASH_REMATCH[2]} step=1
                prefix="N150_RCS_IRIS gen=$g team=$team file=$id " ;;
            N150_RCS_IRIS*)
                ((step==1)) && [[ $row == "$prefix"* && ${row#"$prefix"} =~ $job ]] &&
                    ((BASH_REMATCH[1]==jobs+1 && (jobs>=2 || BASH_REMATCH[2]==jobs) &&
                    BASH_REMATCH[3]%4==0)) || return 1
                size=${BASH_REMATCH[3]}
                shape="${BASH_REMATCH[2]}:$size:${BASH_REMATCH[4]}"
                if [[ ${BASH_REMATCH[5]} == refused && ( ${BASH_REMATCH[6]} == command || ${BASH_REMATCH[6]} == profile ) ]]; then
                    step=2
                elif [[ ${BASH_REMATCH[5]} == completed && ${BASH_REMATCH[6]} == return ]]; then
                    if ((shared)); then
                        ((jobs<5)) && [[ $shape == "${completed_jobs[jobs]}" ]] || return 1
                    else
                        [[ $file == compute && $jobs == 0 && $size == 448 ]] || return 1
                    fi
                    ((++jobs))
                else return 1; fi ;;
            N150_IRIS_RETURN*)
                ((step==2)) && [[ $row == "N150_IRIS_RETURN gen=$g team=$team file=$id returned=1" ]] || return 1
                step=3 ;;
            N150_IRIS_DECLINE*) return 1 ;;
        esac
    done <kernel.log
    ((step==3 && got==(jobs==5))) || return 1
    if ((jobs>=3)); then
        # The private EOPNOTSUPP exit cannot flush stdio. Require the exact
        # client receipt before the refusal, never infer pixels from jobs.
        local -a trace
        mapfile -n 4 trace <"$file.log" || return 1
        ((${#trace[@]}==2+got)) && [[ ${trace[0]} == "IRIS_FD file=$id"$'\n' &&
            ${trace[1+got]} == 'FAIL unsupported Iris submission'$'\n' ]] || return 1
        if ((got)); then
            local first='IRIS_RCS_FRAME=1 completed=5 submitted=5 pixels=1024'
            if [[ $file == texture ]]; then
                first='IRIS_RCS_TEXTURE=1 completed=5 submitted=5 pixels=16384 new_requests=3'
            fi
            [[ ${trace[1]} == "$first"$'\n' ]] || return 1
        fi
    fi
    return 0
}
# The Iris client independently validates context identity and fence
# progression around every dispatch/draw, then reads the entire result.
gl() {
    local file=$1 flag=$2 count=$3 mark=$4 result=$5
    local got=0 line matched=0 reason=unsupported bad=0 previous=0 n pixels delta completed words=0 stats=0
    local compute='^IRIS_RCS_COMPUTE new_requests=([1-9][0-9]{0,17}) completed=([1-9][0-9]{0,17})$'
    local frame="^IRIS_RCS_${mark}([1-9][0-9]?) completed=([1-9][0-9]{0,17}) submitted=([1-9][0-9]{0,17}) pixels=([1-9][0-9]{0,6})"
    if [[ $file == texture ]]; then frame+=' new_requests=([1-9][0-9]{0,17})'; fi
    frame+='$'
    if [[ -n $fatal ]] || ! owner_snapshot; then summary "GL $file NOT TESTED  $fatal"; return; fi
    if ((loader!=0)); then summary "GL $file BLOCKED  private Mesa loader"; return; fi
    local -a opened=() done_count=(0 0)
    local baseline=0 fd_count=0 older prior=0 failures=0
    while IFS= read -r older; do
        ((++baseline))
        if [[ $older =~ ^N150_IRIS_FILE\ .*file=([1-9][0-9]{0,9})\  ]] && ((BASH_REMATCH[1]>prior)); then
            prior=${BASH_REMATCH[1]}
        fi
    done <kernel.log
    local export_pair=0 export_failed=0
    if ((stream)) && [[ $file == blend || $file == depth ]]; then
        export_pair=1
        # The child has a write-only duplicate and no reader or second writer.
        N150_WINDOW_OUTPUT=3 run "$file" "$mesa" "$flag" 3>&8 8>&- 9<&-
    else
        run "$file" "$mesa" "$flag"
    fi
    local status=$rc
    sleep 1
    if ! owner_snapshot; then summary "GL $file FAIL  $fatal"; return; fi
    while IFS= read -r line; do
        case $line in
            IRIS_FD*)
                if [[ $line =~ ^IRIS_FD\ file=([1-9][0-9]{0,9})$ ]] &&
                     ((fd_count<2 && got==fd_count*count/2 && BASH_REMATCH[1]>prior && BASH_REMATCH[1]<4294967296)); then
                    opened[fd_count]=${BASH_REMATCH[1]}
                    ((++fd_count))
                else bad=1; fi ;;
            SSBO_XOR*)
                if [[ $file == compute && $words == "$got" && ( ( $words == 0 &&
                      $line == 'SSBO_XOR word=1535 value=0x9e377c46 unchanged=3071 guards=2048' ) ||
                      ( $words == 1 && $line == 'SSBO_XOR word=1535 value=0x9e367c46 unchanged=3071 guards=2048' ) ) ]]; then
                    ((++words))
                else bad=1
                fi ;;
            "IRIS_RCS_$mark"*)
                ((++got))
                if ((matched || got>count)); then bad=1; continue; fi
                if [[ -n $board_seen ]] && ((fd_count!=1+(got-1)/(count/2))); then bad=1; fi
                if [[ $file == compute ]]; then
                    [[ $words == "$got" && $line =~ $compute ]] && ((BASH_REMATCH[1]<=BASH_REMATCH[2])) || bad=1
                    if (( !bad )); then done_count[got-1]=${BASH_REMATCH[2]}; fi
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
                elif [[ $file == blend || $file == depth ]]; then pixels=16384
                elif ((n>=5 && n<=8)); then pixels=1280
                elif ((n>=9 && n<=12)); then pixels=1152
                else pixels=1024
                fi
                local expected=$got
                if [[ $file == triangle || $file == blend || $file == depth ]]; then
                    expected=$((16*(got-1)+1))
                    ((completed==2)) || bad=1
                fi
                ((BASH_REMATCH[1]==expected && completed==BASH_REMATCH[3] && BASH_REMATCH[4]==pixels &&
                   completed-previous>=delta)) || bad=1
                done_count[(got-1)/(count/2)]=$completed
                previous=$completed ;;
            "PASS adapter=iris-46d4 cycles=2 $result rcs_receipts=$count scanout=NOT_RUN") ((++matched)) ;;
            "UNSUPPORTED stage="*) reason=${line#*=}; if ((status!=77)); then bad=1; fi ;;
            'IRIS_TEXTURE_METRICS frames=32 '*' repeated=0')
                if [[ $file != texture || $got != "$count" ]] || ((stats || matched)); then bad=1; fi
                ((++stats))
                printf '%s\n' "$line" >>metrics.txt ;;
            'FAIL picture transport')
                ((++failures))
                ((status==1 && export_pair && got==count && fd_count==2)) || bad=1
                export_failed=1 ;;
            FAIL\ *) ((++failures)); if ((status!=1)); then bad=1; fi ;;
            IRIS_TEXTURE_METRICS*|IRIS_RCS_*|FAIL*|PASS*) bad=1 ;;
            *) if ((status==0 || export_failed)); then bad=1; fi ;;
        esac
    done <"$file.log"
    if [[ $file == texture && $status == 0 && $stats != 1 ]]; then bad=1; fi
    # The process can exit before the async VFS retirement reaches
    # syslog. Wait for the *last expected file* under the same owner.
    # No client is rerun and the full ordered history is checked below.
    if [[ -n $board_seen ]] && ((fd_count && !bad && (status==0 || status==1))); then
        local drain finished=0 pos last=${opened[fd_count-1]}
        for ((drain=0;drain<6;++drain)); do
            pos=0
            while IFS= read -r line; do
                ((++pos>baseline)) || continue
                case $line in
                    "N150_IRIS_RETURN gen=$g team="*" file=$last returned=1") finished=1 ;;
                    N150_IRIS_DECLINE*|N150_RCS_IRIS*" state=lost "*) bad=1 ;;
                esac
            done <kernel.log
            ((bad || finished || drain==5)) && break
            sleep 1 && owner_snapshot || { bad=1; break; }
        done
        ((finished)) || bad=1
    fi
    if [[ -n $board_seen && $status == 0 ]] && ! iris_trace; then bad=1; fi
    if ((status==0 && !bad && got==count && matched==1)) && [[ $iris == ready ]]; then
        summary "GL $file PASS  $got Iris completions"
        if ((export_pair)); then
            local boundary=pbo-pair
            if [[ $file == depth && -n $blend_pair ]]; then boundary=pbo-both; fi
            if ! "$report" "$boundary"; then
                transport=invalid
            elif [[ $file == blend ]]; then
                blend_pair="${opened[0]},${opened[1]}"
            else
                depth_pair="${opened[0]},${opened[1]}"
            fi
        fi
    elif ((export_failed && !bad && failures==1 && !matched)) && iris_trace; then
        # Both owners are back. A userspace stream error must not suppress
        # independent video runs or FINISH, or become a graphics PASS.
        transport=invalid
        summary "GL $file FAIL  picture transport, files returned"
    elif iris_rejected; then
        summary "GL $file BLOCKED  Iris command rejected, file returned, rc=$status"
    elif ((status==77 && !bad && got==0 && matched==0 && !fd_count)) && iris_unstarted; then
        summary "GL $file BLOCKED  iris_authority=$iris $reason"
    else
        summary "GL $file FAIL  rc=$status receipts=$got"
        fatal=Iris_state_uncertain
    fi
}
run loader "$mesa" --verify-loader
loader=$rc
exact_lines 'N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN' <loader.log || loader=1
run reference "$mesa" --texture-software
if ((loader==0 && rc==0)) && [[ $(<reference.log) == *'texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN'* ]]; then
    summary "EGL reference SOFTWARE  32 textures, 4 panel frames (NV12/P010)"
elif ((rc==77)); then
    summary "EGL reference BLOCKED  softpipe"
else
    summary "EGL reference FAIL  loader=$loader rc=$rc"
fi
stream=0
gl compute --compute-iris 2 'COMPUTE ' 'compute=2 checked_words=6144'
gl draw --require-iris 32 'FRAME=' 'contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32'
gl texture --texture-iris 36 'TEXTURE=' 'contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2'
gl triangle --triangle-iris 2 'TRIANGLE=' 'contexts=2 triangles=2 exact_pixels=2048 stale_refused=2'
# Keep separate read and write offsets in a private, unlinked file.
# The terminal client checks exact EOF, alpha and the ordered pixel digest.
# A private reservation without independent retirement events is insufficient.
transport=unavailable blend_pair= depth_pair=
if [[ -z $fatal && -n $board_seen && $iris == ready && $loader == 0 ]]; then
    transport=invalid
    set -C
    if [[ ! -e .iris-rgba && ! -L .iris-rgba ]] && exec 8>.iris-rgba 9<.iris-rgba; then
        if "$report" pbo-begin; then stream=1 transport=ready; fi
    fi
    set +C
fi
gl blend --blend-iris 2 'BLEND=' 'contexts=2 blends=2 exact_pixels=32768 turns=1,3 stale_refused=2'
gl depth --depth-iris 2 'DEPTH=' 'contexts=2 views=32 draws=2 exact_pixels=32768 depth=24 stale_refused=2'
exec 8>&-
present_gl() {
    local row extra
    local expected='^N150_GL_WINDOW w=400 h=256 copies=4 rgba_pixels=65536 rgb_pixels=102400 bad_rgb=0 bgr_fnv64=36d826607d192e25 read_us=(0|[1-9][0-9]{0,7}) upload=CPU scanout=UNMEASURED$'
    if [[ -n $fatal ]]; then
        summary "GL window NOT TESTED  $fatal"
    elif [[ $transport == invalid ]]; then
        summary "GL window FAIL  PBO stream creation or size"
    elif [[ -z $blend_pair || -z $depth_pair ]]; then
        summary "GL window BLOCKED  need two measured Iris pairs"
    elif ! owner_snapshot; then
        summary "GL window NOT TESTED  $fatal"
    else
        local before=$seq
        run present "$bin" --present-gl <&9 9<&-
        if ! owner_snapshot; then
            summary "GL window FAIL  $fatal"
        elif ((rc==0)) && {
            IFS= read -r row && [[ $row =~ $expected ]] && ((BASH_REMATCH[1]<=60000000)) &&
            ! IFS= read -r extra && [[ -z $extra ]]
        } <present.log; then
            log "window_rgba gen=$g client=$c seq=$before/$seq blend=$blend_pair depth=$depth_pair bytes=131072/131072"
            summary "GL window PASS  BScreen 102400 RGB, CPU upload, scanout unmeasured"
        else
            summary "GL window FAIL  rc=$rc readback or transport"
        fi
    fi
}
present_gl
exec 9<&-

# A worker alone cannot certify VCS. Join its process ID with the single
# park receipt of the matching profile, epoch and team for this boot.
# Decode order is 3 fixed pictures then 8 private client pictures.
# Require matching STOP, MFX status and the exact VD0 file at every WAIT.
avc_samples() {
    local worker=$1 line serial=0 phase=0 want_file=$c delta=0 dims='128 height=80' n target el=0
    local sample="^N150_VCS_SAMPLE gen=$g file=([1-9][0-9]{0,9}) seq=([1-8]) target=([1-9][0-9]{0,9}) serial=([1-9][0-9]?) id=([1-9][0-9]?) csb=(2|8194) el=([a-f0-9]{8}) mfx=([a-f0-9]{8}) conceal=([a-f0-9]{8}) width=([0-9]+ height=[0-9]+)$"
    while IFS= read -r line; do
        case $line in
            N150_BCS_VD0_RING*' phase=0 '*) ((phase==0)) || return 1; phase=1 ;;
            N150_VCS_SAMPLE*)
                ((phase==1)) && [[ $line =~ $sample ]] || return 1
                ((++serial))
                n=$((serial-delta)) target=${BASH_REMATCH[3]} el=$((16#${BASH_REMATCH[7]}))
                [[ ${BASH_REMATCH[10]} == "$dims" ]] &&
                    ((BASH_REMATCH[1]==want_file && BASH_REMATCH[2]==n && target<4294967295 &&
                      (delta || target==21+n%2) && BASH_REMATCH[4]==serial && BASH_REMATCH[5]==serial &&
                      (el&1) && !(el&((1<<30)|(1<<7)|(15<<1)|(15<<17))) &&
                      (!(el&0xc000) || (!(el&0x3000) && (el&0x8000))) &&
                      !(16#${BASH_REMATCH[8]}&0xfbff) && !(16#${BASH_REMATCH[9]}&0xffff))) || return 1 ;;
            N150_BCS_VD0_RING*' phase=1 '*)
                ((phase==1 && serial==(delta?11:3))) && [[ $line =~ " el="([a-f0-9]{8})" ctl=" ]] &&
                    ((el==16#${BASH_REMATCH[1]})) || return 1
                phase=2 ;;
            N150_BOARD_BIND*)
                ((phase==2 && !delta && serial==3)) || return 1
                phase=0 delta=3 want_file=$worker dims='256 height=144' ;;
            N150_MEDIA_RETURN*) ((phase==2 && serial==11)) || return 1; phase=3 ;;
        esac
    done <kernel.log
    ((phase==3 && serial==11))
}
video_receipt() {
    local id=$1 row=$2 line pid=0 launches=0 matches=0 profile=0 fmt=NV12 n=8
    [[ $media == ready && -z $fatal && ${video_rc:-1} == 0 && -s video/$id.log ]] || return 1
    case $id in
        h264-ip) profile=1024 ;;
        hevc-main) profile=8 ;;
        hevc-main10) profile=16 fmt=P010 ;;
        vp9-8) profile=32 n=9 ;;
        vp9-10) profile=64 n=9 fmt=P010 ;;
        *) return 1 ;; # No independently validated AVP completion on this stepping.
    esac
    [[ $row == "VIDEO $id BLOCKED reason=VCS_receipt_missing path=VA format=$fmt decoded=$n synced=$n retired=$n pixels=OK close=OK drops=0 repeats=$((n-8)) check_fps="* ]] || return 1
    local latency='^([0-9]{1,12}[.][0-9]+) cpu_pct=([0-9]{1,12}[.][0-9]+) p95_us=(0|[1-9][0-9]{0,17}) p99_us=(0|[1-9][0-9]{0,17})$'
    [[ ${row##* check_fps=} =~ $latency ]] && ((BASH_REMATCH[3]<=BASH_REMATCH[4])) || return 1
    local emitted=0
    while IFS= read -r line; do
        if [[ $line == VIDEO\ * ]]; then [[ $line == "$row" ]] || return 1; ((++emitted)); fi
        if [[ $line == unresolved_pid=* ]]; then return 1; fi
        if [[ $line =~ ^suite_pid=([1-9][0-9]*)$ ]]; then pid=${BASH_REMATCH[1]}; ((++launches)); fi
    done <"video/$id.log"
    ((launches==1 && emitted==1 && pid<2147483648)) || return 1
    # NativeMediaPort::nextMedia advances only HCP/tile serials. AVC
    # numbers its eight submissions in NativeVcsEngine instead.
    local worker=0 stop=8 last=8 mask=0 avc=1536 allowed=$((1536|8|16|32|64))
    if ((profile==1024)); then last=0; fi
    if ((continued)); then
        ((profile==1024)) || return 1
        last=11 stop=11 mask=1536
    fi
    vd0_ok "$stop" || return 1
    local expected="^N150_MEDIA_RETURN gen=$g profile=$profile team=$pid file=([1-9][0-9]{0,9}) last=$last stop=$stop returned=1$"
    local reference='^N150_MEDIA authority=ready reference_profiles=([1-9][0-9]{0,3}) delegated=0$'
    while IFS= read -r line; do
        if [[ $line == "N150_MEDIA authority="* ]]; then
            if ((continued)); then
                [[ $line == 'N150_MEDIA authority=absent delegated=0 profiles=0' ]] || return 1
                continue
            fi
            [[ $mask == 0 && $line =~ $reference ]] || return 1
            mask=${BASH_REMATCH[1]}
        elif [[ $line == "N150_MEDIA_RETURN "* ]]; then
            [[ $line =~ $expected ]] && ((BASH_REMATCH[1]!=c && BASH_REMATCH[1]<4294967296)) || return 1
            worker=${BASH_REMATCH[1]}
            ((++matches))
        fi
    done <kernel.log
    if ((continued)); then avc_samples "$worker" || return 1; fi
    # Mirror MediaReference::valid. AVC must advertise IDR and IP together.
    ((matches==1 && (mask&profile) && !(mask&~allowed) &&
        (!(mask&avc) || (mask&avc)==avc)))
}
if [[ -z $fatal ]] && owner_snapshot; then
    run video /bin/bash "$testdata/run.sh" "$dir"
    video_rc=$rc
    if [[ $media == ready && $video_rc == 0 && $(<video.log) == *' reason=VCS_receipt_missing path=VA '* ]]; then
        wait_record "N150_MEDIA_RETURN gen=$g "
    else
        sleep 1
        snapshot kernel
    fi
    log "video_rc=$video_rc media_authority=$media iris_authority=$iris"
    if ((video_rc!=0)); then summary "Video suite FAIL  rc=$video_rc see video.log"; fi
fi
avc_done=0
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
            if video_receipt "$id" "$row"; then
                summary "$id PASS  VCS0, pixels, release"
                if [[ $id == h264-ip && $continued == 1 ]]; then avc_done=1; fi
            else detail=${row#*reason=}; summary "$id BLOCKED  ${detail%% *} ($media)"; fi ;;
        *' NOT TESTED '*) summary "$id NOT TESTED  previous operation unresolved" ;;
        *) summary "$id FAIL  see video/$id.log" ;;
    esac
done
# The initial seven independent clips remain intact in video/. Only the
# 3/11/19 sequence may hand VD0 to two fixed HCP qualification requests.
# Keep kernel.log and mixed-kernel.log as immutable workload boundaries.
hcp_ready=0
vld_prior=0 vld_base=0
hcp_snapshot() {
    local mark=$1 row tick have prior=$seq
    for ((tick=0;tick<6;++tick)); do
        sleep 1 || return 1
        snapshot hcp-kernel && latest hcp-kernel && stable && ((seq>=prior)) || return 1
        have=0
        while IFS= read -r row; do
            if [[ $row == "$mark"* ]]; then ((++have)); fi
        done <hcp-kernel.log
        if ((have)); then ((have==1)); return; fi
    done
    return 1
}
# The owner's number is a continuous park counter. The file-local
# decoder sequence starts at one, even for the second probe.
hcp_samples() {
    local p=$1 worker=$2 first=$3 count=$4 i=0 row target=0 status
    local re="^N150_HCP_SAMPLE gen=$g profile=$p file=$worker seq=([1-9]) target=([1-9][0-9]{0,9}) serial=([1-9][0-9]) id=([1-9][0-9]) csb=(2|8194) el=([a-f0-9]{8}) cabac=([a-f0-9]{8}) dec=([a-f0-9]{8})$"
    while IFS= read -r row; do
        [[ $row == "N150_HCP_SAMPLE gen=$g profile=$p file=$worker "* ]] || continue
        [[ $row =~ $re ]] || return 1
        status=$((16#${BASH_REMATCH[6]}))
        ((++i==BASH_REMATCH[1] && BASH_REMATCH[3]==first+i && BASH_REMATCH[4]==first+i &&
          BASH_REMATCH[2]!=target && BASH_REMATCH[2]<4294967295 && (worker!=c || BASH_REMATCH[2]==(p<32?23:15)-i) &&
          (status&1) && !(status&((1<<30)|(1<<7)|(15<<1)|(15<<17))) &&
          (!(status&0xc000) || (!(status&0x3000) && (status&0x8000))) &&
          !(16#${BASH_REMATCH[7]}&0x0879) && !(16#${BASH_REMATCH[8]}>>18))) || return 1
        target=${BASH_REMATCH[2]}
    done <hcp-kernel.log
    ((i==count))
}
hcp_probe() {
    local name=$1 flag=$2 op=$3 p=$4 prev=$5 mask=$6; local n=$((prev+3))
    local answer ok status row back=0 probe=0 returned=0 cold=0
    local re="^TL18_QUAL op=$op ok=([01]) completed=([1-9][0-9]{0,17}) elapsed_us=([0-9]{1,8}) gen=$g client=$c completed_before=([1-9][0-9]{0,17})$"
    run "$name" "$bin" "$flag"
    status=$rc
    row=$(<"$name.log")
    [[ $row =~ $re ]] && ((BASH_REMATCH[2]==BASH_REMATCH[4] && BASH_REMATCH[2]>=seq &&
        BASH_REMATCH[3]<=15000000 && status==1-BASH_REMATCH[1])) || return 1
    answer=${BASH_REMATCH[2]} ok=${BASH_REMATCH[1]}
    run "${name}back" "$bin" --check-view
    ((rc==0)) && view_ok "${name}back" || return 1
    local key="gen=$g client=$c profile=$p"
    if ((ok)); then hcp_snapshot "N150_HCP_RESUME $key " || return 1
    else hcp_snapshot "N150_BCS_WORK gen=$g client=$c seq=$((answer+1)) " || return 1; fi
    while IFS= read -r row; do
        case $row in
            "N150_HCP_PROBE $key "*)
                ((ok && !probe && !back)) && [[ $row == "N150_HCP_PROBE $key first=$((prev+1)) last=$n id=$n verified=3 y_errors=0 uv_errors=0 rc=0 stop=0 returned=1 completed_before=$answer" ]] || return 1
                probe=1 ;;
            N150_HCP_AVC_READY*)
                # The skip alone does not distinguish an untouched preflight
                # from a refused pause or the second half of a profile pair.
                ((!ok && !probe && !back && !cold && ((p==8 && prev==19) || (p==32 && prev==41)))) &&
                    [[ $row == "N150_HCP_AVC_READY $key file=$hcp_file last=$prev profiles=$mask completed_before=$answer" ]] || return 1
                cold=1 ;;
            "N150_HCP_SKIP $key "*)
                ((!ok && !probe && !back)) && [[ $row == "N150_HCP_SKIP $key loaded=0 completed_before=$answer" ]] || return 1
                probe=1 ;;
            "N150_BCS_WORK gen=$g client=$c seq=$((answer+1)) "*) ((probe && !back)) || return 1; back=1 ;;
            "N150_HCP_RESUME $key "*)
                ((back && ok && !returned)) && [[ $row == "N150_HCP_RESUME $key completed=$((answer+1)) profiles=$mask" ]] || return 1
                returned=1 ;;
        esac
    done <hcp-kernel.log
    ((back && returned==ok)) || return 1
    if ((!ok)); then
        if ((cold)); then
            vd0_ok "$prev" hcp-kernel || return 1
            vld_prior=$hcp_file vld_base=$prev
        fi
        return 77
    fi
    vd0_ok "$n" hcp-kernel && hcp_samples "$p" "$c" "$prev" 3
}
hcp_clip() {
    local name=$1 id=$2 p=$3 fmt=$4 prev=$5; local stop=$((prev+8))
    local pid ticks=0 status row hits=0 receipt=0
    log "begin $name seconds=$SECONDS"
    /boot/system/data/n150-va/n150-va-direct --verify-stream "$id" </dev/null >"$name.log" 2>&1 &
    pid=$!
    while kill -0 "$pid" 2>/dev/null; do
        if ((++ticks>20)) || ! /bin/sleep 1; then
            printf 'unresolved_pid=%s\n' "$pid" >>"$name.log"
            log "end $name rc=124 seconds=$SECONDS"
            return 1
        fi
    done
    wait "$pid"
    status=$?
    printf 'suite_pid=%s\n' "$pid" >>"$name.log" || return 1
    log "end $name rc=$status seconds=$SECONDS"
    ((status==0 && pid>0 && pid<2147483648)) || return 1
    # VP9 show_existing_frame presents one extra image without a VD0 submission.
    local repeat=$((p>=32)) frames=$((8+(p>=32)))
    local expected="VIDEO $id BLOCKED reason=VCS_receipt_missing path=VA format=$fmt decoded=$frames synced=$frames retired=$frames pixels=OK close=OK drops=0 repeats=$repeat "
    local metrics='^check_fps=[0-9]+[.][0-9]{2} cpu_pct=[0-9]+[.][0-9]{2} p95_us=(0|[1-9][0-9]{0,17}) p99_us=(0|[1-9][0-9]{0,17})$'
    while IFS= read -r row; do
        if [[ $row == VIDEO* ]]; then
            [[ $row == "$expected"* && ${row#"$expected"} =~ $metrics ]] && ((BASH_REMATCH[1]<=BASH_REMATCH[2])) || return 1
            ((++hits))
        elif [[ $row == unresolved_pid=* ]]; then return 1; fi
    done <"$name.log"
    ((hits==1)) && hcp_snapshot "N150_MEDIA_RETURN gen=$g profile=$p " && vd0_ok "$stop" hcp-kernel || return 1
    local ret="^N150_MEDIA_RETURN gen=$g profile=$p team=$pid file=([1-9][0-9]{0,9}) last=$stop stop=$stop returned=1$"
    while IFS= read -r row; do
        if [[ $row =~ $ret ]]; then
            ((BASH_REMATCH[1]>hcp_file && BASH_REMATCH[1]<4294967296)) || return 1
            hcp_file=${BASH_REMATCH[1]}
            ((++receipt))
        fi
    done <hcp-kernel.log
    ((receipt==1)) && hcp_samples "$p" "$hcp_file" "$prev" 8
}
hcp_phase() {
    local row pid=0 ret=0 code=0 hcp_file=0 before_seq=${seq:-0}
    local a='NOT TESTED  VD0 chain unavailable'; local b=$a
    if [[ -z $fatal && $hcp_ready == 1 ]]; then
        local worker='^N150_MEDIAKIT open=OK codec=AVC_IP worker=([1-9][0-9]{0,9}) output=RAM submit=NOT_RUN$'
        while IFS= read -r row; do
            if [[ $row =~ $worker ]]; then pid=${BASH_REMATCH[1]}; fi
        done <mixed.log
        local return19="^N150_MEDIA_RETURN gen=$g profile=1024 team=$pid file=([1-9][0-9]{0,9}) last=19 stop=19 returned=1$"
        # syslog_daemon may not have flushed the close receipt when the
        # player exits. Re-read the same epoch only, never restart VD0.
        local tick
        for ((tick=0;tick<6;++tick)); do
            while IFS= read -r row; do
                if [[ $row =~ $return19 ]]; then hcp_file=${BASH_REMATCH[1]}; ((++ret)); fi
            done <mixed-kernel.log
            ((ret || tick==5)) && break
            sleep 1 && snapshot mixed-kernel && latest mixed-kernel && stable && ((seq>=before_seq)) || {
                fatal=mixed_history_lost
                break
            }
        done
        if ((ret==1 && hcp_file>c && hcp_file<4294967296)) && vd0_ok 19 mixed-kernel; then
            hcp_probe main --qualify-main 65543 8 19 1536 && hcp_probe ten --qualify-main10 65544 16 22 1560
            code=$?
            if ((code==77)); then a='BLOCKED  HCP preflight refused'
            elif ((code)); then fatal=hcp_probe_unconfirmed; a='FAIL  HCP return or BCS resume'
            elif ! hcp_clip mainclip hevc-main 8 NV12 25; then fatal=hcp_main_unconfirmed; a='FAIL  HEVC Main stream'
            else
                a='PASS  NV12 8 pictures STOP=33'
                if hcp_clip tenclip hevc-main10 16 P010 33; then b='PASS  P010 8 pictures STOP=41'
                else fatal=hcp_ten_unconfirmed; b='FAIL  HEVC Main10 stream'; fi
            fi
        else fatal=mixed_return_unconfirmed; a='FAIL  VD0 predecessor'; fi
    fi
    summary "HCP Main $a"
    summary "HCP Main10 $b"
    local low='NOT TESTED  HEVC chain unavailable'; local high=$low
    if [[ -z $fatal && $b == PASS* ]]; then
        hcp_probe vpzero --qualify-vp9-0 65545 32 41 1560 && hcp_probe vptwo --qualify-vp9-2 65546 64 44 1656
        code=$?
        if ((code==77)); then low='BLOCKED  VP9 preflight refused'
        elif ((code)); then fatal=vp9_probe_unconfirmed; low='FAIL  VP9 return or BCS resume'
        elif ! hcp_clip vpclip vp9-8 32 NV12 47; then fatal=vp9_zero_unconfirmed; low='FAIL  VP9 profile 0 stream'
        else
            low='PASS  NV12 9 pictures 8 submissions STOP=55'
            if hcp_clip deepclip vp9-10 64 P010 55; then high='PASS  P010 9 pictures 8 submissions STOP=63'; vld_prior=$hcp_file vld_base=63
            else fatal=vp9_two_unconfirmed; high='FAIL  VP9 profile 2 stream'; fi
        fi
    fi
    summary "VP9 Profile0 $low"
    summary "VP9 Profile2 $high"
}

# Preserve kernel.log as the proof boundary for video-139. The private
# MediaPlayer closes before the next profile. Never overlap two VD0 owners.
mixed() {
    local player=/boot/system/data/n150-direct/N150Player
    local mode=cpu pid ticks=0 status=0 line frames=0 verdict=0 open=0 copied=0 failed=0
    local before_seq=${seq:-0}
    if [[ -n $fatal || ${video_rc:-1} != 0 ]]; then
        summary "Mixed NOT TESTED  ${fatal:-video_failed}"; return
    fi
    if [[ $media == ready ]]; then
        if (( !avc_done )); then summary "Mixed BLOCKED  no reusable AVC return"; return; fi
        mode=avc-copy
    fi
    if ! latest kernel || ! stable || ((seq<before_seq)); then
        summary "Mixed NOT TESTED  owner_lost"; return
    fi
    before_seq=$seq
    log "begin mixed seconds=$SECONDS"
    "$player" --suite-window "$mode" </dev/null >mixed.log 2>&1 &
    pid=$!
    while kill -0 "$pid" 2>/dev/null; do
        if ((ticks>=20)) || ! /bin/sleep 1; then
            printf 'unresolved_pid=%s\n' "$pid" >>mixed.log
            status=124 fatal=player_unresolved
            break
        fi
        ((++ticks))
    done
    if ((status!=124)); then
        wait "$pid"
        status=$?
        printf 'suite_pid=%s\n' "$pid" >>mixed.log || exit 1
    fi
    log "end mixed rc=$status seconds=$SECONDS"
    sleep 1
    if ! snapshot mixed-kernel || ! latest mixed-kernel || ! stable || ((seq<before_seq)); then
        summary "Mixed BLOCKED  ${fatal:-owner_not_confirmed}"; return
    fi
    while IFS= read -r line; do
        case $line in
            "N150_PLAYER_FRAME n=$frames pts_us="*) ((++frames)) ;;
            "N150_PLAYER_WINDOW clip=h264-ip request=$mode frames=8 eof=1 release=1 closed=1 moves=16 copies=8 fills=4 batches=4 video_rgb=294912 desktop_rgb=4915200 bad_rgb=0 late="*" scanout=UNMEASURED hardware_verdict=NONE")
                ((++verdict))
                printf '%s\n' "$line" >>metrics.txt ;;
            "N150_MEDIAKIT open=OK codec=AVC_IP worker="*" output=RAM submit=NOT_RUN") ((++open)) ;;
            "N150_MEDIAKIT source=private-va frames=8 ram_bytes=442368 close=OK") ((++copied)) ;;
            N150_PLAYER_*|unresolved_pid=*|N150_VLD_FAILURE*) failed=1 ;;
        esac
    done <mixed.log
    if ((status || failed || frames!=8 || verdict!=1)); then
        summary "Mixed BLOCKED  player_rc=$status frames=$frames see mixed.log"
    elif [[ $mode == cpu ]] && ((!open && !copied)); then
        summary "Mixed SOFTWARE  Media Kit CPU, 8 video frames, 16 window operations"
    elif [[ $mode == avc-copy ]] && ((open==1 && copied==1)); then
        hcp_ready=1
        summary "Mixed BLOCKED  8 video frames and 16 window operations, verify VD0 and BCS in mixed-kernel.log"
    else
        summary "Mixed BLOCKED  missing private Media Kit playback evidence"
    fi
}
mixed
hcp_phase
# A fresh AVC file requires the proven previous STOP and a new
# BCS sample from the same desktop owner. Keep both history boundaries.
# A late syslog flush never causes a second decode or an engine retry.
vld_view() {
    local name=$1 file=$2 base=$3 watermark=$seq
    run "$name" "$bin" --check-view
    ((rc==0)) && view_ok "$name" && wait_work "$file" "$watermark" &&
        stable && ((seq>watermark)) && [[ $(<"$file.log") == "$(<"$base.log")"$'\n'* ]]
}
vld_capture() {
    local pid ticks=0 status=0 row seen=0 copied=0 complete=0
    local suffix='speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE'
    local refusal="^N150_AV_RESULT state=BLOCKED phase=(screen_or_roster|output|clock|open|worker|mixer|incomplete) closed=1 decode=NONE requested=PRIVATE_VLD $suffix$"
    local open='^N150_MEDIAKIT open=OK codec=AVC_IP worker=([1-9][0-9]{0,9}) output=RAM submit=NOT_RUN$'
    local close='^N150_MEDIAKIT source=private-va frames=([1-9][0-9]{0,3}) ram_bytes=([1-9][0-9]{0,10}) close=OK$'
    log "begin vld60 seconds=$SECONDS"
    /boot/system/data/n150-direct/N150Player --capture-av60-vld </dev/null >vld60.log 2>&1 &
    pid=$!
    log "vld60_pid=$pid"
    while kill -0 "$pid" 2>/dev/null; do
        if ((++ticks>105)) || ! /bin/sleep 1; then
            log "end vld60 rc=124 seconds=$SECONDS"
            return 1
        fi
    done
    wait "$pid"
    status=$?
    log "end vld60 rc=$status seconds=$SECONDS"
    ((pid>0 && pid<2147483648 && (status==0 || status==2))) || return 1
    while IFS= read -r row; do
        case $row in
            *N150_AV_RESULT*)
                if [[ $row == "N150_AV_RESULT state=RECORDED phase=complete closed=1 decode=PRIVATE_VLD $suffix" ]]; then
                    ((status==0 && copied && frames>3480 && complete==1)) || return 1
                    phase=complete
                elif [[ $row =~ $refusal ]] && ((status==2)); then phase=${BASH_REMATCH[1]}
                else return 1; fi
                ((++seen)) ;;
            *N150_MEDIAKIT*)
                if [[ $row =~ $open ]]; then
                    ((!seen && !worker && BASH_REMATCH[1]<2147483648 && BASH_REMATCH[1]!=pid)) || return 1
                    worker=${BASH_REMATCH[1]}
                elif [[ $row =~ $close ]]; then
                    ((!seen && worker && !copied && BASH_REMATCH[1]<=3900 &&
                        BASH_REMATCH[2]==BASH_REMATCH[1]*3110400)) || return 1
                    frames=${BASH_REMATCH[1]} copied=1
                else return 1; fi ;;
            'N150_AV_MINUTE fps=60 '*) ((++complete)) ;;
            *N150_VLD_FAILURE*|*VLD_MODEL*|*VLD_LOST*|*unresolved_pid=*) return 1 ;;
        esac
    done <vld60.log
    ((seen==1 && (!worker || copied))) && [[ $worker == 0 || ( $phase != output && $phase != screen_or_roster && $phase != worker ) ]]
}
# During the loan, the kernel defers desktop jobs instead of executing a
# second engine. The file-local sequence is distinct from the 2046 CSB IDs.
vld_evidence() {
    local row step=0 n=0 fd=0 status target=0 receipt=0 cursor=0 serial ident count=0
    local end=$((vld_base+frames))
    local sample="^N150_VCS_SAMPLE gen=$g file=([1-9][0-9]{0,9}) seq=([1-9][0-9]{0,3}) target=([1-9][0-9]{0,9}) serial=([1-9][0-9]{1,3}) id=([1-9][0-9]{0,3}) csb=(2|8194) el=([a-f0-9]{8}) mfx=([a-f0-9]{8}) conceal=([a-f0-9]{8}) width=1920 height=1088$"
    vd0_ok "$end" vld-kernel || return 1
    while IFS= read -r row; do
        if ((cursor++<vld_start)); then continue; fi
        case $row in
            N150_BCS_VD0_RING*|N150_BCS_VD0_CACHE*|N150_BCS_VD0_BACK*)
                ((worker && step<7)) || return 1
                ((++step)) ;;
            N150_VCS_SAMPLE*)
                ((step==3)) && [[ $row =~ $sample ]] || return 1
                if ((!fd)); then fd=${BASH_REMATCH[1]}; fi
                n=$((n<16?n+1:(n/120+1)*120)) serial=$((vld_base+n)) ident=$(((serial-1)%2046+1))
                status=$((16#${BASH_REMATCH[7]}))
                ((fd>vld_prior && fd<4294967296 && fd==BASH_REMATCH[1] &&
                    n==BASH_REMATCH[2] && n<=frames && BASH_REMATCH[3]<4294967295 &&
                    (n>16 || target!=BASH_REMATCH[3]) && BASH_REMATCH[4]==serial && BASH_REMATCH[5]==ident &&
                    (status&1) && !(status&((1<<30)|(1<<7)|(15<<1)|(15<<17))) &&
                    (!(status&0xc000) || (!(status&0x3000) && (status&0x8000))) &&
                    !(16#${BASH_REMATCH[8]}&0xfbff) && !(16#${BASH_REMATCH[9]}&0xffff))) || return 1
                target=${BASH_REMATCH[3]}
                ((++count)) ;;
            N150_MEDIA_RETURN*)
                ((worker && step==7 && !receipt && count==(frames<16?frames:16)+frames/120)) &&
                    [[ $row == "N150_MEDIA_RETURN gen=$g profile=1024 team=$worker file=$fd last=$end stop=$end returned=1" ]] || return 1
                receipt=1 ;;
            N150_BCS_WORK*) ((!step || receipt)) || return 1 ;;
            N150_HCP_*|N150_VCS_*|N150_IRIS_*|N150_RCS_*|N150_PEER*|N150_BOARD_BIND*|N150_DESKTOP_END*) return 1 ;;
        esac
    done <vld-kernel.log
    ((receipt==!!worker))
}
vld_turn() {
    local vld_start=0 frames=0 worker=0 phase= tick row previous=0
    vld_view vldready vld-start hcp-kernel && vd0_ok "$vld_base" vld-start || return 1
    while IFS= read -r row; do ((++previous)); done <hcp-kernel.log
    while IFS= read -r row; do
        if ((vld_start++<previous)); then continue; fi
        [[ $row != N150_* || $row == N150_BCS_WORK* ]] || return 1
    done <vld-start.log
    vld_capture || return 1
    # Before requesting any redraw, prove the return (or a refusal
    # before the worker started). No FINISH follows an uncertain loan.
    for ((tick=0;tick<6;++tick)); do
        sleep 1 && snapshot vld-kernel && latest vld-kernel && stable &&
            [[ $(<vld-kernel.log) == "$(<vld-start.log)"* ]] || return 1
        vld_evidence && break
    done
    ((tick<6)) || return 1
    local boundary; boundary=$(<vld-kernel.log)
    vld_view vldback vld-kernel vld-start &&
        [[ $(<vld-kernel.log) == "$boundary"$'\n'* ]] && vld_evidence || return 1
    # The independent reviewer also recomputes every A/V and copy event.
    # A capture alone cannot establish smooth playback or audible output.
    summary "AVC60 BLOCKED  phase=$phase frames=$frames STOP=$((vld_base+frames)) speaker and scanout unmeasured"
}
if [[ -z $fatal && $vld_prior != 0 ]]; then
    if ! vld_turn; then
        fatal=${fatal:-vld_unconfirmed}
        summary "AVC60 FAIL  $fatal"
    fi
else
    summary "AVC60 NOT TESTED  VD0 predecessor unavailable"
fi
# Terminal operation through the existing desktop file, never a new GPU
# client. Keep the unmodified pre-close evidence for the workload parser.
finish_session() {
    local row ok=0 terminal=0 n=0 prior=${seq:-0}
    if [[ -n $fatal ]] || ((g<=0 || c<=0 || seq<=0)); then
        summary "Release NOT TESTED  ${fatal:-no_desktop_owner}"
        return
    fi
    local reply="^TL18_QUAL op=65542 ok=1 completed=([1-9][0-9]{0,17}) elapsed_us=([0-9]{1,9}) gen=$g client=$c completed_before=([1-9][0-9]{0,17})$"
    run finish "$bin" --finish-session
    # Do not repeat FINISH. Poll only syslog, which may flush after
    # the acknowledged teardown even when the desktop has gone idle.
    local attempt
    for ((attempt=0;attempt<6;++attempt)); do
        sleep 1
        snapshot final && latest final && stable && ((seq>=prior && rc==0)) || break
        n=0 terminal=0 ok=0
        while IFS= read -r row; do
            ((++n))
            if [[ $row =~ $reply ]] && ((BASH_REMATCH[1]==BASH_REMATCH[3] && BASH_REMATCH[1]>=seq)); then
                ok=${BASH_REMATCH[1]}
            fi
        done <finish.log
        while IFS= read -r row; do
            case $row in
                N150_DESKTOP_END*)
                    if [[ $row == "N150_DESKTOP_END gen=$g client=$c seq=$ok status=0 restored=1" ]]; then
                        ((++terminal))
                    else terminal=-100000; fi ;;
                N150_BCS_*|N150_HCP_*|N150_RCS_IRIS*|N150_IRIS_FILE*|N150_MEDIA_RETURN*|N150_VCS_*|N150_PEER\ *)
                    if ((terminal)); then terminal=-100000; fi ;;
            esac
        done <final.log
        if ((terminal || n!=1 || !ok)); then break; fi
    done
    if ((terminal==1 && ok>0 && n==1)); then
        released=1
        summary "Release PASS  gen=$g client=$c seq=$ok restored=1 CPU"
    else
        fatal=${fatal:-release_unconfirmed}
        summary "Release FAIL  $fatal"
    fi
}
released=0
finish_session
# Run only after desktop return. This software reference must not compete
# for a VCS file or affect the mixed workload's BCS measurements.
av_reference() {
    local name=$1 label=$2 timeout=$3 rate=$4
    if ((!released)) || [[ -n $fatal ]]; then
        summary "$label NOT TESTED  ${fatal:-release_unconfirmed}"
        return
    fi
    local pid ticks=0 status=0 row observed=0 state= phase=
    local verdict='^N150_AV_RESULT state=(RECORDED|BLOCKED) phase=([a-z_]+) closed=1 decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE$'
    log "begin $name seconds=$SECONDS"
    /boot/system/data/n150-direct/N150Player "--suite-$name" </dev/null >"$name.log" 2>&1 &
    pid=$!
    while kill -0 "$pid" 2>/dev/null; do
        if ((ticks>=timeout)) || ! /bin/sleep 1; then
            status=124 fatal=av_unresolved
            break
        fi
        ((++ticks))
    done
    if ((status!=124)); then wait "$pid"; status=$?; fi
    log "end $name rc=$status seconds=$SECONDS"
    if ((status!=124)); then
        while IFS= read -r row; do
            [[ $row == *N150_AV_RESULT* ]] || continue
            if [[ $row =~ $verdict ]]; then
                state=${BASH_REMATCH[1]} phase=${BASH_REMATCH[2]}
                ((++observed))
            else observed=-100000; fi
        done <"$name.log"
    fi
    if ((observed==1 && status==0)) && [[ $state == RECORDED && $phase == complete ]]; then
        summary "$label SOFTWARE  1080p$rate Media Kit audio clock, speaker and scanout unmeasured"
    elif ((observed==1 && status==2)) && [[ $state == BLOCKED && $phase =~ ^(screen_or_roster|clock|output|mixer|open|incomplete)$ ]]; then
        summary "$label BLOCKED  phase=$phase"
    else
        fatal=${fatal:-av_failure}
        summary "$label FAIL  rc=$status"
    fi
}
av_reference av Audio 75 25
av_reference av24 Audio24 105 24
av_reference av30 Audio30 105 30
av_reference av60 Audio60 105 60
# Compact routing index for the owner. Its rows must agree with the
# full logs and never award a hardware backend to a failed/blocked step.
result_index() {
    local row label state why trace layer backend prefix tail kind earlier
    local -a seen=()
    IFS= read -r row && [[ $row == "N150 ${build:0:10}  |  scanout timing unmeasured" ]] || return 1
    printf 'source\ttest\tlayer\tbackend\tresult\tlog\tdetail\n'
    while IFS= read -r row; do
        # Like the results dialog, split at the first padded separator.
        # The producer uses two spaces after a status and may pad the
        # label. Status words in a diagnostic detail are not another result.
        [[ $row == *'  '* && $row != ' '* ]] || return 1
        prefix=${row%%'  '*} tail=${row#*'  '}
        label= state= why=
        for kind in PASS BLOCKED SOFTWARE FAIL 'NOT TESTED'; do
            if [[ $prefix == *" $kind" ]]; then
                label=${prefix%" $kind"} state=$kind why=$tail
                break
            fi
        done
        if [[ -z $state ]]; then
            label=$prefix
            while [[ $tail == ' '* ]]; do tail=${tail#' '}; done
            for kind in PASS BLOCKED SOFTWARE FAIL 'NOT TESTED'; do
                if [[ $tail == "$kind  "* ]]; then
                    state=$kind why=${tail#"$kind  "}
                    break
                fi
            done
        fi
        [[ -n $label && $label != *' ' && -n $state && -n $why && $why != ' '* ]] || return 1
        for earlier in "${seen[@]}"; do [[ $label != "$earlier" ]] || return 1; done
        seen+=("$label")
        case $label in
            CPU) layer=baseline backend=CPU trace=cpu.log ;;
            2D) layer=desktop backend=BCS0 trace=server.log ;;
            Window) layer=WindowBuffer backend=BCS0 trace=desktop.log ;;
            Layers) layer=opaque_layers backend=BCS0 trace=desktop.log ;;
            RCS0) layer=fixed_draw backend=RCS0 trace=rcs.log ;;
            'VCS0 IP') layer=fixed_avc backend=VCS0 trace=vcs.log ;;
            'EGL reference') layer=EGL backend=CPU trace=reference.log ;;
            'GL window') layer=BScreen backend=CPU_upload trace=present.log ;;
            'GL compute'|'GL draw'|'GL texture'|'GL triangle'|'GL blend'|'GL depth')
                layer=OpenGL backend=Iris_RCS0 trace=${label#GL }.log ;;
            'Video suite') layer=loader backend=UNKNOWN trace=video.log ;;
            'HCP Main') layer=decode backend=VCS0 trace=mainclip.log ;;
            'HCP Main10') layer=decode backend=VCS0 trace=tenclip.log ;;
            'VP9 Profile0') layer=decode backend=VCS0 trace=vpclip.log ;;
            'VP9 Profile2') layer=decode backend=VCS0 trace=deepclip.log ;;
            AVC60) layer=MediaKit_AVC backend=UNKNOWN trace=vld60.log ;;
            Audio|Audio24|Audio30|Audio60) layer=MediaKit_audio backend=CPU trace=av${label#Audio}.log ;;
            Release) layer=session backend=owner trace=finish.log ;;
            Mixed) layer=MediaKit_windows backend=UNKNOWN trace=mixed.log ;;
            h264-ip|hevc-main|hevc-main10|vp9-8|vp9-10|av1-8|av1-10)
                layer=decode backend=VCS0 trace=video/$label.log ;;
            *) return 1 ;;
        esac
        case $state in
            SOFTWARE) state=CPU backend=CPU ;;
            'NOT TESTED') state=NOT_RUN backend=NONE ;;
            BLOCKED|FAIL) backend=UNKNOWN ;;
        esac
        if [[ ! -s $trace ]]; then trace=protocol.txt; fi
        why=${why//$'\t'/ }
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$build" "$label" "$layer" "$backend" "$state" "$trace" "$why" || return 1
    done
    [[ -z $row && ${#seen[@]} -gt 0 ]]
}
result_index <SUMMARY.txt >RESULTS.tsv || exit 1
log "results_index=v1"
log "finished seconds=$SECONDS stop=${fatal:-none}"
"$report" archive || exit 1
exit 0
