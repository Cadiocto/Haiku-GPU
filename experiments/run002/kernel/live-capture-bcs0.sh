# CP37D_BCS0_CAPTURE_BEGIN
# Read-only report capture; this path never starts a hardware exercise.
if [ -x /system/bin/n150-report ] && [ -x /system/bin/n150-candidate-report ] \
	&& [ -d /boot/home/Desktop ]; then
	(
		n150_route_context() (
			# CP37D_ROUTE_BEGIN
			# Passive context only. No driver device, report utility, PCI or MMIO access.
			printf '%s\n' 'format=renku_route_1' 'scope=observations_only'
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
			logdir=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
			if [ -n "$logdir" ] && [ -f "$logdir/syslog" ] && [ -r "$logdir/syslog" ]; then
				printf '%s\n' 'syslog=readable' 'syslog_scope=unverified_boot'
				while IFS= read -r line; do
					case "$line" in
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
				done <"$logdir/syslog"
			else
				printf '%s\n' 'syslog=unavailable'
			fi
			printf '%s\n' 'route_context=end'
			# CP37D_ROUTE_END
		)
		umask 077
		report=/boot/home/Desktop/.renku-n150-bcs0.$$
		probe_status=127
		candidate_status=127
		if (set -C; : >"$report") 2>/dev/null; then
			/system/bin/n150-report >"$report" 2>&1
			probe_status=$?
			unset N150_OBSERVE_LEDGER
			if [ "$probe_status" -eq 0 ]; then
				while IFS= read -r line; do
					case "$line" in
						'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0')
							export N150_OBSERVE_LEDGER=1 ;;
					esac
				done <"$report"
			fi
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
			if [ "${N150_OBSERVE_LEDGER:-0}" = 1 ]; then
				trace=/boot/home/Desktop/.renku-n150-route.$$
				if (set -C; : >"$trace") 2>/dev/null; then
					n150_route_context >"$trace" && /bin/mv -f "$trace" /boot/home/Desktop/RENKU-N150-ROUTE.txt
				fi
			fi
		fi
	) &
fi
# CP37D_BCS0_CAPTURE_END
