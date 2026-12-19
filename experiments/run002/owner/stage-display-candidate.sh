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
cp "$self"/{NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h} "$dst/"
sed -i 's/graphics intel_extreme ;/graphics intel_extreme_n150_candidate ;/;s/KernelAddon intel_extreme :/KernelAddon intel_extreme_n150_candidate :/' "$dst/Jamfile"
printf '\nSubInclude HAIKU_TOP src add-ons kernel drivers graphics intel_extreme_n150_candidate ;\n' >>"$parent/Jamfile"
python3 - "$dst" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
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
needle='is_n150_panel(info) ? n150_open(info) : intel_extreme_init(*info)'
assert s.count(needle)==1
s=s.replace(needle,'is_n150_panel(info) ? openOwnedPanel(info) : B_NOT_SUPPORTED')
needle='''		if (is_n150_panel(info)) {
			vm_change_clones_to_null_areas(info->panel_area);
			delete_area(info->panel_area);
			info->panel_area = -1;'''
assert s.count(needle)==1
s=s.replace(needle,'''		if (is_n150_panel(info)) {
			const bool released = unbindPanelOwner(*info->pci);
			vm_change_clones_to_null_areas(info->panel_area);
			if (released) {
				delete_area(info->panel_area);
				info->panel_area = -1;
			}''')
p.write_text(s)
PY
