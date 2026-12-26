# CP37D_BCS0_CAPTURE_BEGIN
# Read-only report capture; this path never starts a hardware exercise.
if [ -x /system/bin/n150-report ] && [ -x /system/bin/n150-candidate-report ] \
	&& [ -d /boot/home/Desktop ]; then
	(
		umask 077
		set -f
		# Whitelist the fixed, address-free preparation schema. Ignore a
		# truncated, translated, extended or otherwise unrecognised record.
		n150_prepare_summary() (
			LC_ALL=C
			[ "${#1}" -le 256 ] || return 1
			IFS=' '
			set -- $1
			[ "$#" -eq 10 ] || return 1
			row=prepare
			for key in reason preflight ggtt checked zero occupied unstable unavailable longest metadata; do
				case "$1" in "$key="*) value=${1#*=} ;; *) return 1 ;; esac
				case "$key" in
					reason|preflight|ggtt)
						case "$value" in ''|*[!a-z_0-9]*|*0x*|[0-9]*) return 1 ;; esac
						[ "${#value}" -le 48 ] || return 1 ;;
					*)
						case "$value" in ''|*[!0-9]*|0?*) return 1 ;; esac
						[ "${#value}" -le 3 ] && [ "$value" -le 512 ] || return 1
						case "$key" in
							checked) checked=$value ;;
							zero) zero=$value ;;
							occupied) occupied=$value ;;
							unstable) unstable=$value ;;
							unavailable) unavailable=$value ;;
							longest) [ "$value" -le "$zero" ] || return 1 ;;
							metadata) [ "$value" -le "$occupied" ] || return 1 ;;
						esac ;;
				esac
				row="$row $key=$value"
				shift
			done
			# One window's counters only. Never sum across skipped windows.
			[ "$((zero + occupied + unstable + unavailable))" -eq "$checked" ] || return 1
			printf '%s\n' "$row"
		)
		# These public indices describe one observation, never a lease.
		# Whitelist the kernel format before testing any numeric relationship.
		n150_windows_summary() (
			LC_ALL=C
			[ "${#1}" -le 128 ] || return 1
			IFS=' '
			input=$1
			set -- $input
			[ "$#" -eq 6 ] || return 1
			allowed=${1#allowed=} tried=${2#tried=} first=${3#first=}
			selected=${4#selected=} skip=${5#skip=} reserve=${6#reserve=}
			row="allowed=$allowed tried=$tried first=$first selected=$selected skip=$skip reserve=$reserve"
			[ "$input" = "$row" ] || return 1
			case "$allowed:$tried" in [0-8]:[0-8]) ;; *) return 1 ;; esac
			[ "$tried" -le "$allowed" ] || return 1
			for index in "$first" "$selected"; do
				case "$index" in
					none) ;;
					[1-9]|[1-9][0-9]|[1-9][0-9][0-9]) [ "$index" -le 511 ] || return 1 ;;
					*) return 1 ;;
				esac
			done
			case "$skip" in
				no_context|no_extras|protected) [ "$tried" -gt 0 ] || return 1 ;;
				none|no_grant|stale|deadline|map_failed|unavailable|unstable|engine|denied|invalid|cleanup)
					[ "$tried" -le 1 ] || return 1 ;;
				*) return 1 ;;
			esac
			if [ "$tried" -eq 0 ]; then
				[ "$first" = none ] || return 1
			else
				[ "$first" != none ] || return 1
			fi
			if [ "$selected" = none ]; then
				case "$reserve" in none|denied) ;; *) return 1 ;; esac
				[ "$skip" != none ] || [ "$tried:$reserve" = 0:none ] || return 1
			else
				case "$reserve" in held|released|retained) ;; *) return 1 ;; esac
				if [ "$tried" -eq 1 ]; then
					[ "$selected:$skip" = "$first:none" ] || return 1
				else
					[ "$tried" -gt 1 ] && [ "$selected" != "$first" ] || return 1
				fi
			fi
			printf 'windows %s\n' "$row"
		)
		# Passive context only. Reject opaque or extended syslog text.
		n150_trace_summary() (
			[ "${#2}" -le 208 ] || return 1
			row=$1
			IFS=' '
			set -- $2
			case "$row:$#" in
				timing:6) fields='start_us prepare_us submit_us poll_us return_us budget_us' ;;
				capture:3) fields='read put failed_puts' ;;
				*) return 1 ;;
			esac
			for key in $fields; do
				case "$1" in "$key="*) value=${1#*=} ;; *) return 1 ;; esac
				case "$key" in
					failed_puts) case "$value" in [0-9a-f][0-9a-f]) ;; *) return 1 ;; esac ;;
					read|put)
						case "${value#-}" in ''|*[!0-9]*) return 1 ;; esac
						[ "${#value}" -le 11 ] || return 1 ;;
					budget_us) [ "$value" = 90000 ] || return 1 ;;
					*) case "$value" in ''|*[!0-9]*) return 1 ;; esac
						[ "${#value}" -le 20 ] || return 1 ;;
				esac
				row="$row $key=$value"
				shift
			done
			printf '%s\n' "$row"
		)
		n150_route_context() (
			# CP37D_ROUTE_BEGIN
			# Passive context only. No driver device, report utility, PCI or MMIO access.
			printf '%s\n' 'format=renku_route_2' 'scope=observations_only'
			# listimage prints addresses and other teams. Keep only known image names
			# under a matching team heading. No match is inconclusive.
			if [ -x /system/bin/listimage ]; then
				/system/bin/listimage app_server 2>/dev/null | (
					app=0
					seen=0
					while IFS= read -r line; do
						case "$line" in
							TEAM*' (/system/servers/app_server'*|TEAM*' (/boot/system/servers/app_server'*|TEAM*' (app_server'*)
								app=1 ;;
							TEAM*|'KERNEL TEAM:'*) app=0 ;;
						esac
						[ "$app" -eq 1 ] || continue
						case "$line" in
							*/intel_extreme_n150.accelerant) image=intel_extreme_n150 ;;
							*/intel_extreme.accelerant) image=intel_extreme ;;
							*/framebuffer.accelerant) image=framebuffer ;;
							*/vesa.accelerant) image=vesa ;;
							*) continue ;;
						esac
						printf 'app_server_image=%s\n' "$image"
						seen=1
					done
					[ "$seen" -eq 1 ] || printf '%s\n' 'app_server_image=unknown'
				)
			else
				printf '%s\n' 'app_server_image=unknown'
			fi
			# The kernel and log daemon finish independently. Re-read only the log,
			# never the device. Missing markers and a nonzero return are distinct.
			poll=0
			while :; do
				logdir=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
				if [ -n "$logdir" ] && [ -f "$logdir/syslog" ] && [ -r "$logdir/syslog" ]; then
					finished=0 prepared=0 terminal=0 timing=0 windows=0
					while IFS= read -r line; do
						case "$line" in
							*'n150_final outcome='*) terminal=1 ;;
							*'n150_timing start_us='*)
								n150_trace_summary timing "${line##*n150_timing }" >/dev/null && timing=1 ;;
							*'n150_windows allowed='*)
								n150_windows_summary "${line#*n150_windows }" >/dev/null && windows=1 ;;
							*'n150_prepare reason='*)
								n150_prepare_summary "${line##*n150_prepare }" >/dev/null && prepared=1 ;;
							*'n150_route stage=exercise_return status='*)
								status=${line##* status=}
								case "${status#-}" in ''|*[!0-9]*) continue ;; esac
								[ "${#status}" -le 11 ] && finished=1 ;;
						esac
					done <"$logdir/syslog"
					[ "$finished:$terminal:$prepared:$timing:$windows" != 1:1:1:1:1 ] || break
				fi
				[ "$poll" -lt 3 ] || break
				sleep 1 2>/dev/null || break
				poll=$((poll + 1))
			done
			final=missing
			returned=missing
			windows=missing
			if [ -n "$logdir" ] && [ -f "$logdir/syslog" ] && [ -r "$logdir/syslog" ]; then
				printf '%s\n' 'syslog=readable' 'syslog_scope=unverified_boot'
				while IFS= read -r line; do
					case "$line" in
						*'n150_final outcome='*)
							# Log values are not a second candidate ledger. Keep a
							# presence flag only. Do not copy opaque kernel messages.
							final=seen ;;
						*'n150_timing start_us='*)
							n150_trace_summary timing "${line##*n150_timing }" || continue ;;
						*'n150_windows allowed='*)
							observation=$(n150_windows_summary "${line#*n150_windows }") || continue
							# The log may contain multiple boots. Do not select one
							# or combine their counters into a synthetic report.
							if [ "$windows" = missing ]; then
								windows=seen
								window_row=$observation
							else
								windows=ambiguous
							fi ;;
						*'n150_capture read='*)
							n150_trace_summary capture "${line##*n150_capture }" || continue ;;
						*'n150_platform_final '*) printf '%s\n' 'platform_marker=seen' ;;
						*'n150_cache_final '*) printf '%s\n' 'cache_marker=seen' ;;
						*'n150_prepare reason='*)
							n150_prepare_summary "${line##*n150_prepare }" || continue ;;
						*'n150_route stage=exercise_enter') printf '%s\n' 'route=exercise_enter' ;;
						*'n150_route stage='*' status='*)
							item="${line##*n150_route stage=}"
							stage="${item%% status=*}"
							value="${item#* status=}"
							case "$stage" in
								busy|owner_module|pci_reserve|n150_open|attach|detach|panel_delete|pci_release|exercise_module|exercise_return) ;;
								*) continue ;;
							esac
							number="${value#-}"
							case "$number" in ''|*[!0-9]*) continue ;; esac
							[ "${#number}" -le 10 ] || continue
							if [ "$stage" = exercise_return ]; then
								if [ "$value" = 0 ]; then returned=ok; else returned=nonzero; fi
							fi
							printf 'route=%s status=%s\n' "$stage" "$value" ;;
						*'intel_extreme:'*'init_hardware()'*) printf '%s\n' 'intel=init_hardware' ;;
						*'intel_extreme:'*'init_driver()'*) case "$line" in *'uninit_driver()'*) printf '%s\n' 'intel=uninit_driver' ;; *) printf '%s\n' 'intel=init_driver' ;; esac ;;
						*'intel_extreme:'*'Intel gfx deviceID: 0x46d4'*) printf '%s\n' 'intel=matched_46d4' ;;
						*'intel_extreme:'*'AGP GART module unavailable'*) printf '%s\n' 'intel=gart_unavailable' ;;
						*'intel_extreme:'*'pci module unavailable'*) printf '%s\n' 'intel=pci_unavailable' ;;
						*'intel_extreme:'*'publish_devices()'*) printf '%s\n' 'intel=publish_devices' ;;
						*'intel_extreme:'*'device_open: initialization failed!'*) printf '%s\n' 'intel=open_failed' ;;
						*'intel_extreme:'*'device_open('*) printf '%s\n' 'intel=device_open' ;;
						*'intel_extreme:'*'N150: no valid boot framebuffer record'*) printf '%s\n' 'intel=no_boot_fb' ;;
						*'intel_extreme:'*'N150: GOP '*) printf '%s\n' 'intel=gop' ;;
						*'intel_extreme:'*'N150: unsupported boot layout'*) printf '%s\n' 'intel=layout_rejected' ;;
						*'intel_extreme:'*'N150: boot mapping missing'*) printf '%s\n' 'intel=boot_area_rejected' ;;
						*'intel_extreme:'*'N150: no unique compatible'*) printf '%s\n' 'intel=plane_rejected' ;;
						*'intel_extreme:'*'N150: preserved Intel scanout'*) printf '%s\n' 'intel=scanout_mapped' ;;
					esac
				done <"$logdir/syslog" || return 1
			else
				final=unavailable
				returned=unavailable
				windows=unavailable
				printf '%s\n' 'syslog=unavailable'
			fi
			if [ "$windows" = seen ]; then printf '%s\n' "$window_row" || return 1; fi
			printf 'windows_marker=%s\n' "$windows" || return 1
			printf 'route_polls=%u\nexercise_return_marker=%s\nfinal_marker=%s\n' \
				"$((poll + 1))" "$returned" "$final" || return 1
			printf '%s\n' 'route_context=end'
			# CP37D_ROUTE_END
		)
		desktop=/boot/home/Desktop
		report=$desktop/.renku-n150-bcs0
		result=$desktop/RENKU-N150-RUN002.txt
		early=$desktop/RENKU-N150-EARLY.txt
		# Reserve the name before either open. A second boot-hook invocation
		# cannot overwrite a final report or repeat an in-progress observation.
		[ ! -e "$result" ] && [ ! -L "$result" ] || exit 1
		(set -C; : >"$report") 2>/dev/null || exit 1
		[ ! -e "$result" ] && [ ! -L "$result" ] || exit 1
		unset N150_OBSERVE_LEDGER N150_EARLY_FD N150_ALLOW_LEGACY_REPORT
		probe_status=0
		/system/bin/n150-report >>"$report" 2>&1 || probe_status=$?
		if [ "$probe_status" -eq 0 ]; then
			while IFS= read -r line; do
				case "$line" in
					'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0')
						export N150_OBSERVE_LEDGER=1 ;;
				esac
			done <"$report"
		fi
		n150_early() (
			printf 'capture_stage=early\nn150_report_exit=%u\n' "$probe_status" || exit 1
			while IFS= read -r line; do
				printf '%s\n' "$line" || exit 1
			done <"$report"
		)
		# Do not call the candidate twice. Descriptor 3 receives the initial
		# sample immediately, before the independent wait for a terminal state.
		n150_candidate() {
			/system/bin/n150-candidate-report >>"$report" 2>&1
		}
		candidate_status=0
		early_status=not_requested
		if [ "${N150_OBSERVE_LEDGER:-0}" = 1 ] || [ "$probe_status" -ne 0 ]; then
			early_status=unavailable
			if (set -C; n150_early >"$early") 2>/dev/null; then
				export N150_EARLY_FD=3
				n150_candidate 3>>"$early" || candidate_status=$?
				while IFS= read -r line; do
					case "$line" in
						candidate_early=*) early_status=recorded ;;
					esac
				done <"$early"
			else
				n150_candidate || candidate_status=$?
			fi
		else
			# Foreign-GPU negative control retains its exact wire grammar.
			n150_candidate || candidate_status=$?
		fi
		# Confirm that all expected output was actually written. A successful
		# process exit does not cover ENOSPC in the shell's own output.
		header=0 ledger=0 cache=0
		while IFS= read -r line; do
			case "$line" in
				'RENKU-N150 RUN002 read-only report v5') header=$((header + 1)) ;;
				'candidate_execution='*) ledger=$((ledger + 1)) ;;
				'cache_policy_v4=valid '*) cache=$((cache + 1)) ;;
			esac
		done <"$report" || exit 1
		if [ "$early_status" != not_requested ]; then
			printf 'capture_stage=final early=%s\n' "$early_status" >>"$report" || exit 1
		fi
		printf 'n150_report_exit=%u\ncandidate_report_exit=%u\n' \
			"$probe_status" "$candidate_status" >>"$report" || exit 1
		if [ "$probe_status" -eq 0 ] && [ "$candidate_status" -eq 0 ] \
			&& [ "$early_status" != unavailable ] && [ "$header:$ledger:$cache" = 1:1:1 ]; then
			printf 'capture=complete\n' >>"$report" || exit 1
		else
			printf 'capture=failed (diagnostics incomplete; no command is implied)\n' >>"$report" || exit 1
		fi
		/bin/mv -f "$report" "$result" || exit 1
		# ROUTE is best effort. Never replace or downgrade the final ledger.
		if [ "${N150_OBSERVE_LEDGER:-0}" = 1 ] || [ "$probe_status" -ne 0 ]; then
			trace=$desktop/.renku-n150-route.$$
			(set -C; n150_route_context >"$trace") \
				&& /bin/mv -f "$trace" "$desktop/RENKU-N150-ROUTE.txt"
		fi
	) &
fi
# CP37D_BCS0_CAPTURE_END
