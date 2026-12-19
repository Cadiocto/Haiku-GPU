#!/bin/bash
# SPDX-License-Identifier: MIT
# Apply only to the disposable experimental boot tree, after DMAR/MCFG.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass disposable RenkuOS checkout}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
dst="$os/src/add-ons/kernel/bus_managers/acpi"
test -f "$dst/Run002DmarProvider.inc"
test ! -e "$dst/VtdAmlHooks.inc"
cp "$self"/{VtdAmlFence.h,VtdAmlHooks.h,VtdAmlHooks.inc,NativeAmlVtd.h} "$dst/"
python3 - "$dst" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
def change(path,needle,replacement):
    p=d/path
    s=p.read_text()
    assert s.count(needle)==1,(path,needle)
    p.write_text(s.replace(needle,replacement))
# ACPICA writes mapped AML regions directly, without AcpiOsWriteMemory.
p=d/'acpica/components/executer/exregion.c'
s=p.read_text()
x=s.index('ACPI_STATUS\nAcpiExSystemMemorySpaceHandler')
y=s.index('ACPI_STATUS\nAcpiExSystemIoSpaceHandler',x)
body=s[x:y]
assert body.count('    case ACPI_WRITE:')==1
body=body.replace('    case ACPI_WRITE:', '''    case ACPI_WRITE:
#ifdef _KERNEL_MODE
        if (!n150_aml_memory_begin (Address, BitWidth / 8))
            return_ACPI_STATUS (AE_ACCESS);
#endif''')
p1=body.index('    case ACPI_WRITE:')
p2=body.index('\n    default:',p1)
body=body[:p2].rstrip().removesuffix('        break;')+'''#ifdef _KERNEL_MODE
        n150_aml_write_end ();
#endif
        break;
'''+body[p2:]
p.write_text(s[:x]+'''#ifdef _KERNEL_MODE
#include "VtdAmlHooks.h"
#endif

'''+body+s[y:])
change('BusManager.cpp','#include "Run002DmarProvider.inc"','#include "Run002DmarProvider.inc"\n#include "VtdAmlHooks.inc"')
p=d/'BusManager.cpp'
s=p.read_text()
point=s.index('status_t\nprepare_sleep_state')
s=s[:point]+'''#include "VtdAmlHooks.h"
bool n150_aml_power_begin(bool terminal);
class N150PowerWrite {
public:
	explicit N150PowerWrite(uint8 state) : allowed(n150_aml_power_begin(state==ACPI_POWER_STATE_OFF)) {}
	~N150PowerWrite() { if (allowed) n150_aml_write_end(); }
	const bool allowed;
};

'''+s[point:]
for name,terminal in [('prepare_sleep_state','state'),('enter_sleep_state','state'),('reboot','ACPI_POWER_STATE_OFF')]:
    a=s.index('\n{',s.index('status_t\n'+name+'('))+2
    s=s[:a]+'\n\tN150PowerWrite transition('+terminal+');\n\tif (!transition.allowed) return B_BUSY;'+s[a:]
p.write_text(s)
change('Module.cpp','module_info* modules[] = {','''#include "NativeAmlVtd.h"
extern n150_aml_vtd_info gN150AmlVtd;
module_info* modules[] = {
	&gN150AmlVtd.info,''')
p=d/'ACPICAHaiku.cpp'
s=p.read_text()
a=s.index('ACPI_STATUS\nAcpiOsWritePciConfiguration')
s=s[:a]+'''#ifdef _KERNEL_MODE
#include "VtdAmlHooks.h"
bool n150_aml_pci_begin();
bool n150_aml_config_port_begin();
class N150AmlWriter {
public:
	explicit N150AmlWriter(bool held) : fHeld(held) {}
	~N150AmlWriter() { if (fHeld) n150_aml_write_end(); }
private:
	const bool fHeld;
};
#endif

'''+s[a:]
for func,code in [
('AcpiOsWritePciConfiguration','''	if (!n150_aml_pci_begin()) return AE_ACCESS;
	N150AmlWriter writer(true);
'''),
('AcpiOsWriteMemory','''	if (!n150_aml_memory_begin(address,width / 8)) return AE_ACCESS;
	N150AmlWriter writer(true);
'''),
('AcpiOsWritePort','''	// Legacy CF8/CFC config and standard APM command/data ports.
	const bool monitored = (address < 0xd00 && address + uint64(width / 8) > 0xcf8)
		|| (address < 0xb4 && address + uint64(width / 8) > 0xb2);
	if (monitored && !n150_aml_config_port_begin()) return AE_ACCESS;
	N150AmlWriter writer(monitored);
''')]:
    a=s.index('#ifdef _KERNEL_MODE\n',s.index('ACPI_STATUS\n'+func+'('))+len('#ifdef _KERNEL_MODE\n')
    s=s[:a]+code+s[a:]
p.write_text(s)
PY
