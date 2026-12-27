#!/bin/bash
# SPDX-License-Identifier: MIT
# Strictly a disposable RenkuOS source tree, never the installed OS or the
# normal RC2 build. The candidate is compiled, not automatically packaged.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass disposable staged RenkuOS checkout}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
parent="$os/src/add-ons/kernel/drivers/graphics"
dst="$parent/intel_extreme_n150_candidate"
test ! -e "$dst"
cp -r "$parent/intel_extreme" "$dst"
cp "$self"/{ScanoutGate.h,NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} "$dst/"
sed -i 's/graphics intel_extreme ;/graphics intel_extreme_n150_candidate ;/;s/KernelAddon intel_extreme :/KernelAddon intel_extreme_n150_candidate :/' "$dst/Jamfile"
printf '\nSubInclude HAIKU_TOP src add-ons kernel drivers graphics intel_extreme_n150_candidate ;\n' >>"$parent/Jamfile"
python3 - "$dst" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
# Pin inputs before transforming the *copy*. Never patch stock RC2.
from hashlib import sha256
for name,expected in {
    'N150Panel.inc':'1c80ecc5fb70f168fdedc28b5a54891abe091f2a937ba1a6ae7e0911458b7d3e',
    'device.cpp':'1a5d971489650d0b93f58d5df90d3675ebc49de8e8d563e71680253031784ef1',
    'driver.cpp':'e1a67a1f21a494459222420d28024293ef9cff42841b9bf61c6defa31af62b12',
}.items():
    if sha256((d/name).read_bytes()).hexdigest()!=expected:
        raise SystemExit('unexpected display input: '+name)

def replace(old,new):
    global s
    if s.count(old)!=1:
        raise SystemExit("candidate anchor mismatch: "+old)
    s=s.replace(old,new)

p=d/'N150Panel.inc'
s=p.read_text()
replace('#include "N150Panel.h"','''#include "N150Panel.h"
#include "NativeDisplayOwner.h"
#include "CandidateBootExercise.h"
static n150_panel_record* sPanel=nullptr;''')
replace('if (!n150_layout(', 'if (fb->bytes_per_row != 4800 || !n150_layout(')
replace('|| (addr_t)original.address', '''|| original.area != fb->area || original.team != B_SYSTEM_TEAM
        || original.lock != B_FULL_LOCK || !original.address
        || ((addr_t)original.address & 4095)
        || (addr_t)original.address''')
replace('int enabled = 0, match = -1;', '''sPanel->temporary = temp;
    if (!regs) {
        if (delete_area(temp) == B_OK) sPanel->temporary = -1;
        return B_BAD_DATA;
    }
    int enabled = 0, match = -1;''')
replace('delete_area(temp);','''const status_t removed = delete_area(temp);
    if (removed != B_OK) return removed;
    sPanel->temporary = -1;''')
replace('void* mapping = NULL;', '''void* mapping = NULL;
    sPanel->spec = B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY;
    sPanel->protection = B_KERNEL_READ_AREA;
    sPanel->physical = fb->physical_frame_buffer;
    sPanel->pitch = fb->bytes_per_row;''')
replace('B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY,\n\t\tB_READ_AREA | B_WRITE_AREA, &mapping);',
        'sPanel->spec, sPanel->protection, &mapping);')
replace('info->panel_area = area;', '''info->panel_area = sPanel->area = area;
    sPanel->address = mapping;
    if (!mapping) return B_BAD_DATA;''')
replace('''status_t result = user_memcpy(buffer, &map, sizeof(map));
	if (result != B_OK)
		delete_area(map.area);''','''area_info user{};
    const bool valid = address && address != sPanel->address
        && get_area_info(map.area, &user) == B_OK && user.area == map.area
        && user.team > B_SYSTEM_TEAM && user.address == address
        && user.size == 4800 * 1920 && user.lock == B_FULL_LOCK
        && user.protection == (B_SHARED_AREA | B_READ_AREA | B_WRITE_AREA
            | B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA);
    const status_t result = valid ? user_memcpy(buffer, &map, sizeof(map)) : B_BAD_DATA;
    if (result != B_OK && delete_area(map.area) != B_OK) {
        sPanel->orphan = map.area;
        sPanel->retained = true;
        n150_session_tag prefix;
        const bool tagged = n150_session_prefix(prefix);
        dprintf("%sn150_route stage=clone_rollback retained=1%s\\n", prefix, tagged ? " end" : "");
    }''')
p.write_text(s)
p=d/'driver.cpp'
s=p.read_text()
a=s.index('\t\t// check device\n',s.index('get_next_intel_extreme('))
s=s[:a]+'''		// Candidate only supports the exact validated Chuwi SKU. It must
		// never share the installed legacy driver directory with RC2.
		if (info.bus != 0 || info.device != 2 || info.function != 0
			|| info.revision != 0 || info.device_id != 0x46d4
			|| info.u.h0.subsystem_vendor_id != 0x1e50
			|| info.u.h0.subsystem_id != 0x8039)
			continue;

'''+s[a:]
p.write_text(s)
p=d/'device.cpp'
s=p.read_text()
needle='#include "N150Panel.inc"'
assert s.count(needle)==1
s=s.replace(needle,needle+'\n#include "DisplayPublisher.inc"')
replace('if (info->open_count == 0) {','''const bool firstOpen = info->open_count == 0;
    if (firstOpen) {''')
needle='is_n150_panel(info) ? n150_open(info) : intel_extreme_init(*info)'
assert s.count(needle)==1
s=s.replace(needle,'is_n150_panel(info) ? openOwnedPanel(info) : B_NOT_SUPPORTED')
replace('if (info->open_count-- == 1) {','''if (info->open_count <= 0) {
        mutex_unlock(&gLock);
        return B_BAD_VALUE;
    }
    if (info->open_count-- == 1) {''')
replace('''vm_change_clones_to_null_areas(info->panel_area);
			delete_area(info->panel_area);
			info->panel_area = -1;
			mutex_unlock(&gLock);
			return B_OK;''','''const bool released = unbindPanelOwner(info);
            mutex_unlock(&gLock);
            return released ? B_OK : B_BUSY;''')
replace('return n150_clone(info, buffer, bufferLength);',
        'return cloneOwnedPanel(info, buffer, bufferLength);')
replace('if (info->init_status == B_OK) {','''if (info->init_status == B_OK && (!sPanel || sPanel->retained
        || info->open_count == INT32_MAX)) {
        mutex_unlock(&gLock);
        if (firstOpen) emitPanelFinal();
        return B_BUSY;
    }
    if (info->init_status == B_OK) {''')
replace('''mutex_unlock(&gLock);

	return info->init_status;''','''const status_t result = info->init_status;
    mutex_unlock(&gLock);
    if (firstOpen) emitPanelFinal();
    return result;''')
p.write_text(s)
PY
