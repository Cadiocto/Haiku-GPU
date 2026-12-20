#!/usr/bin/env python3
"""Generate a test-only EFI source which must retry a bad map key and omit the item."""
import pathlib
import sys
src,dst=map(pathlib.Path,sys.argv[1:3])
s=src.read_text()

def replace_once(a,b):
    global s
    if s.count(a)!=1: raise ValueError('not the pinned patched EFI source')
    s=s.replace(a,b)

replace_once('while (true) {\n\t\tif (kBootServices->ExitBootServices(kImage, mapKey) == EFI_SUCCESS) {',
    'bool qaSawStaleKey = false;\n\tmapKey ^= 1; // QEMU QA only\n\twhile (true) {'
    '\n\t\tconst efi_status qaStatus = kBootServices->ExitBootServices(kImage, mapKey);'
    '\n\t\tif (qaStatus == EFI_SUCCESS) {'
    '\n\t\t\tif (!qaSawStaleKey) panic("N150 QA expected invalid first key");')
replace_once('\t\tmemoryMapSize = actualMemoryMapSize;',
    '\t\tif (qaStatus == EFI_INVALID_PARAMETER) qaSawStaleKey = true;'
    '\n\t\tmemoryMapSize = actualMemoryMapSize;')
replace_once('descriptorSize, descriptorVersion))\n\t\t\tmemcpy(gN150EfiSlot',
    'descriptorSize, 0xffffffffu))\n\t\t\tmemcpy(gN150EfiSlot')
replace_once('\tserial_enable();',
    '\tserial_enable();\n\tdprintf("N150_QA actual_stale_key_retry=1 forced_inventory_version_invalid=1\\n");')
with dst.open('x') as out:
    out.write(s)
