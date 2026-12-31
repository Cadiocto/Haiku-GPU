#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Relocate the two Live scripts into a disposable Linux tree. No GPU or Haiku."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess as sp
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2] / 'experiments/run002'
APP = ROOT / 'app_server'
VIDEO = ROOT / 'research/tl18-coordination/video-139/run.sh'
BUILD = '0123456789abcdef0123456789abcdef01234567'
SID = '123456789abcdef0abcdef0123456789'
PROBE = '''RENKU-N150 RUN002 read-only report v5
efi_boot_inventory=valid records=10 bytes=4096 authority=none
pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0
dmar=confirmed source=ACPICA stage=parsed status=0
table_bytes=136 revision=2 flags=05 header_checksum=23
DRHD=2 RMRR=1 address_bits=39
firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)
drhd[0]: segment=0 endpoint=1 include_all=0 vtd_sample=confirmed VER=00000010 GSTS=80000000
drhd[1]: segment=0 endpoint=0 include_all=1 vtd_sample=confirmed VER=00000010 GSTS=80000000
vtd_snapshot=confirmed identity_dma_candidate=unknown
boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed
protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown
ggtt_scanout_sample=unknown table_kib=0 pages=0 runs=0 (not ownership)
native_pin_selftest=0 display_owner_module=0 display_owner_state=0 (no GPU DMA)
probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6'''
STAGES = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
VIEW = runpy.run_path(str(APP / 'view-report.py'))['RGB']
TIMES = ('TL18_VIEW_TIMES screen=1920x1200 sync_us=' + '/'.join(['21']*16)
         + ' read_us=' + '/'.join(['57']*17))
runpy.run_path(str(APP / 'view-report.py'))['parse'](VIEW+'\n'+TIMES+'\n')

# Use the production benchmark writer and the actual report executable.
SAMPLES = r'''
#include "N150DesktopRun.h"
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    n150_run::Sample points[480];
    for (int i=0;i<480;++i) {
        const int64_t t=(!strcmp(argv[1],"cpu") ? 5000 : 9005000)+i*16667;
        points[i]={t,t+100+i%37};
    }
    n150_run::report(n150_run::Scene(true),!strcmp(argv[1],"cpu"),480,16667,
        points,{10,20},{1500010,2500020},0,480);
}
'''

