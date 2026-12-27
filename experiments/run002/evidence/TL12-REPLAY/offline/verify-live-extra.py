#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL07 supplement to replay/verify-live.py. Linux/Python >=3.11, read-only.

Use the actual extracted ISO, the two unmodified ZIPs and (optionally) saved
GitHub REST responses. No mounts, device operations, guest code or network.
This does not re-extract BFS/HPKG or establish boot or hardware acceptance.
"""
import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import struct
import zipfile

ISO = 'RenkuOS-N150-BCS0-Live.iso'
RESULT = 'CP37D-BCS0-RESULT.txt'
BUILD = 'BCS0-BUILD.txt'
PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
BRANCH = 'fix/intel-extreme-n150'
REPO = 'Cadiocto/Haiku-GPU'
TOOLCHAIN = 'ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767'
OLD = {
    '827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13',  # 104 HOLD
    'bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972',  # 103 HOLD
    'fccd25acabaae6d0f5c99f615c7bf956859a4eceb1210c4ffb1063851af1b082',  # 102 HOLD
    '91bc346a4119a75105092686c5cd7bb9b41913a1c5e02a8695c799f1ccd47572',  # 101
    '55cfa9764b2bafb823a2c36bbca8d3ac60fd43e6e97b7d63d6d739beb59f6117',
    'b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b',
    '97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a',  # 96
    '3230d967a02dab2aebfe63fd0489b3618b4c9ec0b2174c256e25ef3b0b534f46',  # 95
    '4aff349d043b3aaa222a45dd0b2bda451d687b07f44b0d9f3eae8784521edbe1',  # 94
    'b334d4533677b7179b554f59989e5ee1cbdd3a13c71c6e7e21c4a577efa31bb0',  # R17
    '9455a831a807eadf458d6c04e98ba123995229fbf68c694550f0b28971e82393',  # 19
    'f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24',  # 92
    'd77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851',  # 93
}
# experiments/run002/evidence/RC2-image.sha256
RC2 = {
    'intel_extreme': '4fbeb22eb915e263711c11ac7942e1b7b370df7025e0827453f6738fcae4aa61',
    'intel_extreme.accelerant': '6ba2e02dde047ccac5dee55b73acf85a7b796a5b412feba6409b74a4f2d095f7',
    'intel_extreme_n150.accelerant': '6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4',
}
DRIVER = 'intel_extreme_n150_candidate'
MODULE = 'n150_offscreen_review'
DRIVERS = 'add-ons/kernel/drivers/'
GENERIC = 'add-ons/kernel/generic/'
ACCEL = 'add-ons/accelerants/'
STACK = [MODULE, 'n150_run002', 'n150_display_owner', 'n150_platform_46d4_contract', DRIVER]
TARGETS = {
    DRIVERS + 'bin/' + DRIVER: (b'generic/n150_display_owner/v6',
                              b'generic/n150_offscreen_review/candidate_final_trace/v1',
                              b'renku/n150/session/v1', b'n150_route stage=exercise_enter', b'n150_session_refused stage=panel', b'n150_trace unavailable=module'),
    DRIVERS + 'bin/n150_run002': (b'misc/n150_run002', b'renku/n150/session/v1'),
    GENERIC + MODULE: (b'generic/n150_offscreen_review/v5',
                       b'generic/n150_offscreen_review/candidate_46d4_profile/v5',
                       b'generic/n150_platform_46d4_contract/v6',
                       b'generic/n150_offscreen_review/candidate_final_trace/v1',
                       b'renku/n150/ggtt-gate/v4', b'n150_windows allowed=', b'renku/n150/session/v1',
                       b'n150_scan4 z=', b'n150_grant source=', b'n150_range ordinal=', b'search_deadline', b'pte_original',
                       b'n150_proof load=', b'n150_session_refused stage=launch', b'n150_session_refused stage=profile',
                       b'n150_session_refused stage=final', b'n150_timing start_us=', b'budget_us=90000', b'n150_capture read=',
                       b'pte_owner\0', b'pte_bind\0', b'pte_descriptor\0', b'pte_load\0',
                       b'pte_postload\0', b'pte_retirement\0', b'pte_restore\0',
                       b'n150_final outcome=', b'n150_prepare reason=', b'n150_platform_final first=',
                       b'n150_execution_final merged=', b'n150_cleanup_final cleanupReported=',
                       b'n150_cache_final v4=1', b'n150_scanout_final cause=', b'plan_ggtt',
                       b'private_pat', b'native_color_fill', b'broker_ownership', b'prepare_enter',
                       b'engine_busy_before', b'engine_busy_after', b'pte_changing',
                       b'pte_unavailable', b'no_context', b'no_extras', b'submit_enter'),
    GENERIC + 'n150_platform_46d4_contract': (b'generic/n150_platform_46d4_contract/v6',
                                               b'renku/n150/ggtt-gate/v4', b'generic/n150_platform_46d4_contract/report/v3'),
    GENERIC + 'n150_display_owner': (b'generic/n150_display_owner/v6', b'renku/n150/scanout-gate/v3', b'renku/n150/ggtt-gate/v4'),
    'bin/n150-report': (b'RENKU-N150 RUN002 read-only report',),
    'bin/n150-candidate-report': (b'/dev/misc/n150_run002', b'scanout_detail_v1=valid',
                                  b'candidate_session_v1=', b'candidate_early=', b'candidate_retry=state_changed',
                                  b'candidate_wait=incomplete reason=completion_timeout',
                                  b'candidate_wait=incomplete reason=start_timeout', b'snapshot_mismatch',
                                  b'candidate_primary=', b'candidate_ioctl='),
    ACCEL + 'intel_extreme.accelerant': (),
    ACCEL + 'intel_extreme_n150.accelerant': (),
}


def require(ok, label):
    if not ok:
        raise ValueError(label)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def file_sha(path):
    require(path.is_file(), f'expected regular file {path}')
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def lines(z, name):
    return z.read(name).decode().splitlines()


def field(rows, key):
    values = [r[len(key)+1:] for r in rows if r.startswith(key + '=')]
    require(len(values) == 1, 'missing/duplicate ' + key)
    return values[0]


def expect(rows, **pairs):
    for k, v in pairs.items():
        require(field(rows, k) == str(v), 'inconsistent ' + k)


def loader_from_iso(path, *, image=None):
    """Follow short FAT names and cluster chains within the MBR ESP only."""
    length = path.stat().st_size
    with path.open('rb') as stream:
        def read(off, n):
            require(off >= 0 and n >= 0 and off + n <= length, 'image bounds')
            stream.seek(off)
            data = stream.read(n)
            require(len(data) == n, 'short ISO read')
            return data

        mbr = read(0, 512)
        require(mbr[-2:] == b'\x55\xaa', 'MBR signature')
        parts = {}
        for typ in (0xeb, 0xef):
            entries = [struct.unpack_from('<II', mbr, k + 8)
                       for k in range(446, 510, 16) if mbr[k+4] == typ]
            require(len(entries) == 1, f'MBR partition {typ:#x}')
            start, count = entries[0]
            require(start and count and (start + count)*512 <= length, 'partition extents')
            parts[typ] = start * 512, count * 512

        base, extent = parts[0xef]
        boot = read(base, 512)
        bps, spc, reserved, fats, nroot, total, _, fsize = struct.unpack_from('<HBHBHHBH', boot, 11)
        total = total or struct.unpack_from('<I', boot, 32)[0]
        fsize = fsize or struct.unpack_from('<I', boot, 36)[0]
        require(boot[-2:] == b'\x55\xaa' and bps in (512, 1024, 2048, 4096)
                and spc and not (spc & (spc-1)) and reserved and fats and fsize
                and total*bps <= extent, 'FAT BPB')
        root = reserved + fsize*fats
        data = root + (nroot*32+bps-1)//bps
        clusters = (total-data)//spc
        require(clusters > 0, 'FAT data extent')
        bits = 12 if clusters < 4085 else 16 if clusters < 65525 else 32
        require((bits == 32) == (nroot == 0), 'FAT root type')
        used = set()

        def chain(cluster):
            while True:
                require(2 <= cluster < clusters+2 and cluster not in used, 'FAT cluster chain')
                used.add(cluster)
                yield read(base + (data + (cluster-2)*spc)*bps, spc*bps)
                index = cluster*bits//8
                n = 4 if bits == 32 else 2
                require(index+n <= fsize*bps, 'FAT table bounds')
                value = int.from_bytes(read(base+reserved*bps+index, n), 'little')
                if bits == 12:
                    value >>= 4*(cluster & 1)
                mask = (1 << min(bits, 28)) - 1
                cluster = value & mask
                if cluster >= mask-7:
                    break

        directory = (chain(struct.unpack_from('<I', boot, 44)[0]) if bits == 32
                     else [read(base+root*bps, nroot*32)])
        for name in (b'EFI        ', b'BOOT       ', b'BOOTX64 EFI'):
            entries = []
            end = False
            for block in directory:
                for i in range(0, len(block), 32):
                    entry = block[i:i+32]
                    if not entry[0]:
                        end = True
                        break
                    if entry[:11].upper() == name and not entry[11] & 8:
                        entries.append(entry)
                if end:
                    break
            require(len(entries) == 1, f'ESP member {name!r}')
            item = entries[0]
            first = struct.unpack_from('<H', item, 26)[0]
            if bits == 32:
                first |= struct.unpack_from('<H', item, 20)[0] << 16
            is_dir = name != b'BOOTX64 EFI'
            require(bool(item[11] & 16) == is_dir, 'ESP entry type')
            directory = chain(first)
        remaining = struct.unpack_from('<I', item, 28)[0]
        require(0 < remaining <= extent, 'EFI file size')
        digest = hashlib.sha256()
        for block in directory:
            require(remaining > 0, 'excess EFI clusters')
            piece = block[:remaining]
            digest.update(piece)
            if image is not None:
                image.extend(piece)
            remaining -= len(piece)
        require(remaining == 0, 'truncated EFI file')
        return digest.hexdigest()


def check_esp(z, iso, result):
    rec = lines(z, 'BCS0-EFI-LOADER.txt')
    path = field(rec, 'NATIVE_EFI_LOADER_PATH')
    require(path.endswith('/os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi'),
            'runner EFI path')
    digest = loader_from_iso(iso)
    row = digest + '  ' + path
    require(rec == ['NATIVE_EFI_LOADER_PATH=' + path, row] and result[-2:] == rec, 'EFI SHA/name')
    log = lines(z, 'BCS0-ESP-VERIFY.log')
    # fat_shell can leave its final prompt without a newline before the cmp receipt.
    receipt = 'PASS: EFI boot partition BOOTX64.EFI matches the compiled loader'
    require(log.count(row)==1 and log.index(row)>0
            and log[log.index(row)-1] in (receipt, 'fssh:/> ' + receipt)
            and log.count('RUNTIME_CLOSURE=PASS')==1 and log[-1]=='RUNTIME_CLOSURE=PASS'
            and log.count('ISO_SHA256='+file_sha(iso))==1, 'ESP verify log')
    print('ESP_BOOTX64_SHA256=' + digest)


def check_stack(rows):
    for target in ('saveOriginal', 'sealReturn'):
        matches = [r for r in rows if re.fullmatch(
            r'  TL12_PREIMAGE_EDGE=park -> ' + target + r' pc=0x[1-9a-f][0-9a-f]*', r)]
        require(len(matches)==1, 'preimage call ' + target)
    for name in STACK:
        summaries = [r for r in rows if r.startswith(name + ':')]
        require(len(summaries) == 1, 'stack record ' + name)
        row = re.fullmatch(re.escape(name) + r': functions=[1-9]\d* max_fixed_frame=(\d+) bytes', summaries[0])
        require(row and int(row[1]) <= 4096, 'max fixed frame ' + name)
    require(not any('FRAME_LIMIT_FAIL' in r for r in rows), 'frame overflow')
    values = []
    for key in ('probe_frame', 'probe_direct_in_module_chain_estimate', 'openProbe_frame',
                'open_to_probe_chain_estimate'):
        n = re.fullmatch(r'(\d+) bytes', field(rows, '  ' + key))
        require(n, key)
        values.append(int(n[1]))
    probe, chain, opened, estimate = values
    require(probe <= chain and max(probe, opened) <= 4096 and
            estimate == opened + 8 + chain <= 12288, 'openProbe -> probe chain')
    expect(rows, NATIVE_BCS0_STACK_AUDIT='PASS')
    print(f'STACK_REPORTED_OPEN_TO_PROBE_BYTES={estimate}')


def check_elf(data, markers, name):
    for prefix, version in ((b'n150_platform_46d4_contract/v', b'6'), (b'candidate_46d4_profile/v', b'5')):
        require(all(v==version for v in re.findall(prefix+rb'(\d+)',data)), 'mixed private markers ' + name)
    require(all(b'renku/n150/ggtt-gate/' + v not in data for v in (b'v1', b'v2', b'v3')),
            'legacy GGTT markers ' + name)
    require(len(data) >= 64 and data[:7] == b'\x7fELF\x02\x01\x01', 'ELF64 LSB ' + name)
    header = struct.unpack_from('<16sHHIQQQIHHHHHH', data)
    require(header[1] in (2, 3) and header[2:4] == (62, 1) and header[8:10] == (64, 56),
            'x86_64 ELF header ' + name)
    offset, count = header[5], header[10]
    require(count and 64 <= offset and offset + 56*count <= len(data), 'ELF phdr ' + name)
    executable = False
    needed = set(markers)
    for i in range(count):
        kind, flags, start, _, _, n, size, _ = struct.unpack_from('<IIQQQQQQ', data, offset + 56*i)
        if kind != 1:
            continue
        require(n <= size and start+n <= len(data), 'PT_LOAD ' + name)
        executable |= bool(flags & 1 and n)
        if flags & 4:
            needed.difference_update(m for m in markers if data.find(m, start, start+n) != -1)
    require(executable and not needed, f'ELF {name}: executable segment or markers {sorted(needed)!r}')


def check_package(z):
    p = 'package-static/'
    paths = lines(z, p + 'HPKG-PATHS.txt')
    alias = DRIVERS + 'dev/graphics/' + DRIVER
    allowed = {alias, DRIVERS + 'bin/' + DRIVER}
    for path in [*TARGETS, alias, 'servers/app_server', 'kernel_x86_64']:
        require(paths.count(path) == 1, 'HPKG member ' + path)
    for path in paths:
        name = path.split('/')[-1]
        if name == 'intel_extreme' or (path.startswith(DRIVERS) and name.startswith('intel_extreme')):
            require(path in allowed, 'unexpected Intel driver or alias ' + path)
        require(not re.search(r'n150[_-](render|buffer|media)|NativeRenderAdapter|N150RenderAdapter|'
                              r'Run002Rcs|PinnedRcsMemory|NativeRcsGgtt|BufferLabDriver', path, re.I),
                'out-of-scope package member ' + path)
    log = lines(z, 'BCS0-PACKAGE-VERIFY.log')
    expect(log, CP37D_STATIC_PACKAGE='PASS', STOCK_KERNEL_DRIVER_IN_HPKG='ABSENT',
           APP_SERVER='PRESERVED', RC2_BASELINE='3/3_MATCHED')
    kernel = lines(z, 'native/KERNEL-SHA256')
    require(len(kernel) == 1 and re.fullmatch(r'[0-9a-f]{64}  kernel_x86_64', kernel[0]),
            'revisioned kernel record')
    require(lines(z, 'BCS0-NATIVE-RC2-VERIFY.log').count(kernel[0]) == 1, 'Stage 5 kernel record')
    for records in [log, lines(z, p + 'GOP-KERNEL-STATIC.txt')]:
        expect(records, KERNEL_SHA256=kernel[0][:64], GOP_KERNEL_STATIC='PASS',
               GOP_REAL_REGISTRATION='NOT_TESTED')
    print('KERNEL_REPORTED_SHA256=' + kernel[0][:64])
    expect(lines(z, 'RC2-BASELINE-SOURCE.txt'), RC2_BASELINE_RUN='50750119798',
           RC2_BASELINE_ARTIFACT='renku-n150-24', RC2_BASELINE_SHA256SUMS='PASS',
           RC2_ACCELERANT_MANIFEST='2/2_IDENTICAL', RENKUOS_SOURCE_SHA=PIN)
    comparison = []
    for name, digest in RC2.items():
        require(sha(z.read(p+name+'.baseline')) == digest, 'RC2 baseline ' + name)
        prefix = 'RC2-baseline/' if name == 'intel_extreme' else ACCEL
        comparison.append(digest + '  ' + prefix + name)
    require(lines(z, p+'RC2-BASELINE-COMPARISON.txt') == comparison, 'RC2 comparison')
    inventory = lines(z, 'native/BCS0-NATIVE-INVENTORY.txt')
    expect(inventory, NATIVE_TARGET_COUNT=9, NATIVE_ELF_ABI='ELF64_X86_64',
           RC2_ACCELERANTS='2/2_IDENTICAL')
    for path, markers in TARGETS.items():
        name = path.split('/')[-1]
        require(inventory.count('ELF64_X86_64 PASS ' + name) == 1, 'ELF record ' + name)
        data = z.read('native/' + name)
        check_elf(data, markers, name)
        if name in RC2:
            require(sha(data) == RC2[name], 'RC2 accelerant ' + name)
        if name == DRIVER:
            require(sha(data) != RC2['intel_extreme'], 'stock driver substituted')
        print('NATIVE_SHA256=' + sha(data) + '  ' + name)
    check_stack(lines(z, 'native/BCS0-NATIVE-STACK.txt'))


def check_run(a, b, args):
    source, run, number = args.source, args.run, args.number
    require(re.fullmatch('[a-f0-9]{40}', source) and run > 0 and number > 92, 'TL02 run identity')
    for z in (a, b):
        names = [e.filename for e in z.infolist() if not e.is_dir()]
        require(len(names) == len(set(names)), 'duplicate ZIP members')
    require({n for n in a.namelist() if not n.endswith('/')} ==
            {ISO, ISO+'.sha256', RESULT, BUILD, 'SHA256SUMS'}, 'Live ZIP members')
    for name in [ISO+'.sha256', BUILD, RESULT]:
        require(a.read(name) == b.read(name), 'different archive copies of ' + name)
    rec = lines(b, 'REPOSITORY-INTEGRITY.txt')
    parent = field(rec, 'CANDIDATE_PARENT')
    require(re.fullmatch('[0-9a-f]{40}', parent) and field(rec, 'PARENT').split()[0] == parent,
            'source parent')
    expect(rec, CANDIDATE_SHA=source, HEAD=source, REPOSITORY=REPO, BRANCH=BRANCH, WORKTREE='clean',
           RENKUOS_PIN=PIN)
    expect(lines(a, BUILD), BUILD_SOURCE_SHA=source, BUILD_SOURCE_PARENT=parent, RENKUOS_SOURCE_SHA=PIN,
           CROSS_COMPILER_IMAGE=TOOLCHAIN, RUN_ID=run, RUN_NUMBER=number, NATIVE_TARGETS=9,
           IMAGE_TARGET='@minimum-anyboot')
    expect(lines(b, 'RENKUOS-PIN.txt'), RENKUOS_SOURCE_SHA=PIN, RENKUOS_WORKTREE='clean')
    expect(lines(b, 'BCS0-BUILD-STATUS.txt'), NATIVE_BCS0_BUILD_EXIT_CODE=0,
           NATIVE_BCS0_BUILD='PASS', MINIMUM_ANYBOOT_BUILD='PASS')
    result = lines(a, RESULT)
    expect(result, SOURCE_SHA=source, RUN_ID=run, RENKUOS_SOURCE_SHA=PIN,
           STATIC_HPKG='PASS', EFI_ESP='PASS', ISO_BOOT='NOT_RUN', QEMU_OVMF='NOT_RUN',
           PHYSICAL_GPU='NOT_RUN', HARDWARE_ACCEPTANCE='NOT_CLAIMED',
           ISO_STATE='GENERATED_FOR_SEPARATE_HARDWARE_REVIEW',
           OWNER_APPROVAL='REQUIRED_FOR_ANY_PHYSICAL_ATTEMPT')
    size = args.iso.stat().st_size
    digest = file_sha(args.iso)
    require(digest not in OLD, 'forbidden older image')
    require(a.getinfo(ISO).file_size == size and lines(b, 'BCS0-ISO-SIZE-BYTES.txt') == [str(size)],
            'extracted ISO size')
    with a.open(ISO) as stream:
        require(hashlib.file_digest(stream, 'sha256').hexdigest() == digest, 'extracted ISO digest')
    manifest = [r for r in lines(a, 'SHA256SUMS') if r.endswith('  out/' + ISO)]
    receipt = lines(a, ISO + '.sha256')
    require(manifest == [digest + '  out/' + ISO] and len(receipt) == 1 and
            receipt[0].startswith(digest + '  /') and receipt[0].endswith('/out/' + ISO), 'ISO receipts')
    print(f'ISO_NAME={ISO}\nISO_BYTES={size}\nISO_SHA256={digest}\nBUILD_PARENT={parent}')
    check_esp(b, args.iso, result)
    check_package(b)


def check_github(args):
    # The workflow does not emit GITHUB_RUN_ATTEMPT. Compare creation times
    # to the selected run's current attempt, then review the upload step IDs.
    if args.github:
        run, records = (json.loads(p.read_bytes()) for p in args.github)
        origin = run.get('repository', {}).get('full_name')
        repo_matches = (origin == REPO if origin is not None else
                        run['html_url'] == f'https://github.com/{REPO}/actions/runs/{args.run}')
        if isinstance(records, list):
            records = {'artifacts': records}
        require(run['id'] == args.run and run['run_number'] == args.number
                and run['run_attempt'] >= 1 and run['head_sha'] == args.source
                and run['name'] == 'CP37-D BCS0 Offline Pipeline'
                and run['path'] == '.github/workflows/n150-offline-pipeline.yml'
                and run['head_branch'] == BRANCH and repo_matches
                and run['event'] == 'push' and run['status'] == 'completed'
                and run['conclusion'] == 'success', 'GitHub run metadata')
        start, end = [datetime.fromisoformat(run[k]) for k in ('run_started_at', 'updated_at')]
        print('RUN_ATTEMPT=' + str(run['run_attempt']))
    else:
        print('GITHUB_METADATA=NOT_CHECKED')
    ids = set()
    for path, prefix in [(args.live, 'RenkuOS-N150-BCS0-Live-'),
                         (args.evidence, 'CP37D-BCS0-offline-evidence-')]:
        size, digest = path.stat().st_size, file_sha(path)
        name = prefix + str(args.number)
        print(f'{name}.zip bytes={size} sha256={digest}')
        if not args.github:
            continue
        found = [a for a in records['artifacts'] if a['name'] == name]
        require(len(found) == 1, 'GitHub artifact ' + name)
        rec = found[0]
        require(rec['id'] > 0 and rec['id'] not in ids and rec['expired'] is False
                and rec['size_in_bytes'] == size, 'artifact ID, expiry or size ' + name)
        ids.add(rec['id'])
        if rec.get('workflow_run'):
            ref = rec['workflow_run']
            require(ref['id'] == args.run and ref['head_sha'] == args.source
                    and ref['head_branch'] == BRANCH, 'artifact provenance ' + name)
        created = datetime.fromisoformat(rec['created_at'])
        require(start <= created <= end and created < datetime.fromisoformat(rec['expires_at']),
                'artifact date outside run attempt ' + name)
        if rec.get('digest'):
            require(rec['digest'] == 'sha256:' + digest, 'GitHub digest ' + name)
        else:
            print('GITHUB_DIGEST=UNAVAILABLE ' + name)
        print(f"artifact_id={rec['id']} created_at={rec['created_at']} expires_at={rec['expires_at']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('live', 'evidence', 'iso'):
        parser.add_argument(name, type=Path)
    parser.add_argument('source', metavar='FULL_BUILD_SHA')
    parser.add_argument('run', type=int, metavar='RUN_ID')
    parser.add_argument('number', type=int, metavar='RUN_NUMBER')
    parser.add_argument('--github', type=Path, nargs=2, metavar=('RUN.json', 'ARTIFACTS.json'),
                        help='saved GitHub REST run and per-run artifact list')
    args = parser.parse_args()
    check_github(args)
    with zipfile.ZipFile(args.live) as live, zipfile.ZipFile(args.evidence) as evidence:
        check_run(live, evidence, args)
    print('EXTRA_STATIC_CHECKS=PASS')
    print('ISO_BOOT=NOT_RUN QEMU_OVMF=NOT_RUN PHYSICAL_GPU=NOT_RUN HARDWARE_ACCEPTANCE=NOT_CLAIMED')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError, IndexError, struct.error,
            zipfile.BadZipFile, RuntimeError) as error:
        raise SystemExit('REJECT ' + str(error))
