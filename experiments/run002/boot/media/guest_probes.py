#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Append checks only to the second, disposable QEMU guest.img. Never mount it."""
import argparse
from contextlib import contextmanager
import mmap
import os
from pathlib import Path
import re
import runpy
import stat
import struct
import subprocess
import tempfile

import private_va as va
import probes
import private_mesa as mesa
from anyboot_hpkg import BFS, require, sha

BOOT = 'home/config/settings/boot/UserBootscript'
REPORT = 'RENKU-N150-PROBES.txt'
PRIMARY = 'RENKU-N150-RUN002.txt'
BASE = '/boot/system/' + va.BASE
DRIVER = '/boot/system/' + va.ADDON
SURFACE = ('CPU RCS readback, dual rotation and nested producer checks passed',
           'N150_SURFACE_CONTROLS=0',
           'PASS CPU only: synthetic RCS images, NV12/P010 queue, producer fence, '
           'BT.601/709 color, tiled copy, 90/270 damage')
AREA = ('PASS N150 area IPC teams=2 generations=2 frames=6 NV12=3 P010=3 '
        'storage=1920x1088 crop=1912x1080 GPU=NOT_RUN',)
IRIS = ('UNSUPPORTED stage=egl-load',)
LINK = ('n150_va_stage_bitmap_v1 ' + BASE + va.WORKER,
        'vaGetDisplayRenkuN150 ' + BASE + va.VA,
        'avcodec_is_open ' + BASE + va.CODEC,
        'av_rescale ' + BASE + va.UTIL,
        '__vaDriverInit_1_22 ' + DRIVER,
        'N150_VA_LINK=PASS GPU=NOT_RUN')
CHECKS = ((probes.SURFACE, (), 0, SURFACE), (probes.AREA, (), 0, AREA),
          (va.LINK, (), 0, LINK), (probes.IRIS, ('--require-iris',), 77, IRIS))


PLAYER = '/boot/system/data/n150-direct/N150Player'
DIRECT = (
    ('N150Player', ('--verify-private-loader',), 0,
     ('N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved '
      'unloaded=1 decoder=NOT_RUN GPU=NOT_RUN',)),
    ('n150-va-direct', ('--verify-window-loader',), 0,
     ('N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private '
      'context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN',)),
)
# The last process in the disposable guest decodes with no device, using
# only the seven packaged clips and their independently prepared references.
CORPUS = ('n150-va-direct', ('--verify-cpu-corpus',), 0, tuple(
    f'N150_CPU_CLIP {name} format={fmt} frames={8+repeat} repeats={repeat} pixels=OK pts=OK GPU=NOT_RUN'
    for name, fmt, repeat in (
        ('h264-ip', 'NV12', 0), ('hevc-main', 'NV12', 0), ('hevc-main10', 'P010', 0),
        ('vp9-8', 'NV12', 1), ('vp9-10', 'P010', 1), ('av1-8', 'NV12', 1), ('av1-10', 'P010', 1))))
VIEW = ('n150_desktop_run', ('--check-view',), 0,
        ('TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 '
         'bad_rgb=0 bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED',))
# RenkuOS 1bc93cc8 src/kits/app/Application.cpp:420 writes this to stdout
# before returning B_NO_INIT, even with an explicit status argument.
NO_REGISTRAR = 'FATAL: be_roster is not valid. Is the registrar running?'


# Software-only controls, staged on the disposable corpus copy only.
COLD_GL = (
    (probes.IRIS, ('--depth-software',), 0,
     ('PASS adapter=softpipe cycles=2 contexts=2 views=32 draws=2 exact_pixels=32768 '
      'depth=24 stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN',)),
    (probes.IRIS, ('--triangle-software',), 0,
     ('PASS adapter=softpipe cycles=2 contexts=2 triangles=2 exact_pixels=2048 '
      'stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN',)),
    (probes.IRIS, ('--blend-software',), 0,
     ('PASS adapter=softpipe cycles=2 contexts=2 blends=2 exact_pixels=32768 '
      'turns=1,3 stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN',)),
)