# These programs only produce process output and append modeled syslog rows.
# The reader, boot gate, join of counters/IDs, metrics and archive are real.
MODEL = r'''#!/bin/bash
set -eu
if [[ $1 != --blend-iris && $1 != --depth-iris ]]; then
    [[ -z ${N150_WINDOW_OUTPUT+x} ]] || exit 5
fi
printf '%s\n' "$*" >>"$LAB/commands"
kernel() {
    local msg="$*" dest=syslog header="2026-12-29 12:00:00 KERN: "
    if [[ $MODE == split && $msg == N150_PEER* ]]; then msg="${msg:0:8}$header${msg:8}"; fi
    if [[ $MODE == no_peer && $msg == 'N150_PEER '* ]]; then return; fi
    if [[ ( $MODE == delayed && -e $LAB/first ) ||
          ( $MODE == delayed_va && $msg == N150_MEDIA_RETURN* ) ||
          ( $MODE == reject_slow && $msg == N150_IRIS_RETURN*" file=53 "* ) ||
          ( $FAULT == slow_return && $msg == N150_IRIS_RETURN*" file=52 "* ) ||
          ( $FAULT == slow_return && $msg == N150_MEDIA_RETURN*" last=19 "* ) ]]; then
        dest=pending
        echo 5 >"$LAB/wake"
    fi
    printf '%s%s\n' "$header" "$msg" >>"$LAB/$dest"
}
hcpturn() {
    local old=$1 end=$2 p=$3 file=$4 serial j i target err
    kernel "N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=$old id=$old"
    for i in 0 1 2 3; do
        if ((i==2)); then
            for ((j=1;j<=end-old;++j)); do
                serial=$((old+j)) target=$((file==4?(p<32?23:15)-j:100+j%4)) err=00000000
                if [[ $FAULT == hcp_cabac && $serial == 23 ]]; then err=00000001; fi
                if [[ $FAULT == vp_error && $serial == 44 ]]; then err=00000001; fi
                kernel "N150_HCP_SAMPLE gen=73 profile=$p file=$file seq=$j target=$target serial=$serial id=$serial csb=8194 el=00008001 cabac=$err dec=00000000"
            done
        fi
        kernel "N150_BCS_VD0_CACHE gen=73 phase=$((i/2)) sample=$((i%2)) mocs3=00000005 l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1"
    done
    kernel "N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=$end id=$end"
    kernel "N150_BCS_VD0_BACK gen=73 proof=1 serial=$end id=$end"
}
iris_file() {
    local id=$1 count=$2 i slot size
    [[ $MODE == reject_* || $MODE == measured || $MODE == reused_tag || $MODE == iris_missing_return || $MODE == iris_job_drift ]] || return 0
    echo "IRIS_FD file=$id"
    kernel "N150_IRIS_FILE gen=73 team=$$ file=$id measure=0 issued=1"
    for ((i=1;i<=count;++i)); do
        size=2464 slot=0 nbo=4
        if ((i>=3)); then nbo=12; fi
        if ((i==2)); then size=360 slot=1; if ((id<=52)); then size=768 nbo=9; fi; fi
        if ((i==1)); then size=448 slot=0; fi
        if ((i==1 && id>=57)); then size=3032 nbo=14; if ((id>=59)); then size=2192; fi; fi
        if ((i==1 && id>=61)); then size=3984 nbo=13; fi
        if [[ $FAULT == pbo_owner && $id == 62 && $i == 1 ]]; then nbo=14; fi
        if [[ $i == 1 && ( ( $FAULT == pbo_refused && $id == 61 ) ||
                ( $FAULT == pbo_noblend && $id == 59 ) ) ]]; then
            kernel "N150_RCS_IRIS gen=73 team=$$ file=$id seq=1 slot=0 bytes=$size objects=$nbo returned=1 state=refused stage=command"
            kernel "N150_IRIS_RETURN gen=73 team=$$ file=$id returned=1"
            echo 'FAIL unsupported Iris submission'
            exit 1
        fi
        if [[ $MODE == iris_job_drift && $id == 51 && $i == 2 ]]; then continue; fi
        if [[ $MODE == reject_shared* && ( $id == 53 || $id == 55 ) ]]; then
            local stop=6
            if [[ $MODE == reject_shared3 ]]; then stop=4; fi
            if [[ $MODE == reject_shared4 ]]; then stop=5; fi
            if ((id==55 && i==3)); then size=1624; fi
            if ((i==4)); then size=360 slot=1 nbo=4; fi
            if ((i==5)); then size=1288; fi
            if [[ $MODE == reject_shared_bad && $i == 4 ]]; then nbo=5; fi
            if ((i==stop)); then
                if [[ $i == 6 && $MODE != reject_shared_missing ]]; then
                    if ((id==53)); then echo 'IRIS_RCS_FRAME=1 completed=5 submitted=5 pixels=1024'
                    else echo 'IRIS_RCS_TEXTURE=1 completed=5 submitted=5 pixels=16384 new_requests=3'; fi
                fi
                kernel "N150_RCS_IRIS gen=73 team=$$ file=$id seq=$i slot=$slot bytes=$size objects=$nbo returned=1 state=refused stage=command"
                kernel "N150_IRIS_RETURN gen=73 team=$$ file=$id returned=1"
                echo 'FAIL unsupported Iris submission'
                exit 1
            fi
        elif [[ $MODE == reject_* && $id == 53 && $i == 3 ]]; then
            local state=refused stage=command seq=3
            case $MODE in
                reject_safe) slot=1 nbo=11 ;;
                reject_objects) slot=1 ;;
                reject_slot) nbo=11 ;;
                reject_stage) slot=1 nbo=11 stage=profile ;;
                reject_trace) stage=profile ;;
                reject_unaligned) size=2463 ;;
            esac
            if [[ $MODE == reject_bind ]]; then stage=bind; fi
            if [[ $MODE == reject_lost ]]; then state=lost; fi
            if [[ $MODE == reject_stale ]]; then seq=2; fi
            kernel "N150_RCS_IRIS gen=73 team=$$ file=$id seq=$seq slot=$slot bytes=$size objects=$nbo returned=1 state=$state stage=$stage"
            if [[ $MODE == reject_wrong ]]; then id=52; fi
            if [[ $MODE != reject_open ]]; then kernel "N150_IRIS_RETURN gen=73 team=$$ file=$id returned=1"; fi
            echo 'FAIL frame EGL=0x3000 GL=0'
            exit 1
        fi
        kernel "N150_RCS_IRIS gen=73 team=$$ file=$id seq=$i slot=$slot bytes=$size objects=$nbo returned=1 state=completed stage=return"
    done
    if [[ $MODE == iris_missing_return && $id == 52 ]]; then return; fi
    if [[ $FAULT == pbo_no_return && $id == 62 ]]; then return; fi
    kernel "N150_IRIS_RETURN gen=73 team=$$ file=$id returned=1"
}
vd0() {
    local tag=$1 i mode=00000008 prev=0 state=00000001
    if [[ $tag == 11 ]]; then prev=3 state=00008001; fi
    if [[ $MODE == reused_tag && $tag == 11 ]]; then prev=0; fi
    if [[ $MODE == legacy_vd0 ]]; then mode=00000000; fi
    kernel "N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=$mode el=$state ctl=00000000 serial=$prev id=$prev"
    for i in 0 1 2 3; do
        if ((i==2)) && [[ $MODE == reject_* || $MODE == measured || $MODE == reused_tag ]]; then
            local j serial target dim fid=4 top=3
            if ((tag==11)); then fid=90 top=8; fi
            for ((j=1;j<=top;++j)); do
                serial=$((tag-top+j)) target=$((21+j%2)) dim='128 height=80'
                if ((tag==11)); then target=$((100+j%4)) dim='256 height=144'; fi
                kernel "N150_VCS_SAMPLE gen=73 file=$fid seq=$j target=$target serial=$serial id=$serial csb=8194 el=00008001 mfx=00000000 conceal=00000000 width=$dim"
            done
        fi
        if [[ $MODE == missing_cache && $i == 1 ]]; then continue; fi
        kernel "N150_BCS_VD0_CACHE gen=73 phase=$((i/2)) sample=$((i%2)) mocs3=00000005 l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1"
    done
    kernel "N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=$tag id=$tag"
    if [[ $MODE == stale_vd0 ]]; then tag=2; fi
    kernel "N150_BCS_VD0_BACK gen=73 proof=1 serial=$tag id=$tag"
}
bcs() {
    local seq=$1 client=4 fills=$1
    if [[ $MODE == no_fresh_fill && $seq -ge 32 ]]; then fills=32; fi
    if [[ $MODE == change_owner && $seq == 48 ]]; then client=5; fi
    if [[ $MODE == no_bcs ]]; then return; fi
    kernel "N150_BCS_WORK gen=73 client=$client seq=$seq fills=$fills copies=$seq regions=$((seq/4)) verified=1"
}
layers() {
    local seq=$1 owner=$2 src=21474836478 failed=0 angle=90 at=16000000 verified=3 d=1
    if ((seq==32)); then
        verified=1 at=10000000 d=0
        if [[ $MODE == carry_layers ]]; then verified=3; fi
        if [[ $MODE == single_layers ]]; then return; fi
        if [[ $MODE == angle_layers ]]; then angle=270; fi
        if [[ $MODE == stale_layers ]]; then at=9004999; fi
    elif [[ $MODE == late_layers ]]; then at=18000000; fi
    if [[ $MODE == buffer_layers ]]; then src=21474836477; fi
    if [[ $MODE == failed_layers ]]; then failed=1; fi
    kernel "app_server TL18 frame_total gen=73 client=$owner src=$src dst=21474836479 submit=$seq complete=$seq ctl=$seq exec=$seq verified=$seq fill=$((8+d)) copy=$((seq-12-2*d)) batch=$((4+d)) pixels=$((seq*200000)) upload_B=$(((seq-8)*800000)) read_B=$((seq*800000)) commit_B=$((seq*800000)) requests=$seq declined=0 invalid=0 offline=0 failed=$failed"
    if [[ $MODE != missing_clock_layers || $seq == 32 ]]; then
        kernel "app_server TL18 frame_clock at_us=$at angle=$angle requests=$seq complete=$seq"
    fi
    kernel "app_server TL18 frame_layers requests=5 verified=$verified pixels=$((verified*1024)) gather_B=$((verified*4096)) complete=$seq"
    if [[ $MODE == between_layers || $MODE == missing_window ]]; then return; fi
    local f=$((2+d)) k=$((4+2*d)) b=$((1+d)) px
    if [[ $MODE == same_window ]]; then f=2 k=4 b=1; fi
    if [[ $MODE == zero_window ]]; then f=0 k=0 b=0; fi
    if [[ $MODE == partial_window ]]; then b=1; fi
    px=$((f*256*128+k*959*639+b*(379*32+923*48)))
    if [[ $MODE == wrong_window && $seq == 48 ]]; then ((++px)); fi
    if [[ $MODE == owner_window && $seq == 48 ]]; then owner=5; fi
    if [[ $MODE == seq_window && $seq == 48 ]]; then seq=47; fi
    kernel "app_server N150_WINDOW_BLT gen=73 client=$owner seq=$seq fills=$f copies=$k batches=$b pixels=$px"
}
case "$*" in
    '--cpu window 480')
        bcs 1
        bcs 16
        if [[ $MODE == early_layers ]]; then layers 19 4; fi
        "$LAB/samples" cpu ;;
    '--server window 480')
        if [[ $MODE != only_view ]]; then bcs 32; fi
        if [[ $MODE != early_layers ]]; then layers 32 4; fi
        if [[ $MODE == between_layers ]]; then layers 41 4; fi
        if [[ $MODE == rotated ]]; then mv "$LAB/syslog" "$LAB/syslog.1"; fi
        if [[ $MODE == rotate_lost ]]; then : >"$LAB/syslog"; fi
        if [[ $MODE != only_view ]]; then bcs 48; fi
        if [[ $MODE == stale_bcs ]]; then bcs 48; fi
        if [[ $MODE == lost_server ]]; then kernel 'N150_BCS_FAILED result=1'; fi
        if [[ $MODE == lost_stream ]]; then kernel 'app_server TL18 compose_cpu stream_lost=1'; fi
        if [[ $MODE == lost_binding ]]; then kernel 'app_server TL18 compose_cpu binding_lost=1'; fi
        case $MODE in
            foreign_layers) layers 48 5 ;;
            early_layers|between_layers) ;;
            future_layers) layers 49 4 ;;
            *) layers 48 4 ;;
        esac
        if [[ $MODE == wrong_route ]]; then "$LAB/samples" cpu
        else "$LAB/samples" server; fi ;;
    --check-view)
        if [[ $MODE == no_gui ]]; then exit 75; fi
        if [[ $MODE == gui_retry && ! -e $LAB/window ]]; then touch "$LAB/window"; exit 75; fi
        if [[ ! -e $LAB/first ]]; then
            touch "$LAB/first"
            if [[ $MODE == only_view ]]; then bcs 32; fi
        elif [[ $MODE != no_resume ]]; then
            bcs "$(<"$LAB/next")"
            if [[ -e "$LAB/skipped" ]]; then
                rm "$LAB/skipped"
                echo 55 >"$LAB/next"
            elif [[ $(<"$LAB/next") == 51 && $MODE == measured ]]; then
                kernel "N150_HCP_RESUME gen=73 client=4 profile=8 completed=51 profiles=1536"
            elif [[ $(<"$LAB/next") == 52 ]]; then
                kernel "N150_HCP_RESUME gen=73 client=4 profile=16 completed=52 profiles=1560"
            elif [[ $(<"$LAB/next") == 53 && $FAULT != vp_refuse ]]; then
                kernel "N150_HCP_RESUME gen=73 client=4 profile=32 completed=53 profiles=1560"
            elif [[ $(<"$LAB/next") == 54 ]]; then
                kernel "N150_HCP_RESUME gen=73 client=4 profile=64 completed=54 profiles=1656"
            fi
            if [[ $(<"$LAB/next") == 50 ]]; then
                case $MODE in
                    measured|reject_*|reused_tag|iris_missing_return|iris_job_drift|wrong_seq|repeat_bind|unmeasured)
                        bind='N150_BOARD_BIND gen=73 client=4 seq=50 iris=1 profiles=1536'
                        if [[ $MODE == wrong_seq ]]; then bind=${bind/seq=50/seq=49}; fi
                        if [[ $MODE == unmeasured ]]; then bind=${bind/profiles=1536/profiles=1552}; fi
                        kernel "$bind"
                        if [[ $MODE == repeat_bind ]]; then kernel "$bind"; fi ;;
                esac
            fi
        fi
        if [[ $MODE == wrong_screen ]]; then sed s/1920x1200/1200x1920/ "$LAB/view"
        elif [[ $MODE == wrong_digest ]]; then sed s/971b60326d5a6d41/971b60326d5a6d40/ "$LAB/view"
        else cat "$LAB/view"; fi ;;
    --qualify-main|--qualify-main10|--qualify-vp9-0|--qualify-vp9-2)
        before=50 p=8 op=65543 old=19
        if [[ $1 == --qualify-main10 ]]; then before=51 p=16 op=65544 old=22; fi
        if [[ $1 == --qualify-vp9-0 ]]; then before=52 p=32 op=65545 old=41; fi
        if [[ $1 == --qualify-vp9-2 ]]; then before=53 p=64 op=65546 old=44; fi
        echo "$((before+1))" >"$LAB/next"
        if [[ $MODE != measured || ( $FAULT == vp_refuse && $p == 32 ) ||
              ( $FAULT == vld_cold_vp9 && $p == 32 ) || ( $FAULT == vld_cold_main && $p == 8 ) ||
              ( $FAULT == vld_first_hevc && $p == 16 ) || ( $FAULT == vld_first_vp9 && $p == 64 ) ||
              ( $FAULT == vld_bad_second && $p == 16 ) || ( $FAULT == vld_bad_file && $p == 32 ) ]]; then
            if [[ $FAULT == vld_* ]]; then
                touch "$LAB/skipped"
                if [[ $FAULT != vld_first_* ]]; then
                    file=99 mask=1536
                    if [[ $p == 32 ]]; then file=101 mask=1560; fi
                    if [[ $FAULT == vld_bad_file ]]; then file=100; fi
                    if [[ $p == 16 ]]; then mask=1560; fi
                    kernel "N150_HCP_AVC_READY gen=73 client=4 profile=$p file=$file last=$old profiles=$mask completed_before=$before"
                fi
            fi
            kernel "N150_HCP_SKIP gen=73 client=4 profile=$p loaded=0 completed_before=$before"
            echo "TL18_QUAL op=$op ok=0 completed=$before elapsed_us=5 gen=73 client=4 completed_before=$before"
            exit 1
        fi
        end=$((old+3))
        hcpturn "$old" "$end" "$p" 4
        kernel "N150_HCP_PROBE gen=73 client=4 profile=$p first=$((old+1)) last=$end id=$end verified=3 y_errors=0 uv_errors=0 rc=0 stop=0 returned=1 completed_before=$before"
        echo "TL18_QUAL op=$op ok=1 completed=$before elapsed_us=1345 gen=73 client=4 completed_before=$before" ;;
    --finish-session)
        if [[ $MODE == finish_failed ]]; then exit 1; fi
        current=$(sed -n 's/^.*N150_BCS_WORK gen=73 client=4 seq=\([0-9]*\) .*/\1/p' "$LAB/syslog" | tail -1)
        current=${current:-50}
        echo "TL18_QUAL op=65542 ok=1 completed=$current elapsed_us=4200 gen=73 client=4 completed_before=$current"
        if [[ $MODE == finish_wrong ]]; then ((++current)); fi
        if [[ $MODE != finish_lost ]]; then
            kernel "N150_DESKTOP_END gen=73 client=4 seq=$current status=0 restored=1"
        fi
        if [[ $MODE == finish_stale ]]; then bcs "$((current+1))"; fi ;;
    --qualify-rcs|--qualify-vcs-ip)
        ret=1 paused=0
        if [[ $MODE == cold || ( $MODE == cold_el && $1 == --qualify-rcs ) ]]; then
            op=65538 seq=48 engine=1 why=legacy
            if [[ $1 == --qualify-vcs-ip ]]; then op=65539 seq=49 engine=2; fi
            if [[ $MODE == cold_el ]]; then why=cold_el; fi
            binding="gen=73 client=4 completed_before=$seq"
            if [[ $engine == 1 ]]; then
                gfx=00000000
                if [[ $MODE == cold_el ]]; then gfx=00000008; fi
                kernel "N150_RCS_ENTRY gen=73 mi=00000300 gfx=$gfx el=00000000 ctl=00000000"
                kernel "N150_RCS_COLD_RATE gen=73 ctc0=0 rpm0=14 ctc1=0 rpm1=14 nominal_hz=19200000"
                kernel "N150_RCS_COLD_NO_CLOCK gen=73 reason=preimage"
            fi
            kernel "N150_PEER_SKIP engine=$engine reason=$why loaded=0 returned=1 $binding"
            kernel "N150_PEER op=$op rc=-7 paused=0 $binding"
            printf '%d\n' "$((seq+1))" >"$LAB/next"
            echo "TL18_QUAL op=$op ok=0 completed=$seq elapsed_us=700 $binding"
            exit 1
        fi
        if [[ $1 == --qualify-rcs ]]; then
            op=65538 seq=48
            if [[ $MODE == between_layers ]]; then
                kernel 'N150_RENDER_PRE gen=73 backing=1 pat=3 wa=1 aux=1 dss=3 eu1=0 eu2=0 slices1=1 slices2=1'
            else
                kernel 'N150_RCS_RATE gen=73 ctc0=0 rpm0=14 ctc1=0 rpm1=14 nominal_hz=19200000'
                kernel 'N150_RENDER_PRE gen=73 backing=1 pat=3 wa=1 aux=1 dss=33 eu1=25 eu2=25 slices1=1 slices2=1'
                enabled=64572
                if [[ $MODE == bad_topo ]]; then enabled=65535; fi
                kernel "N150_RCS_TOPO gen=73 dss_mask=33 eu_mask_per_dss=$enabled vcs_mask=5 vecs_mask=1"
            fi
            for i in 0 1 2; do
                ticks=$((5000+216000*i)) begin=$((1000000+11250*i)) width=2
                if [[ $MODE == bad_clock && $i == 2 ]]; then ticks=837000; fi
                if [[ $MODE == wide_clock && $i == 1 ]]; then width=51; fi
                if [[ $MODE == missing_clock && $i == 1 ]]; then continue; fi
                kernel "N150_RCS_CLOCK gen=73 sample=$i begin_us=$begin end_us=$((begin+width)) ticks=$ticks valid=1"
            done
            if [[ $MODE == lost_peer ]]; then ret=0 paused=1; fi
            proof="N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=$ret"
        else
            op=65539 seq=49
            vd0 3
            proof='N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1'
        fi
        binding="gen=73 client=4 completed_before=$seq"
        kernel "$proof $binding"
        if [[ $MODE == twice && $op == 65538 ]]; then kernel "$proof $binding"; fi
        kernel "N150_PEER op=$op rc=0 paused=$paused $binding"
        printf '%d\n' "$((seq+1))" >"$LAB/next"
        echo "TL18_QUAL op=$op ok=1 completed=$seq elapsed_us=25999 $binding" ;;
    --verify-loader)
        if [[ $MODE == bad_loader ]]; then echo "GPU=NOT_RUN"; exit 0; fi
        echo 'N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN' ;;
    --capture-av60-vld)
        echo 56 >"$LAB/next"
        if [[ $FAULT == vld_no_back ]]; then echo 55 >"$LAB/next"; fi
        if [[ $FAULT != vld_* ]]; then
            echo 'N150_AV_RESULT state=BLOCKED phase=output closed=1 decode=NONE requested=PRIVATE_VLD speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE'
            exit 2
        fi
        if [[ $FAULT == vld_cpu ]]; then
            echo 'N150_AV_RESULT state=BLOCKED phase=output closed=1 decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE'
            exit 2
        fi
        base=63
        if [[ $FAULT == vld_cold_main ]]; then base=19; fi
        if [[ $FAULT == vld_cold_vp9 ]]; then base=41; fi
        worker=$(($$+1)) file=104 stop=$((base+3780)) tag=$((stop-2046))
        if [[ $FAULT == vld_stale ]]; then file=103; fi
        if [[ $FAULT == vld_team ]]; then ((++worker)); fi
        kernel "N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=$base id=$base"
        for i in 0 1 2 3; do
            if ((i==2)); then
                for ((j=1;j<=3780;++j)); do
                    ((j<=16 || j%120==0)) || continue
                    if [[ $FAULT == vld_missing && $j == 2040 ]]; then continue; fi
                    serial=$((base+j)) id=$(((serial-1)%2046+1)) mfx=00000000
                    if [[ $FAULT == vld_wrap && $j == 2040 ]]; then ((++id)); fi
                    if [[ $FAULT == vld_err && $j == 1800 ]]; then mfx=00000001; fi
                    kernel "N150_VCS_SAMPLE gen=73 file=$file seq=$j target=$((100+j%4)) serial=$serial id=$id csb=8194 el=00008001 mfx=$mfx conceal=00000000 width=1920 height=1088"
                done
            fi
            kernel "N150_BCS_VD0_CACHE gen=73 phase=$((i/2)) sample=$((i%2)) mocs3=00000005 l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1"
        done
        kernel "N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=$stop id=$tag"
        kernel "N150_BCS_VD0_BACK gen=73 proof=1 serial=$stop id=$tag"
        if [[ $FAULT == vld_stop ]]; then ((--stop)); fi
        kernel "N150_MEDIA_RETURN gen=73 profile=1024 team=$worker file=$file last=$stop stop=$stop returned=1"
        if [[ $FAULT == vld_partial ]]; then exec "$LAB/avsuite" partial 60; fi
        exec "$LAB/avsuite" ok 60 ;;
    --suite-av|--suite-av24|--suite-av30|--suite-av60)
        if [[ $FAULT == vld_complete && $1 == --suite-av24 ]]; then exec "$LAB/avcpu" ok 24; fi
        if [[ $MODE == av_fault && $1 == --suite-av30 ]]; then
            echo 'N150_AV_RESULT state=ERROR phase=close closed=0 decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE'
            exit 1
        fi
        echo 'N150_AV_RESULT state=BLOCKED phase=output closed=1 decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE'
        exit 2 ;;
    --present-gl)
        cmp "$LAB/ordered" - || exit 1
        if [[ $FAULT == pbo_owner_lost ]]; then kernel 'N150_BCS_FAILED result=1'; fi
        echo 'N150_GL_WINDOW w=400 h=256 copies=4 rgba_pixels=65536 rgb_pixels=102400 bad_rgb=0 bgr_fnv64=36d826607d192e25 read_us=11 upload=CPU scanout=UNMEASURED'
        if [[ $FAULT == pbo_extra ]]; then echo extra; fi ;;
    --blend-iris|--depth-iris)
        if [[ $IRIS == absent ]]; then echo 'UNSUPPORTED stage=software-renderer'; exit 77; fi
        fid=58 mark=BLEND
        data=blend
        detail='blends=2 exact_pixels=32768 turns=1,3'
        if [[ $1 == --depth-iris ]]; then
            fid=60 mark=DEPTH data=depth
            detail='views=32 draws=2 exact_pixels=32768 depth=24'
        fi
        for color in 1 17; do
            iris_file "$((++fid))" 2
            echo "IRIS_RCS_$mark=$color completed=2 submitted=2 pixels=16384"
        done
        if [[ $MODE != iris && $FAULT != pbo_stale ]]; then
            [[ ${N150_WINDOW_OUTPUT:-none} == 3 && ! -e .iris-rgba ]]
            case $FAULT:$data in
                pbo_short:depth) head -c 131071 "$LAB/$data" >&3 ;;
                pbo_double:blend) cat "$LAB/$data" "$LAB/$data" >&3 ;;
                pbo_repeat:depth) cat "$LAB/blend" >&3 ;;
                pbo_swap:blend) cat "$LAB/depth" >&3 ;;
                pbo_swap:depth) cat "$LAB/blend" >&3 ;;
                pbo_corrupt:depth) printf X >&3; tail -c 131071 "$LAB/depth" >&3 ;;
                pbo_closed:depth) echo 'FAIL picture transport'; exit 1 ;;
                *) cat "$LAB/$data" >&3 ;;
            esac
        fi
        echo "PASS adapter=iris-46d4 cycles=2 contexts=2 $detail stale_refused=2 rcs_receipts=2 scanout=NOT_RUN" ;;
    --triangle-iris)
        if [[ $IRIS == absent ]]; then echo 'UNSUPPORTED stage=software-renderer'; exit 77; fi
        fid=56
        if [[ $FAULT == pbo_stale ]]; then echo stale >.iris-rgba; fi
        for color in 1 17; do
            iris_file "$((++fid))" 2
            echo "IRIS_RCS_TRIANGLE=$color completed=2 submitted=2 pixels=1024"
        done
        echo 'PASS adapter=iris-46d4 cycles=2 contexts=2 triangles=2 exact_pixels=2048 stale_refused=2 rcs_receipts=2 scanout=NOT_RUN' ;;
    --texture-software)
        echo 'PASS adapter=softpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN' ;;
    --compute-iris|--require-iris|--texture-iris)
        if [[ $IRIS == absent ]]; then echo 'UNSUPPORTED stage=software-renderer'; exit 77; fi
        if [[ $1 == --compute-iris ]]; then
            fid=50
            for value in 9e377c46 9e367c46; do
                iris_file "$((++fid))" 2
                if [[ $MODE == bad_xor ]]; then value=9e377c46; fi
                echo "SSBO_XOR word=1535 value=0x$value unchanged=3071 guards=2048"
                echo 'IRIS_RCS_COMPUTE new_requests=2 completed=2'
            done
            echo 'PASS adapter=iris-46d4 cycles=2 compute=2 checked_words=6144 rcs_receipts=2 scanout=NOT_RUN'
            if [[ $MODE == lost_gl ]]; then kernel 'N150_BCS_FAILED result=1'; fi
            exit 0
        fi
        if [[ $1 == --require-iris && $MODE == reject_setup* ]]; then
            kernel "N150_IRIS_FILE gen=73 team=$$ file=53 measure=0 issued=1"
            if [[ $MODE == reject_setup ]]; then kernel "N150_IRIS_RETURN gen=73 team=$$ file=53 returned=1"; fi
            echo 'UNSUPPORTED stage=egl-context-33'
            exit 77
        fi
        limit=32
        if [[ $1 == --texture-iris ]]; then limit=36; fi
        fid=52
        if ((limit==36)); then fid=54; fi
        for ((i=1;i<=limit;++i)); do
            n=$(((i-1)%(limit/2)+1))
            if ((n==1)); then iris_file "$((++fid))" "$((limit/2+2))"; fi
            if [[ $1 == --require-iris ]]; then
                case $n in
                    [5-8]) pixels=1280 ;; 9|1[0-2]) pixels=1152 ;; *) pixels=1024 ;;
                esac
                if [[ $MODE == missing_gl && $i == 32 ]]; then continue; fi
                if [[ $MODE == stale_gl ]]; then n=1; fi
                echo "IRIS_RCS_FRAME=$i completed=$((n+2)) submitted=$((n+2)) pixels=$pixels"
            else
                echo "IRIS_RCS_TEXTURE=$i completed=$((n+2)) submitted=$((n+2)) pixels=$((n>16?2304000:16384)) new_requests=1"
            fi
        done
        if [[ $1 == --require-iris ]]; then
            row='frames=32 exact_pixels=35840 resizes=6 stale_refused=32'
        else
            if [[ $MODE != missing_stats ]]; then
                echo 'IRIS_TEXTURE_METRICS frames=32 fps=78.00 cpu_pct=34.00 p95_us=4000 p99_us=4200 over_16667us=0 repeated=0'
            fi
            row='texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2'
        fi
        echo "PASS adapter=iris-46d4 cycles=2 contexts=4 $row rcs_receipts=$limit scanout=NOT_RUN" ;;
    '--suite-window cpu'|'--suite-window avc-copy')
        request=$2
        if [[ $request == avc-copy ]]; then
            echo "N150_MEDIAKIT open=OK codec=AVC_IP worker=20001 output=RAM submit=NOT_RUN"
            kernel 'N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=11 id=11'
            for i in 0 1 2 3; do
                if ((i==2)); then
                    for j in {1..8}; do
                        serial=$((11+j))
                        kernel "N150_VCS_SAMPLE gen=73 file=99 seq=$j target=$((100+j%4)) serial=$serial id=$serial csb=8194 el=00008001 mfx=00000000 conceal=00000000 width=256 height=144"
                    done
                fi
                kernel "N150_BCS_VD0_CACHE gen=73 phase=$((i/2)) sample=$((i%2)) mocs3=00000005 l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1"
            done
            kernel 'N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=19 id=19'
            kernel 'N150_BCS_VD0_BACK gen=73 proof=1 serial=19 id=19'
            kernel 'N150_MEDIA_RETURN gen=73 profile=1024 team=20001 file=99 last=19 stop=19 returned=1'
            echo 'N150_MEDIAKIT source=private-va frames=8 ram_bytes=442368 close=OK'
        fi
        i=0
        for pts in 0 33000 67000 100000 133000 167000 200000 233000; do
            due=$((1020000+pts))
            echo "N150_PLAYER_FRAME n=$i pts_us=$pts read_us=$((due-12000)) decoded_us=$((due-10000)) move_us=$((due-9300)) due_us=$due sync_us=$((due+500)) checked_us=$((due+800)) second_us=$((due+17000)) done_us=$((due+18000)) bgr_fnv64=abcd12340000000$i"
            ((++i))
        done
        echo "N150_PLAYER_WINDOW clip=h264-ip request=$request frames=8 eof=1 release=1 closed=1 moves=16 copies=8 fills=4 batches=4 video_rgb=294912 desktop_rgb=4915200 bad_rgb=0 late=0 begin_us=1000000 end_us=1300000 scanout=UNMEASURED hardware_verdict=NONE" ;;
    --verify-private-loader)
        echo 'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved unloaded=1 decoder=NOT_RUN GPU=NOT_RUN' ;;
    --verify-window-loader)
        echo 'N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN' ;;
    '--verify-stream '*)
        id=$2 n=8 fmt=NV12 tail=51
        case $id in vp9-*|av1-*) n=9 ;; esac
        case $id in *10) fmt=P010 ;; esac
        if [[ $MODE == video_lost ]]; then echo "VIDEO $id FAIL reason=VA_pixels"; exit 2; fi
        if [[ $MODE == fake_video ]]; then echo "VIDEO $id PASS"; exit 0; fi
        if [[ $MODE == measured && ( ( $id == hevc-main* && $(<"$LAB/next") == 52 ) ||
                  ( $id == vp9-* && $(<"$LAB/next") == 54 ) ) ]]; then
            old=25 p=8 file=100
            if [[ $id == hevc-main10 ]]; then old=33 p=16 file=101; fi
            if [[ $id == vp9-8 ]]; then old=47 p=32 file=102; fi
            if [[ $id == vp9-10 ]]; then old=55 p=64 file=103; fi
            if [[ $p == 64 && $FAULT != vld_no_ready ]]; then echo 55 >"$LAB/next"; fi
            end=$((old+8))
            hcpturn "$old" "$end" "$p" "$file"
            if [[ $FAULT == hcp_stale && $p == 8 ]]; then file=99; fi
            kernel "N150_MEDIA_RETURN gen=73 profile=$p team=$$ file=$file last=$end stop=$end returned=1"
            result='BLOCKED reason=VCS_receipt_missing path=VA'
            synced=$n
            if [[ $FAULT == vp_repeat && $p == 32 ]]; then n=8 synced=8; fi
        elif [[ $MEDIA == ready && $id == $CLIP ]]; then
            result='BLOCKED reason=VCS_receipt_missing path=VA'
            synced=$n
            team=$$ file=90
            if [[ $MODE == bad_file ]]; then file=4; fi
            if [[ $MODE == bad_latency ]]; then tail=32; fi
            if [[ $MODE == wrong_pid ]]; then ((++team)); fi
            stop=8
            if [[ $MODE == reject_* || $MODE == measured || $MODE == reused_tag ]]; then stop=11; fi
            vd0 "$stop"
            kernel "N150_MEDIA_RETURN gen=73 profile=$PROFILE team=$team file=$file last=$LAST stop=$stop returned=1"
            if [[ $MODE == two_returns ]]; then
                kernel "N150_MEDIA_RETURN gen=73 profile=$PROFILE team=$team file=90 last=5 stop=8 returned=1"
            fi
        else
            result='SOFTWARE reason=VA_unavailable path=CPU'
            synced=0
        fi
        echo "VIDEO $id $result format=$fmt decoded=$n synced=$synced retired=$synced pixels=OK close=OK drops=0 repeats=$((n-8)) check_fps=89.00 cpu_pct=43.00 p95_us=40 p99_us=$tail" ;;
    *) exit 99 ;;
esac
'''


