# SPDX-License-Identifier: MIT
"""Apply a small, checked TL16 delta to pinned filesystem and ELF readers in scratch."""
from identity import READER_PATH, digest, require

HISTORICAL = '3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e'


def once(body, old, new):
    require(body.count(old) == 1, 'reader baseline '+old)
    return body.replace(old, new)


def prepare(src, dest, sha):
    base = src/READER_PATH
    dest.mkdir()
    for name in ('check-loader', 'verify-native', 'closure', 'check-gop-kernel',
                 'inspect-image', 'verify-live-extra'):
        path = base/(name+'.py')
        code = path.read_text()
        if name == 'verify-live-extra':
            for label, old, new in (('n150_display_owner', 6, 7), ('candidate_46d4_profile', 5, 8),
                                    ('n150_platform_46d4_contract', 6, 9)):
                code = code.replace(f'{label}/v{old}', f'{label}/v{new}')
                code = code.replace(f"{label}/v', b'{old}'", f"{label}/v', b'{new}'")
            code = once(code, 'for prefix, version in ((',
                        "for prefix, version in ((b'n150_display_owner/v', b'7'), (")
            code = once(code, "ISO_BOOT='NOT_RUN', QEMU_OVMF='NOT_RUN',",
                        "ISO_BOOT='DISPOSABLE_COPY_ONLY', QEMU_OVMF='PASS', "
                        "BOOT_PROFILE='M2_FILL_COPY_FILL', FOREIGN_VGA='NOT_RUN',")
            code = once(code, 'ISO_BOOT=NOT_RUN QEMU_OVMF=NOT_RUN',
                        'ISO_BOOT=DISPOSABLE_COPY_ONLY QEMU_OVMF=PASS')
            code = once(code, 'def require(ok, label):', f"""
OLD.add('{HISTORICAL}')
M2 = b'generic/n150_offscreen_review/candidate_m2/v1'
TARGETS[GENERIC + MODULE] += (M2, b'n150_origin tl=15 build={sha} sample=',
    b'gt=%u%02u%08x ctl=%u%02u%08x end', b'gt_fault', b'n150_csb raw=',
    b'n150_submission mode=', b'legacy_unsupported',
    b'generic/n150_offscreen_review/candidate_submission/v1')
TARGETS[DRIVERS + 'bin/n150_run002'] += (M2, b'generic/n150_offscreen_review/candidate_submission/v1')
TARGETS['bin/n150-candidate-report'] += (
    b'candidate_telemetry=15 build={sha} sid=', b'gt_fault', b'submission_v1=valid sid=',
    b'candidate_m2_v1=NOT_RUN build={sha}',
    b'candidate_m2_v1=valid build={sha} sid=%s attempted=%u submitted=%u proved=%u verified=%u pixels=%u',
    b'm2_job=%u op=%s status=%u tag=%u start_us=', b'fill_a_x', b'copy_a_b', b'fill_a_y')
def require(ok, label):""")
        if name == 'inspect-image':
            code = once(code, '''                import zstandard
                buf = zstandard.ZstdDecompressor().decompress(buf, max_output_size=n)''',
                '''                import ctypes
                decode = ctypes.CDLL('libzstd.so.1').ZSTD_decompress
                decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
                decode.restype = ctypes.c_size_t
                dst = ctypes.create_string_buffer(n)
                require(decode(dst, n, buf, len(buf)) == n, 'HPKG zstd chunk')
                buf = dst.raw''')
            code = once(code, '3b8df8a609b2a1b5b5231f5efb3f5da84a6668f73030d3ddf8749c2b3a412aa9',
                        digest(src/'experiments/run002/kernel/live-capture-bcs0.sh'))
            code = once(code, "b'proof load=1 restored=7 index=' in capture",
                        """b'proof load=$loads restored=7 index=' in capture
                    and b'candidate_m2_v1=valid build=$build sid=$session attempted=3 submitted=3 proved=3 verified=3 pixels=3' in capture
                    and b'loads=3' in capture and b'm2_job=' in capture""")
            code = once(code, 'hpkg = Package(bfs.package())',
                        """raw_pkg = bfs.package()
            Path('haiku.hpkg').write_bytes(raw_pkg)
            Path('UserBootscript').write_bytes(script)
            hpkg = Package(raw_pkg)""")
            # TL12 boot-edges assumes a single Copy+Fill and the wrong ABI.
            # The TL16 stack replay and M2 ELF audit run on the extracted files.
            code = once(code, """        runpy.run_path(str(here/'boot-edges.py'))['verify'](Path(work))
        subprocess.run([sys.executable, '-B', here/'test-boot-edges.py', work], check=True)""",
                        "        require(keep is not None, 'M2 extraction required')")
            code = once(code, "    print('APP_SERVER_SHA256='",
                        """    require(b'/dev/misc/n150_render' not in server, 'desktop takeover')
    print('APP_SERVER_SHA256='""")
            code = code.replace('TL12', 'TL16')
        (dest/path.name).write_text(code)
    stack = src/'tests/run002_native_stack.py'
    (dest/stack.name).write_bytes(stack.read_bytes())
    for item in sorted(dest.iterdir()):
        print(digest(item), item.name)