def checks(native_mesa, desktop=False, corpus=False):
    require(not corpus or (desktop and native_mesa), 'corpus requires desktop and private Mesa')
    if desktop:
        return (checks(native_mesa) + (COLD_GL if corpus else ()) + (VIEW,)
                + (DIRECT if native_mesa else ()) + ((CORPUS,) if corpus else ()))
    if not native_mesa:
        return CHECKS
    linked = ('N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN',)
    # Force the private CPU renderer inside the client. A foreign VGA
    # guest must never attempt an Iris submission or infer RCS progress.
    software = ('PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 '
                'resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN',)
    images = ('PASS adapter=softpipe cycles=2 independent_contexts=4 images=8 '
              'formats=R8UI,RG8UI,R16UI,RG16UI exact_bytes=6534 updates=4 after_destroy=8 '
              'rejected=24 cpu_upload=1 cpu_readback=1 rcs_receipts=NOT_RUN scanout=NOT_RUN',)
    return CHECKS[:-1] + ((probes.IRIS, ('--verify-loader',), 0, linked),
                          (probes.IRIS, ('--software',), 0, software),
                          (probes.IRIS, ('--check-texture-images',), 0, images))


def build_tag(candidate):
    require(re.fullmatch('[0-9a-f]{40}', candidate) and candidate != '0'*40, 'invalid build')
    return 'build=' + candidate