def executable(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    path.chmod(0o700)


def prepare(work):
    system = work / 'boot/system'
    data = system / 'data/n150-test'
    data.mkdir(parents=True)
    (data / 'BUILD.txt').write_text(BUILD+'\n')
    # Distinct images in each pair make a cross-mode or cross-cycle swap visible.
    ordered = b''.join(bytes([n])*65536 for n in range(4))
    (work/'ordered').write_bytes(ordered)
    (work/'blend').write_bytes(ordered[:131072])
    (work/'depth').write_bytes(ordered[131072:])
    (work / 'view').write_text(VIEW+'\n'+TIMES+'\n')
    executable(work / 'mock/finddir', '#!/bin/bash\n[[ $1 == B_SYSTEM_LOG_DIRECTORY ]] && echo "$LAB"\n')
    # Five virtual ticks before syslog_sender publishes queued records.
    executable(work / 'mock/sleep', r"""#!/bin/bash
if [[ -f $LAB/wake ]]; then
    n=$(<"$LAB/wake")
    if ((n>1)); then echo "$((n-1))" >"$LAB/wake"
    else
        cat "$LAB/pending" >>"$LAB/syslog"
        rm "$LAB/pending" "$LAB/wake"
    fi
fi
""")
    for name in ('bin/n150_desktop_run', 'data/n150-va/iris-client',
                 'data/n150-va/n150-va-direct', 'data/n150-direct/N150Player'):
        executable(system / name, MODEL)

    def relocate(path):
        return path.read_text().replace('/boot/', str(work)+'/boot/')

    # Shorten polling only for the fixture. The worker and parent remain
    # different real processes, so suite_pid must come from the right one.
    (data / 'run.sh').write_text(relocate(VIDEO).replace('/bin/sleep 1', '/bin/sleep 0.01'))
    (work / 'live.sh').write_text(relocate(APP / 'N150-Run.sh').replace('/bin/sleep 1', '/bin/sleep 0.01').replace(
        'export PATH=', 'export PATH='+str(work)+'/mock:'))
    # Drive the actual A/V recorder with a simulated worker and audio clock.
    for name in ("Controller EventQueue FilePlaylistItem VideoView Application Bitmap MediaRoster "
                 "Screen TimeSource Window OS Referenceable").split():
        (work/(name+".h")).touch()
    sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-DN150_TEST_VLD_MINUTE", "-DN150_SUITE_AV_MODEL", "-I"+str(work),
            "-I"+str(ROOT/"integration"), Path(__file__).with_name("av-session.cpp"),
            "-o", work/"avsuite"], check=True)
    sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-I"+str(work), "-I"+str(ROOT/"integration"), Path(__file__).with_name("av-session.cpp"),
            "-o", work/"avcpu"], check=True)
    for src, binary in ((relocate(APP / 'N150SuiteReport.cpp'), data / 'n150_suite_report'),
                        (SAMPLES, work / 'samples')):
        sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                '-fno-exceptions', '-fno-rtti', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                '-I'+str(APP), '-x', 'c++', '-', '-o', binary], input=src, text=True, check=True)


