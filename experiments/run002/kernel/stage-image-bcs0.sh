#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# CP37-D image-only staging. Requires completed BCS0 source staging.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
run=$(cd "$self/.." && pwd)
os=$(cd "${1:?usage: stage-image-bcs0.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test -s "$os/.cp37d-bcs0-source-ready"
test -s "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"
test -s "$os/src/add-ons/kernel/generic/n150_offscreen_review/Run002Module.cpp"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarProvider.inc"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/VtdAmlHooks.inc"
test ! -e "$os/.cp37d-bcs0-image-stage"
test ! -e "$os/build/jam/UserBuildConfig"
test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"

python3 -B "$run/boot/minimum_live.py" "$os"
capture="$run/kernel/live-capture-bcs0.sh"
python3 - "$os" "$capture" "$run/kernel/image-config-bcs0.jam" <<'PY'
from pathlib import Path
from os import environ
import re,sys
os=Path(sys.argv[1])
capture=Path(sys.argv[2]).read_text().rstrip()
config=Path(sys.argv[3]).read_text()

def once(pattern,text,replacement,label):
    matches=list(re.finditer(pattern,text,re.M))
    if len(matches)!=1:
        raise SystemExit(f"{label}: expected exactly one anchor, found {len(matches)}")
    return re.sub(pattern,replacement,text,count=1,flags=re.M)

if not capture.startswith("# CP37D_BCS0_CAPTURE_BEGIN"):
    raise SystemExit("canonical BCS0 capture begin marker absent")
if not capture.endswith("# CP37D_BCS0_CAPTURE_END"):
    raise SystemExit("canonical BCS0 capture end marker absent")

minimum=os/"build/jam/images/definitions/minimum"
s=minimum.read_text()
s=once(r"^(SYSTEM_BIN = \[ FFilterByBuildFeatures)$",s,
    r"\1\n\tn150-report\n\tn150-candidate-report","minimum report utilities")
start=s.index("SYSTEM_ADD_ONS_ACCELERANTS =")
end=s.index("SYSTEM_ADD_ONS_TRANSLATORS",start)
block=s[start:end]
block=once(r"^(\s*)vesa\.accelerant\s*$",block,
    r"\1vesa.accelerant\n\t\tintel_extreme.accelerant\n\t\tintel_extreme_n150.accelerant",
    "minimum RC2 accelerants")
s=s[:start]+block+s[end:]
start=s.index("SYSTEM_ADD_ONS_DRIVERS_GRAPHICS =")
end=s.index("SYSTEM_ADD_ONS_DRIVERS_MIDI",start)
block=s[start:end]
block=once(r"^(\s*)vesa\s*$",block,r"\1vesa\n\t\tintel_extreme",
    "minimum candidate selector placeholder")
s=s[:start]+block+s[end:]

# Verify the app_server before the separate desktop staging step.
server_start=s.index("SYSTEM_SERVERS =")
server_end=s.index("\n]",server_start)
servers=s[server_start:server_end]
if not re.search(r"(?m)^\s*app_server\s*$",servers):
    raise SystemExit("stock minimum app_server must remain enabled")

boot=os/"data/config/boot/UserBootscript"
bs=boot.read_text()
if "CP37D_BCS0_CAPTURE_BEGIN" in bs:
    raise SystemExit("BCS0 capture already staged")
bs=bs.rstrip()+"\n\n"+capture+"\n"

launch=os/"data/launch/user"
ls=launch.read_text()
launch_event_pattern = r"(?m)^[ \t]*on initial_volumes_mounted[ \t]*$"
initial_event_count = len(re.findall(launch_event_pattern, ls))
ls=once(r"(?m)^([ \t]*)(launch /bin/sh ~/config/settings/boot/UserBootscript)\s*$",
    ls,r"\1\2\n\1on initial_volumes_mounted","UserBootscript launch hook")
if len(re.findall(launch_event_pattern, ls)) != initial_event_count + 1:
    raise SystemExit("UserBootscript hook did not add exactly one launch event")
user_boot = re.search(r"(?ms)^[ \t]*job user-bootscript[ \t]*\{\n(.*?)^[ \t]*\}", ls)
if not user_boot:
    raise SystemExit("user-bootscript job stanza is missing")
user_boot_body = user_boot.group(1)
if len(re.findall(launch_event_pattern, user_boot_body)) != 1:
    raise SystemExit("user-bootscript must contain exactly one initial_volumes_mounted event")
if not re.search(r"(?m)^[ \t]*launch /bin/sh ~/config/settings/boot/UserBootscript[ \t]*\n[ \t]*on initial_volumes_mounted[ \t]*$", user_boot_body):
    raise SystemExit("invalid UserBootscript launch condition")

packages=os/"build/jam/packages/Haiku"
p=packages.read_text()
# The pinned Intel aperture backend matches 461c:46d4 and its
# intel_create_aperture() fills the GGTT after the stolen range. Keep
# the bus manager required by driver.cpp. Exclude only the independent
# writer in this disposable BCS0 package.
gart = "AddFilesToPackage add-ons kernel busses agp_gart :\n\t<agp_gart>intel@x86,x86_64\n\t;\n"
if p.count(gart)!=1 or p.count("<agp_gart>intel")!=1:
    raise SystemExit("unexpected Intel aperture backend package layout")
p=p.replace(gart,"")
generic=re.search(r"(?m)^AddFilesToPackage add-ons kernel generic :\s*$",p)
if not generic: raise SystemExit("Haiku generic kernel package anchor missing")
for name in ("n150_offscreen_review","n150_display_owner","n150_platform_46d4_contract"):
    if re.search(r"(?m)^\s*"+re.escape(name)+r"\s*$",p):
        raise SystemExit(f"duplicate package entry: {name}")
p=p[:generic.end()]+"\n\tn150_offscreen_review\n\tn150_display_owner\n\tn150_platform_46d4_contract"+p[generic.end():]
misc=re.search(r"(?m)^AddDriversToPackage misc :\s*$",p)
if not misc: raise SystemExit("Haiku misc driver package anchor missing")
if re.search(r"(?m)^\s*<driver>n150_run002\s*$",p):
    raise SystemExit("duplicate n150_run002 package entry")
p=p[:misc.end()]+"\n\t<driver>n150_run002"+p[misc.end():]
if re.search(r"(?i)n150[_-](?:render|buffer|media)|NativeRenderAdapter|N150RenderAdapter|BufferLabDriver|Run002Rcs|PinnedRcsMemory|NativeRcsGgtt",p):
    raise SystemExit("renderer/RCS/laboratory package payload found")

config_path=os/"build/jam/UserBuildConfig"
if config_path.exists(): raise SystemExit("UserBuildConfig already exists")
rev=environ.get("CP37D_HAIKU_REVISION","")
if not rev:
    import subprocess
    rev=subprocess.check_output(
        ["git","-C",str(os),"describe","--tags","--match=hrev*","--abbrev=1"],text=True
    ).strip()
rev=re.sub(r"-g[0-9a-f]*$","",rev).replace("-","+")
if not re.fullmatch(r"hrev[0-9]+(?:\+[0-9]+)?",rev):
    raise SystemExit(f"unexpected RenkuOS revision: {rev}")
if config.count('HAIKU_IMAGE_LABEL = "N150CandidateLab"') != 1:
    raise SystemExit("BCS0 image config must define N150CandidateLab exactly once")
config_path.write_text(config+f'\nHAIKU_REVISION = "{rev}" ;\nRENKUOS_BUILD = "N150BCS0" ;\n')
minimum.write_text(s)
packages.write_text(p)
boot.write_text(bs)
launch.write_text(ls)
PY

bash "$run/boot/stage-live-media.sh" "$os"
test -s "$os/build/jam/UserBuildConfig"
grep -Fxc 'HAIKU_IMAGE_LABEL = "N150CandidateLab" ;' "$os/build/jam/UserBuildConfig" | grep -qx 1
test "$(grep -Ec '^[[:space:]]*n150_offscreen_review[[:space:]]*$' "$os/build/jam/packages/Haiku")" -eq 1
test "$(grep -Ec '^[[:space:]]*n150_display_owner[[:space:]]*$' "$os/build/jam/packages/Haiku")" -eq 1
test "$(grep -Ec '^[[:space:]]*n150_platform_46d4_contract[[:space:]]*$' "$os/build/jam/packages/Haiku")" -eq 1
test "$(grep -Ec '^[[:space:]]*<driver>n150_run002[[:space:]]*$' "$os/build/jam/packages/Haiku")" -eq 1
python3 -B "$run/boot/check-image-inputs-bcs0.py" "$os"

cat >"$os/.cp37d-bcs0-image-stage" <<EOF
CP37D_BCS0_IMAGE_STAGE=1
RENKUOS_SOURCE=$pin
IMAGE_TARGET=@minimum-anyboot
IMAGE_LABEL=N150CandidateLab
MINIMUM_APP_SERVER=PRESERVED
REPORT_UTILITIES=2
BCS0_MODULES=3
BUFFERLAB=excluded
OPENGL=excluded
CODEC=ffmpeg6_cpu
MEDIAPLAYER=included
MEDIA_ACCELERATION=excluded
STOCK_RUNTIME_KITS=4
EOF
printf 'CP37D_BCS0_IMAGE_STAGING=PASS\nIMAGE_LABEL=N150CandidateLab\n'
