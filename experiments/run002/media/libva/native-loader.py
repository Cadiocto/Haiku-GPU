#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Restrict *only* the native N150 frontend's driver name and search path."""
from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_text()
def replace(a,b):
    global s
    if s.count(a) != 1:
        raise SystemExit("unexpected libva loader source: " + a)
    s=s.replace(a,b)
replace('#include "va_internal.h"','#include "va_internal.h"\n#include "va_renku.h"')
replace("    if (geteuid() == getuid())\n        /* don't allow setuid apps",
        "    if (ctx->display_type != VA_DISPLAY_RENKU_N150 && geteuid() == getuid())\n        /* don't allow setuid apps")
replace('    if (strlen(driver_name) == 0', '''    if (ctx->display_type == VA_DISPLAY_RENKU_N150)
        return VA_STATUS_ERROR_INVALID_PARAMETER;
    if (strlen(driver_name) == 0''')
replace('    if (vaStatus != VA_STATUS_SUCCESS) {\n        /* Print and error yet continue, as per the above ordering note */', '''    if (vaStatus != VA_STATUS_SUCCESS) {
        if (CTX(dpy)->display_type == VA_DISPLAY_RENKU_N150)
            return vaStatus; /* cannot override stale kernel capabilities */
        /* Print and error yet continue, as per the above ordering note */''')
replace('    if ((ctx->override_driver_name) || (driver_name_env && (geteuid() == getuid()))) {', '''    if (ctx->display_type != VA_DISPLAY_RENKU_N150
        && ((ctx->override_driver_name) || (driver_name_env && (geteuid() == getuid())))) {''')
# Upstream has already dropped the DSO and the vtable on a failed
# terminate. Close our owned fd as well and propagate the first error.
replace("    if (VA_STATUS_SUCCESS == vaStatus)\n        pDisplayContext->vaDestroy(pDisplayContext);",
        "    if (VA_STATUS_SUCCESS == vaStatus || old_ctx->display_type == VA_DISPLAY_RENKU_N150)\n        pDisplayContext->vaDestroy(pDisplayContext);")
p.write_text(s)