# clip, kernel profile, published reference mask, nextMedia count, accepted
MEDIA = {
    'media': ('hevc-main10', 16, 16, 8, True),
    'delayed_va': ('hevc-main10', 16, 16, 8, True),
    'bad_file': ('hevc-main10', 16, 16, 8, False),
    'bad_latency': ('hevc-main10', 16, 16, 8, False),
    'wrong_pid': ('hevc-main10', 16, 16, 8, False),
    'wrong_mask': ('hevc-main10', 16, 8, 8, False),
    'two_returns': ('hevc-main10', 16, 16, 8, False),
    'hcp_last': ('hevc-main', 8, 24, 0, False),
    'avc_ok': ('h264-ip', 1024, 1536, 0, True),
    'avc_last': ('h264-ip', 1024, 1536, 8, False),
    'avc_incomplete': ('h264-ip', 1024, 1024, 0, False),
    'vp9_ok': ('vp9-10', 64, 96, 8, True),
    'av1_unqualified': ('av1-8', 128, 128, 8, False),
}


def run(work, mode):
    desk = work / 'boot/home/Desktop'
    if desk.exists():
        shutil.rmtree(desk)
    desk.mkdir(parents=True)
    for name in ('commands', 'next', 'first', 'syslog.1', 'pending', 'wake', 'window', 'skipped'):
        (work / name).unlink(missing_ok=True)
    tag = f'candidate_telemetry=15 build={BUILD} sid={SID}\ncandidate_session_v1={SID}\n'
    probe = PROBE+'\n'
    if mode == 'wrong_stride':
        probe = probe.replace('stride=4800', 'stride=7680')
    early = 'capture_stage=early\nn150_report_exit=0\n'+probe+tag+'candidate_early=NOT_RUN\n'
    final = (probe+tag+'candidate_execution=NOT_RUN\n'+f'candidate_m2_v3=NOT_RUN build={BUILD}\n'
             +f'desktop_profile_v1=active build={BUILD} sid={SID}\n'
             +'capture_stage=final early=recorded session=v1\nn150_report_exit=0\n'
             +'candidate_report_exit=0\ncapture=complete\n')
    route = ('format=renku_desktop_1\n'+tag+''.join(f'route={s} status=0\n' for s in STAGES)
             +'route_capture=complete\nroute_context=end\n')
    if mode == 'bad_sid':
        early = early.replace(SID, SID[::-1])
    if mode == 'bad_ledger':
        final = final.replace('candidate_report_exit=0', 'candidate_report_exit=1')
    # Current Live has no post-click activation receipt. Keep the historical
    # boot parser fail-closed for a passive or partial start; do not generate
    # fake activation records to make the workload reachable. When the real
    # lifecycle arrives, add its separate positive start/bind/return fixture.
    if mode == 'passive_no_activation':
        route = route.replace('route=desktop_start status=0\nroute=desktop_bind status=0\n', '')
        final = final.replace('desktop_profile_v1=active', 'desktop_profile_v1=passive')
    if mode == 'passive_start_only':
        route = route.replace('route=desktop_bind status=0\n', '')
    if mode == 'passive_bind_refused':
        route = route.replace('route=desktop_bind status=0', 'route=desktop_bind status=1')
    if mode == 'passive_stale_route':
        route = route.replace(SID, SID[::-1])
    if mode == 'passive_stale_build':
        route = route.replace(BUILD, BUILD[::-1])
    if mode == 'passive_replayed_bind':
        route = route.replace('route=desktop_bind status=0\n', 'route=desktop_bind status=0\n'*2)
    for key, text in [('EARLY', early), ('RUN002', final), ('ROUTE', route)]:
        (desk / f'RENKU-N150-{key}.txt').write_text(text)
    media = 'ready' if mode in MEDIA else 'absent'
    clip, profile, mask, last, _ = MEDIA.get(mode, ('', 0, 0, 0, False))
    iris = 'ready' if mode in ('iris', 'missing_gl', 'stale_gl', 'lost_gl', 'bad_xor', 'bad_loader', 'missing_stats') else 'absent'
    stages = STAGES[:-2] if mode == 'passive_no_activation' else STAGES
    rows = [f'n150_sid={SID} n150_route stage={s} status=0 end' for s in stages]
    rows.insert(4, f'N150_IRIS authority={iris} delegated=0')
    rows.insert(5, f'N150_MEDIA authority=ready reference_profiles={mask} delegated=0' if media == 'ready'
                else 'N150_MEDIA authority=absent delegated=0 profiles=0')
    if mode != 'between_layers':  # older archive without the added census
        bar0 = 5 if mode == 'bad_pci' else 4
        rows.insert(6, 'N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 '
                    f'class=196608 bar0_flags={bar0} bar2_flags=12')
    if mode == 'late_service':
        rows.append(rows.pop(5))
    if mode == 'double_service':
        rows.append(rows[4])
    if mode == 'drop':
        rows.append('<DROP>')
    if mode == 'split':
        # The x86_64 kernel splits a raw stream at 8192-sizeof(syslog_message).
        # The second daemon header lands inside the first session ID.
        raw = 'x'*(8136-22)+'\n'+'\n'.join(rows)+'\n'
        text = ''.join('KERN: '+line for chunk in (raw[:8136], raw[8136:])
                       for line in chunk.splitlines(keepends=True))
    else:
        text = ''.join(f'KERN: {row}\n' for row in rows)
    (work / 'syslog').write_text(text)
    if (mode.startswith(('reject_', 'pbo_', 'vld_')) or mode in ('hcp_cabac', 'hcp_stale', 'slow_return', 'vp_repeat', 'vp_error', 'vp_refuse')) or mode in ('measured', 'reused_tag', 'iris_missing_return', 'iris_job_drift', 'wrong_seq', 'repeat_bind', 'unmeasured'):
        iris, media, clip, profile, last = 'ready', 'ready', 'h264-ip', 1024, 11
    env = dict(LAB=str(work), N150_WINDOW_OUTPUT='7', MODE='measured' if mode.startswith(('pbo_', 'vld_')) or mode in ('hcp_cabac', 'hcp_stale', 'slow_return', 'vp_repeat', 'vp_error', 'vp_refuse') else mode, FAULT=mode,
               IRIS=iris, MEDIA=media, CLIP=clip,
               PROFILE=str(profile), LAST=str(last), PATH='/bin:/usr/bin')

    def launch(expected):
        p = sp.run(['/bin/bash', work / 'live.sh'], cwd=work, stdout=sp.PIPE, stderr=sp.PIPE,
                   text=True, timeout=15, env=env)
        assert p.returncode == expected and not p.stderr, (mode, p)

    launch(0)
    archive = desk / 'N150-Results.zip'
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None and not any('rgba' in name for name in z.namelist())
        private = desk/'N150-Results/.iris-rgba'
        if mode == 'pbo_stale':
            assert private.read_bytes() == b'stale\n'
        else:
            assert not private.exists()
        if mode in ('measured', 'slow_return', 'reject_trace'):
            assert {'blend.log', 'depth.log', 'present.log'} <= set(z.namelist())
            assert b'blend=59,60 depth=61,62 bytes=131072/131072' in z.read('protocol.txt')
        assert z.read('BUILD.txt').decode() == BUILD+'\n'
        summary = z.read('SUMMARY.txt').decode().splitlines()
        assert z.read('protocol.txt') and 'kernel.log' in z.namelist()
        records = z.read('RESULTS.tsv').decode().splitlines()
        assert len(records) == len(summary), (mode, records, summary)
        labels = set()
        for row in records[1:]:
            source, label, layer, backend, state, link, why = row.split('\t')
            assert source == BUILD and label not in labels and layer and why and link in z.namelist()
            assert state in ('CPU', 'PASS', 'NOT_RUN', 'BLOCKED', 'FAIL')
            assert (backend == 'CPU') == (state == 'CPU')
            labels.add(label)
        assert {'CPU', '2D', 'Window', 'Layers', 'GL compute', 'GL depth', 'GL window', 'RCS0', 'VCS0 IP', 'Mixed', 'av1-10'} <= labels
        metrics = z.read('metrics.txt').decode() if 'metrics.txt' in z.namelist() else ''
    data = archive.read_bytes()
    calls = (work / 'commands').read_text()
    launch(73)
    assert archive.read_bytes() == data and (work / 'commands').read_text() == calls
    return [' '.join(line.split()) for line in summary], calls, metrics