def block(candidate, native_mesa=False, desktop=False, corpus=False):
    # The original capture is asynchronous. Wait for its atomic publication,
    # never start a second capture. The VM also has an independent host timeout.
    tag = build_tag(candidate)
    commands = []
    for row in checks(native_mesa, desktop, corpus):
        name, args, _, _ = row
        command = 'run_check ' + ' '.join((name,) + args)
        if row in DIRECT or row == CORPUS:
            # Require successful BView registration and then the player.
            # Neither loader retries or starts the playback path.
            command = 'if [ "$rc" = 0 ]; then '+command+'; fi'
        commands.append('\t'+command)
    commands = '\n'.join(commands)
    # The desktop client is in the system package, outside the private
    # media directory. Only its explicit pre-draw "not ready" exit (75)
    # can be retried. All attempts share the same child timeout budget.
    select = retry = result = ''
    if desktop:
        select = 'if [ "$name" = n150_desktop_run ]; then program=/boot/system/bin/n150_desktop_run; fi'
        if native_mesa:
            select += '\n\t\tif [ "$name" = N150Player ]; then program='+PLAYER+'; fi'
        retry = r'''if [ "$name" = n150_desktop_run ] && [ "$rc" = 75 ] \
				&& [ "$tries" -lt 12 ] && [ "$ticks" -lt 60 ]; then
				printf 'view_retry=%u rc=%u\n' "$tries" "$rc" || exit 1
				/bin/sleep 1 || exit 1
				ticks=$((ticks+1))
				continue
			fi'''
        result = r'''if [ "$name" = n150_desktop_run ]; then
			printf 'view_attempts=%u wait_ticks=%u\n' "$tries" "$ticks" || exit 1
		fi'''
    text = r"""
# TL17 disposable QEMU checks only
(
	umask 077
	export LC_ALL=C
	set -C
	desktop=/boot/home/Desktop
	capture=$desktop/@PRIMARY@
	results=$desktop/@REPORT@
	checks=@BASE@
	count=0
	while [ ! -f "$capture" ]; do
		if [ "$count" -ge 120 ]; then
			printf '%s\n' '@TAG@' 'timeout=capture' >"$results"
			/bin/sync
			exit 1
		fi
		/bin/sleep 1 || exit 1
		count=$((count+1))
	done
	# A build stamp and trailer alone do not rule out a partial capture
	# or a contradictory submission. Check the v5 record order and idle
	# state before launching any process. The host still verifies every
	# field of the original report after reading it back from BFS.
	# The pinned /bin/sh is bash. Its ordinary read discards NUL.
	# In the C locale this extra pass counts bytes, not characters.
	if [ -n "${BASH_VERSION:-}" ] && IFS= read -r -d '' -n 16385 raw <"$capture"; then
		exit 1
	fi
	row=0
	while IFS= read -r line; do
		row=$((row+1))
		case "$row:$line" in
			'1:RENKU-N150 RUN002 read-only report v5') ;;
			'2:efi_boot_inventory=valid ''records='*' bytes='*' authority=none')
				# Keep the raw wake-up marker split above. Both inventory
				# fields must satisfy the host's [1-9][0-9]* grammar.
				fields=${line#*records=}
				nrecords=${fields%% bytes=*}
				nbytes=${fields#* bytes=}
				nbytes=${nbytes% authority=none}
				for value in "$nrecords" "$nbytes"; do
					case "$value" in ''|0*|*[!0-9]*) exit 1 ;; esac
				done
				;;
			'3:pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 revision=0') ;;
			'4:dmar=unknown source=ACPICA stage=not_run status=0') ;;
			'5:DRHD=unknown RMRR=unknown address_bits=unknown') ;;
			'6:firmware_scope_0000_00_02_0=unknown source=DMAR (not an OS attachment)') ;;
			'7:vtd_snapshot=unknown identity_dma_candidate=unknown') ;;
			'8:boot_layout=unknown boot_area=unknown stride=0 active_scanout=unknown') ;;
			'9:protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown') ;;
			'10:ggtt_scanout_sample=not_run table_kib=0 pages=0 runs=0 (not ownership)') ;;
			'11:native_pin_selftest=1 display_owner_module=1 display_owner_state=0 (no GPU DMA)') ;;
			'12:probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=2') ;;
			'13:candidate_m2_v3=NOT_RUN @TAG@') ;;
			'14:platform_v1=valid version=1 modules=7f live_usb=1 phase=none engine_mask=00 failed_engine=0 parked=0 domain_restored=0 picture=not_checked cap=0000000000000000 ecap=0000000000000000 prior_aw=unknown selected_aw=unknown format_known=0') ;;
			'15:platform_v2=valid version=2 size=112 reserved=0/0 v1_modules=7f v1_live_usb=1 v1_phase=none v1_engine_mask=00 v1_failed_engine=0 v1_parked=0 v1_domain_restored=0 v1_picture=not_checked v1_cap=0000000000000000 v1_ecap=0000000000000000 v1_prior_aw=unknown v1_selected_aw=unknown v1_format_known=0 first_failure=NONE failure_stage=none native_status=0 cleanup_status=NOT_REPORTED cleanup_native_status=-2147483648 dma_transition=NOT_STARTED gpu_submission=NONE verification=NOT_RUN outcome=NOT_RUN') ;;
			'16:platform_v3=valid version=3 size=128 cleanup_reported=0 reserved=0 first_failure=NONE failure_stage=none native_status=0 cleanup_status=NOT_REPORTED cleanup_native_status=-2147483648 dma_transition=NOT_STARTED gpu_submission=NONE verification=NOT_RUN outcome=NOT_RUN') ;;
			'17:cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none valid_flags=00000000 native_status=0 map_mocs_pat_status=-2147483648 map_l3cc_status=-2147483648 owner_state=0 sample_stability=0 selected_pat=4294967295 vm_mocs_pat_state=4294967295 vm_l3cc_state=4294967295 sample0_mocs3=00000000 sample1_mocs3=00000000 sample0_pat=00000000/00000000/00000000/00000000 sample1_pat=00000000/00000000/00000000/00000000 sample0_l3_pair=00000000 sample1_l3_pair=00000000 cleanup_status=-2147483648 cleanup_first_error=-2147483648') ;;
			'18:candidate_execution=NOT_RUN startup=0 teardown=0 copy_status=0 copy_result=0 color_fill_status=0 color_fill_result=0 submitted_mask=0 verified_mask=0 elapsed_us=0') ;;
			'19:n150_report_exit=0'|'20:candidate_report_exit=0'|'21:capture=complete') ;;
			*) exit 1 ;;
		esac
	done <"$capture" || exit 1
	[ "$row" = 21 ] && [ -z "$line" ] || exit 1
	exec >"$results" 2>&1 || exit 1
	printf '%s\n' '@TAG@' || exit 1
	run_check() {
		name=$1
		shift
		printf 'probe=%s\n' "$name" || exit 1
		program="$checks$name"
		@SELECT@
		ticks=0
		tries=0
		while :; do
			tries=$((tries+1))
			"$program" "$@" </dev/null &
			child=$!
			while kill -0 "$child" 2>/dev/null; do
				if [ "$ticks" -ge 60 ]; then
					printf 'timeout=%s\n' "$name"
					kill -KILL "$child" 2>/dev/null
					break
				fi
				/bin/sleep 1 || exit 1
				ticks=$((ticks+1))
			done
			rc=0
			wait "$child" || rc=$?
			@RETRY@
			break
		done
		@RESULT@
		printf 'end=%s rc=%s\n' "$name" "$rc" || exit 1
		/bin/sync
	}
@COMMANDS@
	printf 'probes=%s\n' complete
	/bin/sync
) &
"""
    return (text.replace('@TAG@', tag).replace('@PRIMARY@', PRIMARY).replace('@REPORT@', REPORT)
            .replace('@SELECT@', select).replace('@RETRY@', retry).replace('@RESULT@', result)
            .replace('@BASE@', BASE).replace('@COMMANDS@', commands).encode('ascii'))


