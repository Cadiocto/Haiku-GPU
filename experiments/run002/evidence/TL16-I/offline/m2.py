# SPDX-License-Identifier: MIT
"""Inspect M2 registrations and the read-only CLI in the recovered ELF payload."""
import re
import struct
import subprocess
from identity import require

M2 = b'generic/n150_offscreen_review/candidate_m2/v1\0'
CLOCKS = b'start prepare submit visible descriptor load poll proof readback return'.split()


def tool(*args):
    return subprocess.check_output(args, text=True)


class Owner:
    def __init__(self, path):
        self.data = path.read_bytes()
        self.segments = []
        off, = struct.unpack_from('<Q', self.data, 32)
        count, = struct.unpack_from('<H', self.data, 56)
        for ix in range(count):
            kind, flags, offset, addr, _, size, _, _ = struct.unpack_from('<IIQQQQQQ', self.data, off+56*ix)
            if kind == 1:
                self.segments.append((addr, size, offset, flags))
        self.objects = {}
        for line in tool('readelf', '--dyn-syms', '-W', path).splitlines():
            cols = line.split()
            if len(cols) < 8 or cols[3:6] != ['OBJECT', 'GLOBAL', 'DEFAULT'] or cols[6] == 'UND':
                continue
            require(cols[7] not in self.objects, 'duplicated object')
            self.objects[cols[7]] = (int(cols[1], 16), int(cols[2]))
        self.relocs = {}
        for line in tool('readelf', '-rW', path).splitlines():
            cols = line.split()
            if len(cols) < 4 or not cols[2].startswith('R_X86_64_'):
                continue
            address = int(cols[0], 16)
            require(address not in self.relocs, 'duplicate dynamic relocation')
            self.relocs[address] = cols[2:]
        self.symbols = tool('nm', '-CS', '--defined-only', path).splitlines()

    def obj(self, label, size):
        address, n = self.objects[label]
        require(size == n and address, 'ABI or address '+label)
        print(f'ELF {label} VA={address:#x} size={n}')
        return address

    def read(self, address, size, flags=4):
        pos, = [offset+address-lo for lo, n, offset, f in self.segments
                if lo <= address and address+size <= lo+n and f & flags == flags]
        return self.data[pos:pos+size]

    def resolve(self, address):
        reloc = self.relocs[address]
        if reloc[0] == 'R_X86_64_RELATIVE':
            require(len(reloc) == 2, 'invalid relative pointer')
            return int(reloc[1], 16)
        require(reloc[0] == 'R_X86_64_64' and len(reloc) == 5 and reloc[3:] == ['+', '0']
                and self.objects[reloc[2]][0] == int(reloc[1], 16), 'invalid module relocation')
        return int(reloc[1], 16)

    def verify_service(self):
        self.obj('gN150M2', 288)
        service = self.obj('gN150BootM2', 32)
        require(self.read(self.resolve(service), len(M2)) == M2, 'M2 registered name')
        callback = self.resolve(service+24)
        self.read(callback, 1, 5)
        names = [s for s in self.symbols if s.endswith('::snapshotM2(n150_m2_record*)')]
        require(len(names) == 1 and int(names[0].split()[0], 16) == callback,
                'wrong M2 snapshot provider')
        print('M2_SNAPSHOT', names[0])

    def verify_table(self):
        start = self.obj('modules', 56)
        table = [self.resolve(start+i*8) for i in range(6)]
        require(len(set(table)) == 6 and start+48 not in self.relocs and
                self.read(start+48, 8) == bytes(8), 'module table or terminator')
        for i, key in enumerate(('gN150BootExercise', 'gN150VendorProfile', None,
                                 'gN150BootTrace', 'gN150BootSubmission', 'gN150BootM2')):
            if key:
                require(table[i] == self.objects[key][0], 'module registration '+key)
        print('REGISTERED_M2_SNAPSHOT=YES EXERCISE_OWNERS=1')


def client(cli, sha):
    raw = cli.read_bytes()
    for prefix in (b'candidate_m2_v1=valid build=', b'candidate_m2_v1=NOT_RUN build=',
                   b'candidate_telemetry=15 build='):
        require(set(re.findall(prefix+rb'([0-9a-f]{40})', raw)) == {sha.encode()}, 'CLI build stamp')
    timing = rb'm2_job=%u op=%s status=%u tag=%u' + b''.join(b' '+c+rb'_us=%ll?u' for c in CLOCKS)
    require(len(re.findall(timing+rb'\n\0', raw)) == 1, 'M2 job counters')
    for op in (b'fill_a_x', b'copy_a_b', b'fill_a_y'):
        require(op+b'\0' in raw, 'missing M2 operation')
    asm = tool('objdump', '-d', '-M', 'intel', cli)
    require('0x4e31350a' in asm and '0x178' in asm and 'ioctl' in asm, 'M2 client ioctl or size')
    print('M2_CLI BUILD='+sha, 'IOCTL=0x4e31350a BYTES=376 CLOCKS=10 OPS=3')


def inspect(root, sha):
    module = root/'n150_offscreen_review'
    owner = Owner(module)
    owner.verify_service()
    owner.verify_table()
    require(set(re.findall(rb'n150_origin tl=15 build=([a-f0-9]{40})', owner.data)) == {sha.encode()},
            'owner build stamp')
    require(not re.search(rb'render_service/v1|misc/n150_render|NativeRenderService|RcsStage|Run002Rcs',
                          owner.data), 'unexpected second service')
    driver = root/'n150_run002'
    asm = tool('objdump', '-d', '-M', 'intel', driver)
    require(M2 in driver.read_bytes() and '0x178' in asm and 'user_memcpy' in asm, 'M2 report driver')
    client(root/'n150-candidate-report', sha)