def verify_result_index(work):
    # Use the actual Bash function alone, without boot/device commands.
    script = (APP / 'N150-Run.sh').read_text()
    body = script[script.index('result_index() {'):script.index('result_index <SUMMARY.txt >RESULTS.tsv')]
    (work / 'protocol.txt').write_text('fixture only\n')
    header = f'N150 {BUILD[:10]}  |  scanout timing unmeasured\n'
    def index(rows):
        (work / 'SUMMARY.txt').write_text(header + rows)
        return sp.run(['/bin/bash', '-c', f'build={BUILD}\n'+body+'\nresult_index <SUMMARY.txt'],
                      cwd=work, text=True, capture_output=True, check=False)
    p = index('2D    FAIL  failure detail PASS  not a verdict\n'
              'CPU   SOFTWARE  480 steps\n'
              'Release NOT TESTED  failed earlier BLOCKED  detail\n'
              'GL draw PASS  matching pixels\n')
    assert p.returncode == 0 and not p.stderr, p
    rows = [r.split('\t') for r in p.stdout.splitlines()[1:]]
    assert [(r[1], r[3], r[4]) for r in rows] == [
        ('2D', 'UNKNOWN', 'FAIL'), ('CPU', 'CPU', 'CPU'),
        ('Release', 'NONE', 'NOT_RUN'), ('GL draw', 'Iris_RCS0', 'PASS')], rows
    assert rows[0][6]=='failure detail PASS  not a verdict' and rows[2][6]=='failed earlier BLOCKED  detail'
    for invalid in ('2D INVALID  detail PASS  later\n', '2D FAIL  \n', ' 2D PASS  detail\n',
                    '2D FAIL PASS  detail\n', '2D PASS  ok\n2D FAIL  again\n', '2D PASS  missing LF'):
        assert index(invalid).returncode != 0, invalid
    print('PASS result index first verdict, padded labels, detail tokens and malformed prefix refusals GPU=NOT_RUN')


