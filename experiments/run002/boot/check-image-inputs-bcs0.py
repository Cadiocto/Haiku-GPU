#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the staged manifests, not the source of the staging program."""
from hashlib import sha256
from pathlib import Path
from minimum_live import LIBS, STAGED
import re
import sys

root = Path(sys.argv[1])
jam = root / "build/jam"
minimum = (jam / "images/definitions/minimum").read_text()
package = (jam / "packages/Haiku").read_text()
if (minimum.count("agp_gart@x86,x86_64") != 1
        or package.count("AddFilesToPackage add-ons kernel bus_managers : $(SYSTEM_ADD_ONS_BUS_MANAGERS) ;") != 1
        or "busses agp_gart" in package or "<agp_gart>" in package):
    raise SystemExit("unexpected AGP manager or competing GGTT backend")
for name in ("app_server", "intel_extreme.accelerant", "intel_extreme_n150.accelerant",
             "n150-report", "n150-candidate-report", "intel_extreme"):
    if len(re.findall(r"(?m)^[ \t]*" + re.escape(name) + r"[ \t]*$", minimum)) != 1:
        raise SystemExit("expected one staged minimum member: " + name)
for path in ("N150RenderAdapter.cpp", "N150RenderAdapter.h"):
    if (root / "src/servers/app/drawing" / path).exists():
        raise SystemExit("unexpected renderer adapter: " + path)
for name, digest in STAGED.items():
    if sha256((root / name).read_bytes()).hexdigest() != digest:
        raise SystemExit("unexpected staged minimum content: " + name)
libs = minimum.split("rule HaikuImageGetSystemLibs\n{", 1)[1].split("\n}", 1)[0]
for name in LIBS:
    line = "\t\t\t" + name + "\n"
    if libs.count(line) != 1:
        raise SystemExit("missing required stock runtime: " + name)
    # Only exempt this one exact declaration, then check the full manifests.
    minimum = minimum.replace(line, "", 1)
forbidden = re.compile(
    r"n150[_-](?:render|buffer|media|gl-probe|codecs)|NativeRenderAdapter|"
    r"lib(?:game|media|mail|screensaver|GL)\.so|N150RenderAdapter|BufferLabDriver|Run002Rcs|PinnedRcsMemory|NativeRcsGgtt",
    re.IGNORECASE)
for doc in (minimum, package):
    match = forbidden.search(doc)
    if match:
        raise SystemExit("unrelated BCS0 payload: " + match.group(0))
print("BCS0_IMAGE_MEMBERSHIP=PASS")