def validate(data, candidate, native_mesa=False, desktop=False, corpus=False):
    require(0 < len(data) <= 16384, 'bad probe report length')
    lines = data.decode('ascii').split('\n')
    summary = None
    if desktop:
        # Keep the canonical line and require exactly one associated timing
        # vector. The remaining records retain their original strict order.
        require(lines.count(VIEW[3][0]) == 1, 'missing or incorrect BView pixels, inspect the saved report')
        index = lines.index(VIEW[3][0])
        require(index + 2 < len(lines), 'missing BView timing or startup count')
        parse = runpy.run_path(str(Path(__file__).resolve().parents[2]/'app_server/view-report.py'))['parse']
        summary = parse(lines[index]+'\n'+lines[index+1]+'\n')
        startup = re.fullmatch(r'view_attempts=([1-9]|1[0-2]) wait_ticks=(0|[1-9][0-9]?)', lines[index+2])
        require(startup and int(startup[1])-1 <= int(startup[2]) <= 60, 'BView startup budget')
        summary.update(attempts=int(startup[1]), wait_ticks=int(startup[2]))
        # Account for every pre-draw exit. No diagnostic is permitted on
        # the successful attempt, or on any other probe.
        marker = 'probe=' + VIEW[0]
        require(lines.count(marker) == 1, 'missing or repeated BView probe')
        start = cursor = lines.index(marker) + 1
        for attempt in range(1, summary['attempts']):
            if cursor < index and lines[cursor] == NO_REGISTRAR:
                cursor += 1
            require(cursor < index and lines[cursor] == f'view_retry={attempt} rc=75',
                    'missing or invalid BView retry')
            cursor += 1
        require(cursor == index, 'unexpected BView output before pixels')
        del lines[index+1:index+3]
        del lines[start:index]
    expected = [(build_tag(candidate),)]
    for name, _, rc, output in checks(native_mesa, desktop, corpus):
        expected.append(('probe=' + name,))
        for line in output:
            choices = (line,)
            # The pinned loader may retain the exact %A/lib symlink spelling.
            # The helper separately checks the device and inode via dladdr/stat.
            if name == va.LINK and line.endswith(tuple('/'+lib for lib in va.PRIVATE)):
                choices += (line.replace(BASE, BASE+'lib/'), line.replace(BASE, BASE+'lib/../'))
            expected.append(choices)
        expected.append((f'end={name} rc={rc}',))
    expected.extend([('probes=complete',), ('',)])
    require(len(lines) == len(expected), 'missing, timed out or extra probe records')
    for index, (line, choices) in enumerate(zip(lines, expected), 1):
        require(line in choices, f'unexpected probe record at line {index}')
    return summary


def lookup(bfs, name):
    inode = bfs.root
    for part in name.split('/'):
        inode = bfs.directory(inode)[part]
    return inode


def pristine(script):
    prefix, marker, tail = script.partition(b'# CP37D_BCS0_CAPTURE_BEGIN')
    from suite_live import capture as profile_capture
    ram = os.environ.get('N150_RAM_PROFILE', '0')
    require(ram in ('0','1'), 'bad RAM profile')
    capture = profile_capture(ram=ram == '1').rstrip()+b'\n'
    require(sha(prefix) == va.closure.INPUTS[va.closure.BOOTSCRIPT]
            and marker + tail == capture, 'unexpected or already patched UserBootscript')