def verify(work):
    verify_result_index(work)
    prepare(work)
    cases = ('vld_cold_main', 'vld_cold_vp9', 'vld_first_hevc', 'vld_first_vp9', 'vld_bad_second', 'vld_bad_file',
             'vld_complete', 'vld_partial', 'vld_cpu', 'vld_no_ready', 'vld_no_back', 'vld_missing', 'vld_err',
             'vld_team', 'vld_stale', 'vld_stop', 'vld_wrap', 'reject_shared3', 'reject_shared4', 'reject_shared5', 'reject_shared_bad', 'reject_shared_missing',
             'pbo_short', 'pbo_double', 'pbo_repeat', 'pbo_swap', 'pbo_corrupt', 'pbo_stale',
             'pbo_closed', 'pbo_no_return', 'pbo_owner', 'pbo_refused', 'pbo_noblend', 'pbo_extra', 'pbo_owner_lost',
             'normal', 'av_fault', 'finish_wrong', 'finish_failed', 'finish_lost', 'finish_stale', 'iris', 'measured', 'hcp_cabac', 'hcp_stale', 'slow_return', 'vp_repeat', 'vp_error', 'vp_refuse', 'reject_safe', 'reject_slow', 'reject_objects', 'reject_slot', 'reject_stage', 'reject_trace', 'reject_unaligned', 'reject_setup', 'reject_setup_open', 'reject_open', 'reject_wrong', 'reject_stale', 'reject_lost', 'reject_bind', 'reused_tag', 'iris_missing_return', 'iris_job_drift', 'wrong_seq', 'repeat_bind', 'unmeasured', *MEDIA, 'video_lost', 'fake_video', 'bad_sid',
             'drop', 'wrong_screen', 'no_bcs', 'change_owner', 'stale_bcs', 'lost_server',
             'lost_peer', 'no_resume', 'twice', 'missing_gl', 'wrong_digest', 'wrong_route',
             'bad_ledger', 'passive_no_activation', 'passive_start_only', 'passive_bind_refused',
             'passive_stale_route', 'passive_stale_build', 'passive_replayed_bind',
             'stale_gl', 'lost_gl', 'between_layers', 'early_layers',
             'future_layers', 'foreign_layers', 'rotate_lost', 'rotated', 'late_service',
             'double_service', 'bad_clock', 'wide_clock', 'missing_clock', 'bad_xor',
             'only_view', 'no_fresh_fill', 'single_layers', 'carry_layers', 'angle_layers',
             'stale_layers', 'late_layers', 'missing_clock_layers', 'zero_window', 'missing_window',
             'same_window', 'partial_window', 'wrong_window', 'owner_window', 'seq_window',
             'buffer_layers', 'failed_layers', 'bad_loader', 'missing_stats', 'wrong_stride',
             'bad_topo', 'bad_pci', 'stale_vd0', 'missing_cache', 'legacy_vd0', 'cold', 'cold_el',
             'split', 'delayed', 'gui_retry', 'no_gui', 'lost_stream', 'lost_binding', 'no_peer')
    errors = []

    for mode in cases:
        rows, calls, metrics = run(work, mode)

        def require(condition, why):
            if not condition:
                errors.append(f'{mode}: {why}')

        def has(prefix):
            return sum(row.startswith(prefix+' ') for row in rows) == 1

        def no_calls(*choices):
            for choice in choices:
                require(choice not in calls, f'unexpected command {choice}')

        cold_start = mode in ('vld_cold_main', 'vld_cold_vp9')
        if not has('VP9 Profile2 PASS') and not cold_start:
            no_calls('--capture-av60-vld')
            require(has('AVC60 NOT TESTED'), 'VLD without predecessor')
        elif mode != 'vld_no_ready':
            require(calls.count('--capture-av60-vld') == 1, 'missing or repeated minute')
        if cold_start:
            main = mode == 'vld_cold_main'
            require(has('HCP Main BLOCKED' if main else 'VP9 Profile0 BLOCKED'), 'skip was upgraded')
            require(calls.count('--qualify-') == (3 if main else 5), 'retry after skip')
            require(has(f'AVC60 BLOCKED phase=complete frames=3780 STOP={3799 if main else 3821}') and
                    has('Release PASS'), 'cold refusal lost AVC')
        elif mode.startswith('vld_first_'):
            require(has('Release PASS') and calls.count('--qualify-') == (4 if mode.endswith('hevc') else 6),
                    'attempt after partial qualification')
        elif mode in ('vld_bad_second', 'vld_bad_file'):
            require(has('Release NOT TESTED'), 'ambiguous refusal')
            no_calls('--finish-session')
        elif mode in ('vld_complete', 'vld_partial'):
            phase = 'complete' if mode == 'vld_complete' else 'incomplete'
            require(has(f'AVC60 BLOCKED phase={phase} frames=3780 STOP=3843') and has('Release PASS'),
                    'missing minute trace')
            require(calls.index('--capture-av60-vld') < calls.index('--finish-session') < calls.index('--suite-av'),
                    'unsafe capture order')
            if mode == 'vld_complete':
                require(has('Audio24 SOFTWARE') and calls.count('--suite-av24') == 1,
                        'missing genuine-rate CPU reference')
        elif mode.startswith('vld_'):
            require(has('AVC60 FAIL') and has('Release NOT TESTED'), 'unverified return, rows='+repr(rows))
            no_calls('--finish-session', '--suite-av')
            if mode == 'vld_no_ready':
                no_calls('--capture-av60-vld')
        elif mode in ('normal', 'rotated', 'split', 'delayed', 'gui_retry'):
            require(calls.count('--check-view') == (4 if mode == 'gui_retry' else 3), 'wrong GUI attempts')
            require(calls.count('--qualify-') == 2, 'peer retry')
            for field in ('CPU SOFTWARE', '2D PASS', 'Layers PASS', 'Window PASS', 'RCS0 PASS', 'VCS0 IP PASS',
                          'EGL reference SOFTWARE', 'GL compute BLOCKED', 'GL draw BLOCKED',
                          'GL texture BLOCKED', 'av1-10 SOFTWARE'):
                require(has(field), 'missing '+field)
            for route in ('cpu_bitmap', 'view'):
                require(f'N150_STATS route={route} count=480 ' in metrics, 'missing '+route)
            require(metrics.count(' moves=480 bad_rgb=0 ') == 2, 'missing real benchmark output')
            require(calls.count('--verify-stream ') == 7, 'missing video runs')
            require(has('Release PASS'), 'missing terminal evidence')
        elif mode in ('pbo_owner', 'pbo_no_return'):
            require(has('GL depth FAIL') and has('GL window NOT TESTED'), 'missing owner or transport failure')
            no_calls('--present-gl', '--verify-stream')
        elif mode == 'pbo_closed':
            require(has('GL depth FAIL') and has('GL window FAIL') and has('Release PASS'),
                    'transport failure hidden or confirmed return discarded')
            require(calls.count('--verify-stream ') >= 7, 'transport failure blocked video')
            no_calls('--present-gl')
        elif mode == 'pbo_noblend':
            require(has('GL blend BLOCKED') and has('GL depth PASS') and has('GL window BLOCKED')
                    and has('Release PASS'), 'refused blend misattributed to depth')
            require(calls.count('--verify-stream ') >= 7, 'refusal blocked media')
            no_calls('--present-gl')
        elif mode == 'pbo_refused':
            require(has('GL depth BLOCKED') and has('GL window BLOCKED') and has('Release PASS'),
                    'clean depth refusal lost')
            require(calls.count('--verify-stream ') >= 7, 'refusal blocked media')
            no_calls('--present-gl')
        elif mode == 'pbo_owner_lost':
            require(has('GL window FAIL'), 'lost desktop owner')
            no_calls('--verify-stream')
        elif mode.startswith('pbo_'):
            require(has('GL window FAIL') and has('Release PASS'), 'accepted invalid input or lost owner')
            if mode in ('pbo_short', 'pbo_double', 'pbo_stale'):
                no_calls('--present-gl')
            else:
                require(calls.count('--present-gl') == 1, 'expected exactly one transfer')
        elif mode == 'av_fault':
            require(has('Release PASS') and has('Audio30 FAIL') and has('Audio60 NOT TESTED'), 'audio retention')
            no_calls('--suite-av60')
        elif mode.startswith('finish_'):
            require(has('Release FAIL'), 'accepted unconfirmed release')
        elif mode in ('reject_shared3','reject_shared4','reject_shared5'):
            require(has('GL draw BLOCKED Iris command rejected,') and has('GL texture BLOCKED Iris command rejected,')
                    and has('GL window PASS') and calls.count('--verify-stream ') == 7, 'shared refusal')
        elif mode == 'reject_setup':
            require(has('GL draw BLOCKED') and calls.count('--verify-stream ') == 7,
                    'a closed idle file stopped independent clients')
        elif mode in ('reject_safe', 'reject_slow', 'reject_objects', 'reject_slot', 'reject_stage', 'reject_trace'):
            require(has('GL draw BLOCKED Iris command rejected,'), 'lost pre-submit refusal')
            require(has('GL texture PASS') and calls.count('--verify-stream ') == 7,
                    'independent clients did not run')
        elif mode.startswith('reject_'):
            require(has('GL draw FAIL'), 'unsafe cleanup')
            no_calls('--texture-iris', '--verify-stream')
        elif mode in ('iris_missing_return', 'iris_job_drift'):
            require(has('GL compute FAIL'), 'kernel receipts incomplete')
            no_calls('--require-iris', '--texture-iris', '--verify-stream')
        elif mode in ('measured', 'slow_return', 'reused_tag'):
            for field in ('RCS0 PASS', 'VCS0 IP PASS', 'GL compute PASS', 'GL draw PASS', 'GL texture PASS', 'GL triangle PASS', 'GL blend PASS', 'GL depth PASS', 'GL window PASS', 'Audio BLOCKED', 'Audio24 BLOCKED', 'Audio30 BLOCKED', 'Audio60 BLOCKED'):
                require(has(field), 'missing '+field)
            require(has('h264-ip PASS') == (mode != 'reused_tag'), 'bad serial handoff')
            require(calls.count('--qualify-') == (6 if mode != 'reused_tag' else 2), 'repeated qualification')
            if mode != 'reused_tag':
                require(has('HCP Main PASS') and has('HCP Main10 PASS') and has('Release PASS'), 'HCP chain')
                require(has('AVC60 BLOCKED phase=output frames=0 STOP=63'), 'silent route misreported')
                require(has('VP9 Profile0 PASS') and has('VP9 Profile2 PASS'), 'VP9 chain')
                require(calls.count('--verify-stream ') == 11, 'missing HCP repeats')
        elif mode in ('vp_repeat', 'vp_error', 'vp_refuse'):
            require(has('HCP Main10 PASS') and has('VP9 Profile2 NOT TESTED'), 'codec isolation')
            require(has('VP9 Profile0 BLOCKED' if mode == 'vp_refuse' else 'VP9 Profile0 FAIL'), 'VP9 false PASS')
            require(calls.count('--verify-stream ') == (10 if mode == 'vp_repeat' else 9), 'VP9 retry')
            if mode == 'vp_refuse':
                require(has('Release PASS'), 'lost clean VP9 refusal')
        elif mode in ('hcp_cabac', 'hcp_stale'):
            require(has('HCP Main FAIL') and has('HCP Main10 NOT TESTED'), 'accepted HCP error')
            require(calls.count('--verify-stream ') == (7 if mode == 'hcp_cabac' else 8), 'retried after failure')
        elif mode in ('wrong_seq', 'repeat_bind', 'unmeasured'):
            no_calls('--compute-iris', '--require-iris', '--texture-iris', '--verify-stream')
        elif mode in ('cold', 'cold_el'):
            require(has('RCS0 BLOCKED '+('legacy' if mode=='cold' else 'cold_el')), 'lost RCS skip')
            require(has('VCS0 IP BLOCKED legacy' if mode=='cold' else 'VCS0 IP PASS'), 'lost VD0 result')
            require(calls.count('--verify-stream ') == 7, 'cold peer prevented remaining clips')
        elif mode in ('only_view', 'no_fresh_fill'):
            require(has('2D BLOCKED') and not has('2D PASS'), 'old work accepted as window receipt')
            require(has('RCS0 PASS') and has('VCS0 IP PASS'), 'sparse observations blocked independent peers')
        elif mode.endswith('_window'):
            require(has('2D PASS') and has('Layers PASS'), 'lost valid BCS counters')
            require(has('Window BLOCKED') and not has('Window PASS'), 'unverified window operation')
        elif mode.endswith('_layers'):
            require(has('2D PASS'), 'lost valid 2D receipts')
            require(has('Layers PASS') == (mode == 'between_layers'), 'wrong layer attribution')
        elif mode == 'iris':
            require(has('RCS0 BLOCKED'), 'RCS0 reservation ignored')
            no_calls('--qualify-rcs')
            for stage in ('compute', 'draw', 'texture'):
                require(has('GL '+stage+' PASS'), 'missing GL '+stage)
            require('IRIS_TEXTURE_METRICS frames=32' in metrics, 'lost texture stats')
        elif mode in ('av1_unqualified', 'avc_incomplete', 'late_service', 'double_service'):
            require(not any(' PASS ' in row for row in rows), 'invalid service accepted')
            no_calls('--cpu', '--server', '--check-view', '--qualify-', '--compute-iris', '--verify-stream')
        elif mode.endswith('_clock') or mode == 'bad_topo':
            require(has('RCS0 BLOCKED') and has('VCS0 IP PASS'), 'clock or return misclassified')
        elif mode == 'bad_loader':
            require(has('GL compute BLOCKED'), 'missing loader receipt accepted')
            no_calls('--compute-iris', '--require-iris', '--texture-iris')
        elif mode == 'missing_stats':
            require(has('GL texture FAIL'), 'missing texture stats accepted')
            no_calls('--verify-stream')
        elif mode == 'bad_xor':
            require(has('GL compute FAIL'), 'stale SSBO accepted')
            no_calls('--require-iris', '--texture-iris', '--verify-stream')
        elif mode in MEDIA:
            no_calls('--qualify-vcs-ip')
            require(has('VCS0 IP BLOCKED'), 'VD0 reservation ignored')
            clip, _, _, _, accepted = MEDIA[mode]
            require(has(clip + (' PASS' if accepted else ' BLOCKED')), 'wrong video receipt attribution')
        elif mode in ('video_lost', 'fake_video'):
            require(has('h264-ip FAIL') and has('hevc-main NOT TESTED'), 'unsafe video status')
            require(calls.count('--verify-stream ') == 1, 'submitted another clip')
        elif mode in ('stale_vd0', 'missing_cache', 'legacy_vd0'):
            require(has('VCS0 IP BLOCKED'), 'VD0 evidence incomplete')
            no_calls('--compute-iris', '--verify-stream')
        elif mode == 'no_gui':
            require(calls.count('--check-view') == 4 and '2D BLOCKED GUI_unavailable' in rows, 'GUI wait is not bounded')
            no_calls('--server', '--qualify-', '--compute-iris', '--verify-stream')
        elif mode in ('lost_peer', 'no_resume', 'no_peer'):
            if mode != 'no_resume':
                require(calls.count('--check-view') == 1, 'redraw before a known peer return')
            require(not has('RCS0 PASS'), 'RCS0 passed despite missing return')
            no_calls('--qualify-vcs-ip', '--compute-iris', '--require-iris', '--texture-iris', '--verify-stream')
        elif mode == 'twice':
            require(not has('RCS0 PASS'), 'duplicate kernel proof accepted')
        elif mode in ('stale_gl', 'missing_gl'):
            require(not has('GL draw PASS'), 'invalid draw counters accepted')
            no_calls('--texture-iris', '--verify-stream')
        elif mode == 'lost_gl':
            no_calls('--require-iris', '--texture-iris', '--verify-stream')
        else:
            require(not any(' PASS ' in row for row in rows), 'false hardware PASS')
            no_calls('--qualify-', '--compute-iris', '--require-iris', '--texture-iris', '--verify-stream')
            if mode in ('bad_sid', 'bad_ledger', 'drop', 'wrong_stride', 'bad_pci'):
                no_calls('--cpu', '--server', '--check-view')
            if mode.startswith('passive_'):
                require(has('2D BLOCKED') and has('Release NOT TESTED'), 'passive refusal misreported')
                require('2D BLOCKED boot_ledger_incomplete' in rows, 'unexpected first refusal')
                no_calls('--cpu', '--server', '--check-view', '--finish-session')

    if errors:
        raise AssertionError('\n'.join(errors))
    print(f'PASS system suite scenarios={len(cases)} archive_crc=OK repeat=73 HOST_FIXTURE=1 GPU=NOT_RUN')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(tmp).resolve())
