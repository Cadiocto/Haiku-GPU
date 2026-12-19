# SPDX-License-Identifier: MIT
# Appended only to the separate RUN002 diagnostic image's UserBootscript.
# Never add this to the installed RC2 volume.
if [ -x /system/bin/n150-report ] && [ -d /boot/home/Desktop ]; then
	(
		umask 077
		report=$(mktemp /boot/home/Desktop/.renku-n150-run002.XXXXXX) || exit 1
		if /system/bin/n150-report >"$report" 2>&1; then
			printf 'capture=complete\n' >>"$report"
		else
			printf 'capture=failed (no acceleration test ran)\n' >>"$report"
		fi
		mv -f "$report" /boot/home/Desktop/RENKU-N150-RUN002.txt
	) &
fi
