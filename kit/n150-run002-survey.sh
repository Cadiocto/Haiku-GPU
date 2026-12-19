#!/bin/bash
# SPDX-License-Identifier: MIT
# Read-only; no device opens, ioctl, installation, or privilege changes.
set -u
export LC_ALL=C

printf '%s\n' 'RENKU-N150-RUN002 • read-only preflight'
uname -a
printf '\n%s\n' '--- Graphics and render nodes (metadata only) ---'
for base in /dev/graphics /dev/gpu; do
	if [[ ! -d "$base" ]]; then
		printf '%s: absent or inaccessible\n' "$base"
		continue
	fi
	printf '%s\n' "$base"
	find "$base" -maxdepth 2 -print 2>&1
done

printf '\n%s\n' '--- Current screen mode (nominal, not measured refresh) ---'
if command -v screenmode >/dev/null 2>&1; then
	screenmode 2>&1
	screenmode --get-rotation 2>&1
else
	printf '%s\n' 'screenmode unavailable'
fi

printf '\n%s\n' '--- Current app_server kernel images, if exposed ---'
if command -v listimage >/dev/null 2>&1; then
	listimage app_server 2>&1 | grep -Ei 'app_server|accelerant|software pipe|iris|usage' || true
else
	printf '%s\n' 'listimage unavailable'
fi

printf '\n%s\n' '--- Display / compositor / DMA log hints (not tied to a session) ---'
if [[ -r /var/log/syslog ]]; then
	grep -Ei 'app_server: desktop is .*composited|app_server: compositor paced by|N150: .*surfaceMatch|preserved Intel scanout|\b(DMAR|IOMMU|VT-d)\b' /var/log/syslog | tail -n 60
else
	printf '%s\n' '/var/log/syslog unavailable'
fi
printf '\n%s\n' 'Current compositor/pacing: UNKNOWN without session attribution.'
printf '%s\n' 'DMA mode: UNKNOWN without a trusted runtime check; absence of log lines is not proof.'
printf '%s\n' 'Retrace timeout or a pacing log line is not evidence of physical vblank.'
