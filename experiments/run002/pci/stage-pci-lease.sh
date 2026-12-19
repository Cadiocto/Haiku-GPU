#!/bin/bash
# SPDX-License-Identifier: MIT
# Only a disposable RenkuOS candidate checkout. No stock/installed RC2 changes.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass disposable staged RenkuOS checkout}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
dst="$os/src/add-ons/kernel/bus_managers/pci"
test ! -e "$dst/NativePciLease.inc"
cp "$self"/{NativePciLease.h,NativePciLease.inc,PciLeaseState.h,Segment0.h} "$dst/"
cp "$self/../acpi/Run002DmarSnapshot.h" "$dst/"
python3 - "$dst" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
p=d/'pci.cpp'
s=p.read_text()
needle='PCI *gPCI;'
assert s.count(needle)==1
s=s.replace(needle,needle+'\n\n#include "NativePciLease.inc"')
needle='''	status_t status = (*info->controller->write_pci_config)(
		info->controller_cookie, bus, device, function, offset, size, value);'''
assert s.count(needle)==1
s=s.replace(needle,'''	status_t status;
	if (n150ConfigTarget(domain,bus,device,function)) {
		InterruptsSpinLocker _(sN150ConfigLock);
		if (sN150Config.writeBlocked()) return B_BUSY;
		status = (*info->controller->write_pci_config)(
			info->controller_cookie,bus,device,function,offset,size,value);
	} else {
		status = (*info->controller->write_pci_config)(
			info->controller_cookie,bus,device,function,offset,size,value);
	}''')
p.write_text(s)
p=d/'pci_module.cpp'
s=p.read_text().replace('#include "pci_msi.h"','#include "pci_msi.h"\n#include "NativePciLease.h"\n\nextern n150_pci_lease_info gN150PciLease;')
needle='	(module_info *)&gPCILegacyDriverModule,'
assert s.count(needle)==1
p.write_text(s.replace(needle,needle+'\n\t&gN150PciLease.info,'))
PY