@contextmanager
def image(path):
    require(path.name == 'guest.img' and path.absolute() == path.resolve(strict=True),
            'expected a direct path to disposable guest.img')
    before = path.lstat()
    require(stat.S_ISREG(before.st_mode) and before.st_nlink == 1, 'linked or non-file guest')
    with os.fdopen(os.open(path, os.O_RDONLY | os.O_NOFOLLOW), 'rb') as handle:
        require(os.path.samestat(before, os.fstat(handle.fileno())), 'changed guest')
        with mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
            yield BFS(raw)


def prepare(path, shell, candidate, native_mesa=False, desktop=False, corpus=False):
    extra = block(candidate, native_mesa, desktop, corpus)
    with image(path) as bfs:
        _, current = va.closure.inspect_bfs(bfs)
        pristine(current)
        desktop = bfs.directory(lookup(bfs, 'home/Desktop'))
        require(not {PRIMARY, REPORT}.intersection(desktop), 'stale report on guest')
        start = bfs.base
        # The partition length in sectors can exceed the filesystem block count.
        length, = [struct.unpack_from('<I', bfs.raw, i+12)[0]
                   for i in range(446, 510, 16) if bfs.raw[i+4] == 0xeb]
        end = start + length * 512
    expected = current + extra
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        directory = Path(tmp).resolve()
        require(re.fullmatch(r'/[A-Za-z0-9._/-]+', str(directory)), 'unsupported staging path')
        staged = directory/'UserBootscript'
        staged.write_bytes(expected)
        staged.chmod(0o755)
        commands = f'cd :{directory}\ncp :UserBootscript /myfs/{BOOT}\nexit\n'
        subprocess.run([shell, '--start-offset', str(start), '--end-offset', str(end), path],
                       input=commands, text=True, timeout=30, check=True)
    # fs_shell may exit successfully even if an individual command failed.
    with image(path) as bfs:
        _, actual = va.closure.inspect_bfs(bfs)
        require(actual == expected, 'guest UserBootscript readback mismatch')
    print('QEMU_PROBES_STAGED=1 SCRIPT_SHA256='+sha(expected))


def verify(path, candidate, native_mesa=False, desktop=False, corpus=False):
    extra = block(candidate, native_mesa, desktop, corpus)
    with image(path) as bfs:
        data = bytes(bfs.stream(lookup(bfs, 'home/Desktop/'+REPORT)))
        with (path.parent/REPORT).open('xb') as out:
            out.write(data)
        script = bytes(bfs.stream(lookup(bfs, BOOT)))
        require(script.endswith(extra), 'missing or stale guest probe hook')
        pristine(script[:-len(extra)])
    summary = validate(data, candidate, native_mesa, desktop, corpus)
    if summary:
        def ranks(k):
            return '/'.join(str(summary[k][p]) for p in ('p50', 'p95', 'p99'))
        print('QEMU_BVIEW=PASS', f"screen={summary['width']}x{summary['height']}",
              f"attempts={summary['attempts']} wait_ticks={summary['wait_ticks']}",
              'samples=17 rgb_pixels=1740800 bad_rgb=0',
              'sync_us='+ranks('sync_us'), 'read_us='+ranks('read_us'),
              'scanout=UNMEASURED GPU=NOT_RUN')
    direct = 'DIRECT_LOADERS=PASS VCS=NOT_RUN ' if native_mesa and desktop else ''
    print('QEMU_PROBES=PASS', build_tag(candidate), 'rc='+','.join(str(row[2]) for row in checks(native_mesa, desktop, corpus)),
          direct+'GPU=NOT_RUN REPORT_SHA256='+sha(data))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['prepare', 'verify'])
    parser.add_argument('disk', type=Path)
    parser.add_argument('bfs_shell', type=Path)
    parser.add_argument('candidate')
    args = parser.parse_args()
    profile = os.environ.get('TL18_PROFILE', '0')
    require(profile in ('0', '1'), 'bad TL18_PROFILE')
    native = mesa.enabled()
    desktop = profile == '1'
    if args.action == 'prepare':
        prepare(args.disk, args.bfs_shell, args.candidate, native, desktop, desktop and native)
    else:
        verify(args.disk, args.candidate, native, desktop, desktop and native)
