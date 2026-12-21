# CP37D_BCS0_CAPTURE_BEGIN
# Read-only report capture only. CandidateBootExercise is entered exclusively
# by the exact-board candidate driver's successful panel-owner attach.
if [ -x /system/bin/n150-report ] && [ -x /system/bin/n150-candidate-report ] \
	&& [ -d /boot/home/Desktop ]; then
	(
		umask 077
		report=/boot/home/Desktop/.renku-n150-bcs0.$$
		probe_status=127
		candidate_status=127
		if (set -C; : >"$report") 2>/dev/null; then
			/system/bin/n150-report >"$report" 2>&1
			probe_status=$?
			/system/bin/n150-candidate-report >>"$report" 2>&1
			candidate_status=$?
			printf 'n150_report_exit=%u\ncandidate_report_exit=%u\n' \
				"$probe_status" "$candidate_status" >>"$report"
			if [ "$probe_status" -eq 0 ] && [ "$candidate_status" -eq 0 ]; then
				printf 'capture=complete\n' >>"$report"
			else
				printf 'capture=failed (diagnostics incomplete; no command is implied)\n' >>"$report"
			fi
			/bin/mv -f "$report" /boot/home/Desktop/RENKU-N150-RUN002.txt
		fi
	) &
fi
# CP37D_BCS0_CAPTURE_END
