# CP37D_BCS0_CAPTURE_BEGIN
# Read-only report capture; this path never starts a hardware exercise.
if [ -x /system/bin/n150-report ] && [ -x /system/bin/n150-candidate-report ] \
	&& [ -d /boot/home/Desktop ]; then
	(
		umask 077
		LC_ALL=C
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
						[ "${#value}" -le 48 ] || return 1
						case "$key" in
							ggtt) ggtt=$value ;;
							preflight) case "$value" in
								range|not_run|invalid|ready|no_owner|unsupported_device|dmar_unavailable|drhd_unresolved|translation|dma_ownership|scanout|ggtt|bcs_context|power_cache|retirement) ;;
								*) return 1 ;;
							esac ;;
							reason) case "$value" in
								range|ready|not_run|prepare_clock|submit_clock|shutdown|publication_uncertain|submit_cancelled|busy|unclassified|preflight|live_scanout|authority|memory_policy|private_pat) ;;
								stale_grant|search_deadline|no_grant|grant_invalid|unmap_failed|grant_bounds|map_failed|discover|claim_denied|plan_ggtt) ;;
								blt_request|native_color_fill|pair_shape|broker_ownership|ticket_exhausted|nonce_collision|allocate_pinned|pin_area|map_pinned|private_ppgtt) ;;
								stage_pixels|csb_arm|ring_pack|dma_before_stage|cpu_sync|reserve_stage|dma_after_stage|stage_entry|stage_grant|stage_ownership|stage_context) ;;
								prepare_engine|bind_engine|return_contract|submit_client|dispatch_refused|prepare_enter|prepare_leave|session_not_ready|submit_enter|submit_not_ready) ;;
								pte_bind|pte_descriptor|pte_load|pte_original|pte_owner|pte_postload|pte_restore|pte_retirement) ;;
								*) return 1 ;;
							esac ;;
						esac ;;
					*)
						case "$value" in ''|*[!0-9]*|0?*) return 1 ;; esac
						[ "${#value}" -le 3 ] && [ "$value" -le 512 ] || return 1
						case "$key" in
							checked) checked=$value ;;
							zero) zero=$value ;;
							occupied) occupied=$value ;;
							unstable) unstable=$value ;;
							unavailable) unavailable=$value ;;
							longest) longest=$value; [ "$longest" -le "$zero" ] || return 1 ;;
							metadata) meta=$value; [ "$value" -le "$occupied" ] || return 1 ;;
						esac ;;
				esac
				row="$row $key=$value"
				shift
			done
			# One window's counters only. Never sum across skipped windows.
			[ "$((zero + occupied + unstable + unavailable))" -eq "$checked" ] || return 1
			# The first unstable or unavailable word stops discovery.
			[ "$zero" -le "$(((occupied + 1) * longest))" ] || return 1
			case "$ggtt" in
				not_run|invalid|bounds|engine_unavailable_before|engine_changing_before|engine_busy_before)
					[ "$checked" = 0 ] || return 1 ;;
				pte_unavailable) [ "$unavailable:$unstable" = 1:0 ] || return 1 ;;
				pte_changing) [ "$unavailable:$unstable" = 0:1 ] || return 1 ;;
				owner_lost) [ "$unavailable:$unstable" = 0:0 ] || return 1 ;;
				ready|leased|no_context|no_extras|engine_unavailable_after|engine_changing_after|engine_busy_after)
					[ "$checked:$unavailable:$unstable" = 512:0:0 ] || return 1
					case "$ggtt" in
						leased) [ "$meta" -gt 0 ] && [ "$((zero+meta))" -ge 7 ] || return 1 ;;
                        ready) [ "$longest" -ge 4 ] && [ "$zero" -ge 7 ] || return 1 ;;
						no_context) [ "$longest" -lt 4 ] || return 1 ;;
						no_extras) [ "$longest" -ge 4 ] && [ "$zero" -lt 7 ] || return 1 ;;
					esac ;;
				*) return 1 ;;
			esac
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
			previous=0
			for key in $fields; do
				case "$1" in "$key="*) value=${1#*=} ;; *) return 1 ;; esac
				case "$key" in
					failed_puts) case "$value" in [0-9a-f][0-9a-f]) ;; *) return 1 ;; esac ;;
					read|put)
						case "${value#-}" in ''|*[!0-9]*) return 1 ;; esac
						[ "${#value}" -le 11 ] || return 1 ;;
					budget_us) [ "$value" = 90000 ] || return 1 ;;
					*) case "$value" in ''|*[!0-9]*|0?*) return 1 ;; esac
						[ "${#value}" -le 18 ] || return 1
						if [ "$value" != 0 ]; then
							[ "$value" -ge "$previous" ] || return 1
							previous=$value
						fi
						case "$key" in
							start_us) [ "$value" != 0 ] || return 1 ;;
							prepare_us) prepared=$value ;;
							submit_us) submitted=$value
								[ "$value" = 0 ] || [ "$prepared" != 0 ] || return 1 ;;
							poll_us) [ "$value" = 0 ] || [ "$submitted" != 0 ] || return 1 ;;
							return_us) [ "$prepared" = 0 ] || [ "$value" != 0 ] || return 1 ;;
						esac ;;
				esac
				row="$row $key=$value"
				shift
			done
			printf '%s\n' "$row"
		)
		# The kernel final row must match the CLI, but they may both
		# reproduce the same bad pair. Check verdicts before accepting GT.
		n150_job_results() (
			[ "$#" = 10 ] || return 1
			copy=${4#copy_status=} fill=${6#color_fill_status=}
			cr=${5#copy_result=} fr=${7#color_fill_result=}
			[ "$4 $5 $6 $7" = "copy_status=$copy copy_result=$cr color_fill_status=$fill color_fill_result=$fr" ] || return 1
			for pair in "$copy/$cr" "$fill/$fr"; do
				case "$pair" in
					8/0|9/[1-6]|[1-5]/1|12/1|0/[0-6]|1[01]/[0-6]) ;;
					*) return 1 ;;
				esac
			done
			case "$9:$execution" in
				verified_mask=0:*' verification=NONE'|verified_mask=[12]:*' verification=PARTIAL'|verified_mask=3:*' verification=COMPLETE') ;;
				*) return 1 ;;
			esac
			# CleanupPending (11) can hold raw pixel results. A raw
			# zero does not prove execution until the job returns 8.
			case "$8:$copy:$fill" in
				submitted_mask=3:8:8)
					# A final picture failure can revoke both verified bits.
					case "$1:$9" in
						candidate_execution=FAILED:verified_mask=0|candidate_execution=QUARANTINED:verified_mask=3|candidate_execution=HARDWARE_PASSED:verified_mask=3) ;;
						*) return 1 ;;
					esac ;;
				submitted_mask=3:8:9) [ "$9" = verified_mask=1 ] ;;
				submitted_mask=3:9:8) [ "$9" = verified_mask=2 ] ;;
				submitted_mask=3:9:9|submitted_mask=3:10:10|submitted_mask=3:11:11)
					[ "$9" = verified_mask=0 ] ;;
				submitted_mask=0:[89]:*) return 1 ;;
				submitted_mask=0:*) [ "$copy" = "$fill" ] && [ "$9" = verified_mask=0 ] ;;
				*) return 1 ;;
			esac
		)
		# Match the fixed-width GT field against the independent submission.
		# No numeric conversion of hex text or zero-prefixed decimal stages.
		n150_gt_valid() (
			[ "${#gt}" = 11 ] || return 1
			case "$gt" in *[!0-9a-f]*) return 1 ;; esac
			tag=${gt%????????}
			step=${tag#?}
			raw=${gt#???}
			case "$gt" in
				00000000000) [ "$sample:$attempt" = 0:0 ] || return 1 ;;
				*)
					case "$step" in 0[1-9]|1[0-8]) ;; *) return 1 ;; esac
					case "$raw" in
						ffffffff) kind=4 ;;
						*[02468ace]) kind=1 ;;
						*) if [ "$step" = 01 ]; then kind=2; else kind=3; fi ;;
					esac
					[ "$tag" = "$kind$step" ] || return 1 ;;
			esac
			case "$tag:$attempt" in
				[234]0?:1|[234]1[01]:1|?1[23]:0) return 1 ;;
			esac
			case "$sample:$tag" in
				1:[234]01|2:[234]0[1-7]) return 1 ;;
			esac
			# A failed cleanup prevents per-job verdicts. The subsequent
			# owner close can still fail after both checks are recorded.
			case "$claims:$tag:$stage:$1" in
				0:*|1:118:*|1:117:release:*|1:[34]18:release:candidate_execution=QUARANTINED) ;;
				*) return 1 ;;
			esac
			# A later GT observation must not overwrite an earlier,
			# independent failure. Match phases only for a GT first cause.
			if [ "$reason" = gt_fault ]; then
				case "$tag" in [01]*) return 1 ;; esac
				if [ "$mode:$stage" = leg_exec:admission ]; then [ "$step" = 09 ] || return 1; fi
				case "$stage:$step" in
					admission:0[1-9]|first_word:10|descriptor:10|before_load:1[01]) ;;
					posting:12|retirement:1[23]|park:14|detach:15|restore:16|release:1[78]) ;;
					*) return 1 ;;
				esac
			fi
			[ "$returned" != ok ] || [ "$tag" = 118 ]
		)
		# Fixed-width RESET_CTL. Kind 7 reports the independent GDRST word.
		n150_ctl_valid() (
			[ "${#ctl}" = 11 ] || return 1
			case "$ctl" in *[!0-9a-f]*) return 1 ;; esac
			tag=${ctl%????????}
			step=${tag#?}
			raw=${ctl#???}
			case "$ctl" in
				00000000000) [ "$sample:$attempt" = 0:0 ] || return 1 ;;
				*)
					case "$step" in 0[1-9]|1[0-8]) ;; *) return 1 ;; esac
					case "$tag:$raw" in
						7??:00000000) return 1 ;;
						7??:*|5??:00000000|60[3-6]:*[012389ab]) ;;
						4??:ffffffff) ;;
						???:ffffffff) return 1 ;;
						2??:*[4567cdef]|3??:*[139b]|1??:*[028a]|10[3-6]:*[139b]) ;;
						*) return 1 ;;
					esac ;;
			esac
			case "$tag:$attempt" in
				[2-7]0?:1|[2-7]1[01]:1|?1[23]:0) return 1 ;;
			esac
			case "$sample:$tag" in
				1:[2-7]01|2:[2-7]0[1-7]) return 1 ;;
			esac
			case "$claims:$tag:$stage:$1" in
				0:*|1:118:*|1:117:release:*|1:[2-7]18:release:candidate_execution=QUARANTINED) ;;
				*) return 1 ;;
			esac
			if [ "$mode:$reason" = leg_init:engine ]; then
				case "$tag" in [2-7]0[1-8]) ;; *) return 1 ;; esac
			fi
			[ "$returned" != ok ] || [ "$tag" = 118 ]
		)
		# Compare the read-only, session-bound snapshot with the terminal
		# kernel record. Whitelist both copies before printing anything.
		n150_submission_summary() (
			[ "${#1}" -le 200 ] || return 1
			[ "$submission_line" = "submission_v1=valid sid=$session $1" ] || return 1
			IFS=' '
			input=$1
			# The first call validates the CLI before syslog is available.
			# Only the kernel pass can cross-check the GT and RESET_CTL observations.
			gt=${2-} ctl=${3-}
			set -- $input
			[ "$#" = 16 ] || return 1
			mode=${1#mode=} init=${2#init_stop=} stage=${3#stage=} reason=${4#reason=}
			words=${5#words=} attempt=${6#attempt=} posted=${7#posted=} retired=${8#retired=}
			shift 8
			sampled=${1#sampled=} stop=${2#stop=} idle=${3#idle=} pte=${4#pte=}
			cancel=${5#cancel=} sq=${6#sq_restored=} ring=${7#ring=} binding=${8#binding=}
			row="mode=$mode init_stop=$init stage=$stage reason=$reason words=$words attempt=$attempt posted=$posted retired=$retired sampled=$sampled stop=$stop idle=$idle pte=$pte cancel=$cancel sq_restored=$sq ring=$ring binding=$binding"
			[ "$input" = "$row" ] || return 1
			case "$mode" in
				unknown) [ "$init" = 0 ] || return 1 ;;
				legacy|execlists) ;;
				leg_init|leg_exec|leg_ok0|leg_ok1) [ "$sampled" = 1 ] || return 1 ;;
				*) return 1 ;;
			esac
			case "$stage" in
				none) [ "$reason" = none ] || return 1 ;;
				admission|first_word|descriptor|before_load|load|posting|retirement|park|detach|restore|release)
					[ "$reason" != none ] || return 1 ;;
				*) return 1 ;;
			esac
			case "$reason" in
				none|legacy_unsupported|owner|clock|ring_valid|ring_start|ring_head|ring_tail|ring_control|ring_mode|ring_endpoint) ;;
				hwsp|csb|queue|active|unreadable|eir|esr|mode_changed|idle_lost|stopped|pte|binding|engine|no_receipt) ;;
				retire_failed|park_failed|detach_failed|restore_failed|release_failed|sq_busy|sq_changed|content|gt_fault) ;;
				*) return 1 ;;
			esac
			for flag in "$init" "$attempt" "$posted" "$retired" "$sampled" "$stop" "$idle" "$cancel" "$sq"; do
				case "$flag" in 0|1) ;; *) return 1 ;; esac
			done
			# Keep the full row for comparison, emission and the exact success
			# check. Only the leading digit belongs to the submission guard.
			fault=
			case "$binding" in
				[0-2]) ;;
				[0-2].*.*)
					fault=${binding#*.}
					case "${fault%%.*}" in capture|bind|detach|ggtt|vtd|resume|cache|free|activate) ;; *) return 1 ;; esac
					case "${fault#*.}" in image|hws|csb|sq|engine|pte|root|stop) ;; *) return 1 ;; esac
					binding=${binding%%.*} ;;
				*) return 1 ;;
			esac
			case "$words:$pte:$ring:$binding" in [0-4]:[0-7]/[0-7]:[0-2]:[0-2]) ;; *) return 1 ;; esac
			installed=${pte%/*} restored=${pte#*/}
			[ "$restored" -le "$installed" ] && [ "$posted" -le "$attempt" ] &&
				[ "$retired" -le "$posted" ] && [ "$stop" -le "$sampled" ] && [ "$idle" -le "$sampled" ] || return 1
			case "$mode" in
				execlists|leg_exec|leg_ok0|leg_ok1) [ "$words" = 0 ] || [ "$installed" = 7 ] || return 1 ;;
				*) [ "$words" = 0 ] || return 1 ;;
			esac
			[ "$attempt" = 0 ] || { [ "$words:$cancel" = 4:0 ] && [ "$sq" -le "$retired" ]; } || return 1
			[ "$cancel" = 0 ] || [ "$words" = 0 ] || [ "$sq" = 1 ] || return 1
			set -- $ledger_line
			case "$8:$9" in
				submitted_mask=0:verified_mask=0) [ "$retired" = 0 ] || return 1 ;;
				submitted_mask=3:verified_mask=[0-3])
					[ "$posted" = 1 ] && { [ "$9" = verified_mask=0 ] || [ "$retired" = 1 ]; } || return 1 ;;
				*) return 1 ;;
			esac
			claims=0
			case "$4:$6:$9" in
				copy_status=[89]:*|*:color_fill_status=[89]:*|*:*:verified_mask=[123])
					claims=1
					[ "$retired:$pte:$sq" = 1:7/7:1 ] || return 1
					case "$mode" in execlists|leg_ok0|leg_ok1) ;; *) return 1 ;; esac
					case "$stage" in none|release) ;; *) return 1 ;; esac
					case "$v3_line" in *' dma_transition=RESTORED '*) ;; *) return 1 ;; esac ;;
			esac
			if [ -n "$gt" ]; then
				n150_job_results "$@" && n150_gt_valid "$1" && n150_ctl_valid "$1" || return 1
			elif [ "$reason" = gt_fault ]; then
				[ -n "$telemetry" ] || return 1
			fi
			case "$v3_line" in
				*' dma_transition=NOT_STARTED '*) [ "$installed" = 0 ] || return 1 ;;
				*) [ "$reason" != legacy_unsupported ] || return 1 ;;
			esac
			case "$stage" in
				first_word) [ "$words" -le 1 ] && [ "$attempt" = 0 ] || return 1 ;;
				descriptor) [ "$words" -ge 1 ] && [ "$attempt" = 0 ] || return 1 ;;
				before_load) [ "$words:$attempt" = 4:0 ] || return 1 ;;
				load) [ "$posted:$8" = 1:submitted_mask=0 ] || return 1 ;;
				posting) [ "$attempt:$posted" = 1:0 ] || return 1 ;;
				retirement) [ "$8" = submitted_mask=3 ] || return 1 ;;
			esac
			if [ "$attempt:$cancel" = 0:0 ]; then
				[ "$words:$sq" = 0:0 ] || [ "$1" = candidate_execution=QUARANTINED ] || return 1
			fi
			case "$reason" in
				hwsp|csb|binding|content)
					case "$stage" in first_word|descriptor|before_load) [ "$binding" = 2 ] || return 1 ;; esac ;;
				ring_start|ring_head|ring_tail|ring_control|ring_endpoint) [ "$ring" = 2 ] || return 1 ;;
			esac
			case "$mode:$stage:${fault-}:$reason" in
				leg_exec:admission:activate.stop:gt_fault)
					[ "$installed:$cancel:$sq:$ring:$binding" = 0:0:0:0:0 ] || return 1
					[ "$1" = candidate_execution=QUARANTINED ] || return 1
					case "$v3_line" in *' dma_transition=QUARANTINED '*) ;; *) return 1 ;; esac
					case "$gt" in ''|[34]09????????) ;; *) return 1 ;; esac ;;
				leg*:admission:activate.*:owner|leg*:admission:activate.*:clock|leg*:admission:activate.*:gt_fault)
					[ "$mode" = legacy ] || [ "$mode" = leg_init ] || return 1 ;;
				leg*:admission:activate.*:queue|leg*:admission:activate.*:ring_mode|leg*:admission:activate.*:binding|leg*:admission:activate.*:mode_changed)
					[ "$mode" = leg_init ] || return 1 ;;
			esac
			case "$mode:$fault" in
				leg_*:capture.*) return 1 ;;
				legacy:capture.*|legacy:activate.*)
					[ "$sampled:$stage:$ring:$binding" = 1:admission:0:0 ] || return 1
					case "$v3_line" in *' dma_transition=NOT_STARTED '*) ;; *) return 1 ;; esac
					case "$reason:$fault" in
						engine:capture.image|engine:*.hws|engine:*.csb|engine:*.sq|engine:*.engine|owner:activate.engine) ;;
						gt_fault:capture.image|gt_fault:capture.engine|gt_fault:activate.engine) ;;
						*) return 1 ;;
					esac ;;
			esac
			case "$mode" in
				legacy) [ "$installed:$cancel:$sq" = 0:0:0 ] || return 1 ;;
				leg_init)
					[ "$installed:$cancel:$attempt:$sq:$ring:$binding" = 0:0:0:0:0:0 ] || return 1
					[ "$stage:$1" = admission:candidate_execution=QUARANTINED ] || return 1
					case "$v3_line" in *' dma_transition=NOT_STARTED '*) ;; *) return 1 ;; esac
					case "$reason:${fault-}" in
						binding:activate.hws|binding:activate.sq|binding:activate.csb) ;;
						mode_changed:activate.engine|queue:activate.engine|ring_mode:activate.engine|owner:activate.engine|clock:activate.engine|gt_fault:activate.engine|engine:activate.engine) ;;
						*) return 1 ;;
					esac ;;
				leg_exec)
					[ "$1" != candidate_execution=BLOCKED ] || return 1 ;;
				leg_ok0|leg_ok1)
					[ "$pte:$sq" = 7/7:1 ] || return 1
					[ "$retired" = 1 ] || [ "$mode:$cancel" = leg_ok0:1 ] || return 1 ;;
			esac
			if [ "$reason" = legacy_unsupported ]; then
				[ "$stage:$mode:$words:$cancel" = admission:legacy:0:0 ] || return 1
			fi
			if [ "$1" = candidate_execution=HARDWARE_PASSED ]; then
				case "$mode" in execlists|leg_ok0|leg_ok1) ;; *) return 1 ;; esac
				[ "$row" = "mode=$mode init_stop=$init stage=none reason=none words=4 attempt=1 posted=1 retired=1 sampled=1 stop=1 idle=1 pte=7/7 cancel=0 sq_restored=1 ring=1 binding=1" ] || return 1
			fi
			printf 'submission %s\n' "$row"
		)
		# This is an opaque correlation ID, never a capability. The ledger,
		# the inherited early descriptor and every kernel record must agree.
		n150_session_valid() (
			case "$1" in *[!0-9a-f]*) return 1 ;; esac
			[ "${#1}" -eq 32 ] || return 1
			a=${1%????????????????} b=${1#????????????????}
			[ "$a" != "$b" ] || return 1
			for half in "$a" "$b"; do
				case "$half" in 0000000000000000|ffffffffffffffff) return 1 ;; esac
			done
		)
		# Validate the producer expectation independently of any CSB rows.
		n150_telemetry_valid() (
			build=${telemetry#candidate_telemetry=15 build=}
			build=${build%% *}
			case "$build" in *[!0-9a-f]*|0000000000000000000000000000000000000000) return 1 ;; esac
			[ "${#build}" = 40 ] && [ "$telemetry" = "candidate_telemetry=15 build=$build sid=$session" ]
		)
		# Match all public fields of the one-shot kernel result. A final
		# marker alone, even from this boot, does not certify a report.
		n150_expect_final() (
			IFS=' '
			set -- $1
			[ "$#" = 10 ] || return 1
			case "$1" in
				candidate_execution=BLOCKED) outcome=1 ;;
				candidate_execution=HARDWARE_PASSED) outcome=3 ;;
				candidate_execution=FAILED) outcome=4 ;;
				candidate_execution=QUARANTINED) outcome=5 ;;
				*) return 1 ;;
			esac
			printf 'n150_final outcome=%s %s %s %s submitted=%s verified=%s copy=%s/%s fill=%s/%s\n' \
				"$outcome" "$2" "$3" "${10}" "${8#submitted_mask=}" "${9#verified_mask=}" \
				"${4#copy_status=}" "${5#copy_result=}" "${6#color_fill_status=}" "${7#color_fill_result=}"
		)
		# Compare the final phase, failure, cleanup, publication, policy and
		# picture with the independently validated candidate report.
		n150_expect_views() {
			set -- $v2_line
			case "${12}" in
				v1_picture=not_checked) picture=0 ;;
				v1_picture=equal) picture=1 ;;
				v1_picture=changed_or_unreadable) picture=2 ;;
				*) return 1 ;;
			esac
			phase=${7#v1_phase=}
			set -- $v3_line
			[ "$#" = 14 ] || return 1
			platform="n150_platform_final first=${6#first_failure=} stage=${7#failure_stage=} native=${8#native_status=} phase=$phase dma=${11#dma_transition=} picture=$picture"
			failure="failure_stage=${7#failure_stage=} first_failure=${6#first_failure=}"
			case "$4" in
				cleanup_reported=1) cleanup="n150_cleanup_final cleanupReported=1 status=${10#cleanup_native_status=}" ;;
				cleanup_reported=0) cleanup="n150_cleanup_final cleanupReported=0 status=unavailable" ;;
				*) return 1 ;;
			esac
			execution="n150_execution_final merged=1 gpu=${12#gpu_submission=} ${13}"
			set -- $cache_line
			policy="n150_cache_final v4=1 $7 $4 $5"
			cause=0
			for name in none writer unknown_alias ownership_lost read_error changed unavailable; do
				if [ "$scan_line" = "scanout_detail_v1=valid version=1 cause=$name" ]; then
					scanout="n150_scanout_final cause=$cause"
					return 0
				fi
				cause=$((cause + 1))
			done
			return 1
		}
		n150_grant_summary() {
            input=$1
            v4=0
            case "$input" in *' v=4') v4=1; input=${input% v=4} ;; esac
            set -- $input
            [ "$#" = 6 ] || return 1
			source=${1#source=} allocation=${2#allocation=} inventory=${3#inventory=}
			eligible=${4#eligible=} pages=${5#pages=} ranges=${6#ranges=}
			[ "$input" = "source=$source allocation=$allocation inventory=$inventory eligible=$eligible pages=$pages ranges=$ranges" ] || return 1
			case "$source" in none|kernel) ;; *) return 1 ;; esac
			for number in "$inventory" "$eligible"; do
				case "$number" in ''|*[!0-9]*|0?*) return 1 ;; esac
				[ "${#number}" -le 7 ] && [ "$number" -le 1048576 ] || return 1
			done
			[ "$eligible" -le "$inventory" ] || return 1
			if [ "$source" = none ]; then
				[ "$inventory:$eligible:$pages:$ranges" = 0:0:0:0 ] || return 1
				case "$allocation" in none|no_owner) ;; *) return 1 ;; esac
			fi
			case "$allocation:$pages" in
				issued:7) [ "$source" = kernel ] && [ "$eligible" -ge 7 ] || return 1 ;;
				none:0|no_owner:0|reserved:0|unavailable:0|unstable:0|no_context:0|no_aux:0|budget:0|lost:0) ;;
				*) return 1 ;;
			esac
			[ "$ranges" = "$tried" ] || return 1
			if [ "$ranges" = 0 ]; then
				case "$prepare" in *' ggtt=not_run checked=0 '*) ;; *) return 1 ;; esac
			fi
			if [ "$selected" != none ]; then
				[ "$pages" = 7 ] || return 1
				case "$prepare" in *' ggtt=ready checked=512 '*|*' ggtt=leased checked=512 '*) ;; *) return 1 ;; esac
			fi
			if [ "$returned" = ok ]; then
				[ "$pages:$reserve" = 7:released ] && [ -z "$capture_row" ] || return 1
			fi
		}
        n150_scan4_summary() (
            IFS=' '
            set -- $1
            [ "$source:$#" = kernel:15 ] && [ "$inventory" -ge 1 ] && [ "$inventory" -le 257536 ] || return 1
            row=n150_scan4
            shift
            for key in z np p guard deny same run free span saved change miss last tail; do
                x=${1#*=}
                case "$x" in ''|*[!0-9]*|0?*) return 1 ;; esac
                [ "${#x}" -le 6 ] && [ "$x" -le "$inventory" ] || return 1
                row="$row $key=$x"
                case "$key" in
                    z) z=$x ;; np) np=$x ;; p) p=$x ;; guard) guard=$x ;;
                    deny) deny=$x ;; same) same=$x ;; run) run=$x ;;
                    free) free=$x ;; span) span=$x ;; saved) saved=$x ;;
                    change) change=$x ;; miss) miss=$x ;; last) last=$x ;; tail) tail=$x ;;
                esac
                shift
            done
            [ "$row" = "$body" ] || return 1
            seen=$((z+np+p)) bad=$((change+miss))
            [ "$((seen+bad))" = "$inventory" ] && [ "$bad" -le 1 ] || return 1
            # firstFit counts the guard before the read can fail, whereas
            # only stable words contribute to classes, eligible or deny.
            [ "$guard" = "$((inventory/512))" ] && [ "$eligible" -le "$((z+np))" ] || return 1
            [ "$((eligible+deny+seen/512))" = "$seen" ] || return 1
            if [ "$seen" = 0 ]; then
                [ "$same:$run" = 0:0 ] || return 1
            else
                # A run can cross a page boundary but not a value class.
                [ "$run" -ge 1 ] && [ "$run" -le "$((same+1))" ] || return 1
                [ "$run" -le "$z" ] || [ "$run" -le "$np" ] || [ "$run" -le "$p" ] || return 1
                minimum=$(((z+run-1)/run + (np+run-1)/run + (p+run-1)/run))
                [ "$minimum" -le "$((seen-same))" ] || return 1
                # Nonzeros can separate at most seen-z+1 zero runs.
                [ "$same" -ge "$((2*z-seen-1))" ] || return 1
            fi
            complete=0
            if [ "$((inventory%512)):$bad" = 0:0 ]; then complete=1; fi
            prior=$(((inventory-1)/512))
            width=$((seen-prior*512))
            if [ "$width" = 512 ]; then width=511; fi
            case "$allocation" in
                lost|budget)
                    # These can override any result on unmap or occur at
                    # the first clock check after the final counts reset.
                    [ "$bad" = 1 ] || [ "$((inventory%32))" = 0 ] || return 1
                    if [ "$complete:$free:$last" = 1:0:0 ]; then prior=$guard; width=0; fi ;;
                unavailable) [ "$miss" = 1 ] || return 1 ;;
                unstable) [ "$change" = 1 ] || return 1 ;;
                no_context|no_aux|issued) [ "$complete" = 1 ] || return 1 ;;
                *) return 1 ;;
            esac
            previous=$((eligible-free))
            [ "$span" -le "$free" ] && [ "$free" -le "$width" ] && [ "$free" -le "$(((width-free+1)*span))" ] || return 1
            [ "$previous" -ge 0 ] && [ "$previous" -le "$((prior*384))" ] || return 1
            [ "$last" -le "$z" ] && [ "$((z-last))" -le "$((previous+prior))" ] || return 1
            [ "$tail" -le "$complete" ] && [ "$tail" -le "$last" ] || return 1
            [ "$saved" -le 7 ] && [ "$saved" -le "$((free-last+tail))" ] && [ "$((free-last+tail))" -le "$np" ] || return 1
            case "$allocation" in
                no_context) [ "$span" -lt 4 ] || return 1 ;;
                no_aux)
                    if [ "$span" -ge 4 ]; then
                        [ "$free" -lt 7 ] || return 1
                    else
                        # At least one earlier page held a 4..6 slot context.
                        [ "$prior" -ge 1 ] && [ "$previous" -ge 4 ] && [ "$previous" -le "$(((prior-1)*384+6))" ] || return 1
                    fi ;;
            esac
            if [ "$pages" = 7 ] || [ "$saved" -ne 0 ]; then
                [ "$complete" = 1 ] && [ "$free" -ge 7 ] && [ "$span" -ge 4 ] || return 1
                [ "$pages" != 7 ] || [ "$((7-saved))" -le "$((last-tail))" ] || return 1
            fi
            if [ "$selected" != none ]; then
                set -- $prepare
                case "$4:$saved" in ggtt=ready:0|ggtt=leased:[1-7]) ;; *) return 1 ;; esac
                meta=${11#metadata=}
                [ "${6#zero=}" = "$last" ] && [ "$saved" -le "$meta" ] && [ "$meta" -le "$np" ] || return 1
                [ "$((7-saved))" -le "$((last-tail))" ] && [ "$free" -le "$((last-tail+meta))" ] || return 1
                [ "$((512-last-meta))" -le "$p" ] && [ "${10#longest=}" -le "$((span+tail))" ] || return 1
            fi
        )
        # A matching session only correlates observations. A successful
		# transaction also needs proof of retirement and restoration.
		n150_success_proof() (
			[ "$panel_problem" = 0 ] && [ -z "$capture_row" ] || return 1
			[ "$platform" = 'n150_platform_final first=NONE stage=none native=0 phase=complete dma=RESTORED picture=1' ] || return 1
			[ "$cleanup" = 'n150_cleanup_final cleanupReported=1 status=0' ] || return 1
			[ "$execution" = 'n150_execution_final merged=1 gpu=RETIRED verification=COMPLETE' ] || return 1
			[ "$scanout" = 'n150_scanout_final cause=0' ] || return 1
			[ "$policy" = 'n150_cache_final v4=1 valid_flags=0001ffff reason=none stage=none' ] || return 1
			case "$v2_line" in
				*' v1_live_usb=1 v1_phase=complete '*' v1_failed_engine=0 v1_parked=1 v1_domain_restored=1 v1_picture=equal'*) ;;
				*) return 1 ;;
			esac
			case "$v3_line" in *' cleanup_status=OK '*' outcome=HARDWARE_PASSED') ;; *) return 1 ;; esac
			elapsed=${ledger_line##* elapsed_us=}
			case "$elapsed" in ''|*[!0-9]*|0*) return 1 ;; esac
			[ "${#elapsed}" -le 18 ] || return 1
			[ "$ledger_line" = "candidate_execution=HARDWARE_PASSED startup=0 teardown=0 copy_status=8 copy_result=0 color_fill_status=8 color_fill_result=0 submitted_mask=3 verified_mask=3 elapsed_us=$elapsed" ] || return 1
			[ "$window_row" = "windows allowed=1 tried=1 first=$selected selected=$selected skip=none reserve=released" ] || return 1
			[ "$source:$allocation:$pages:$ranges" = kernel:issued:7:1 ] || return 1
			set -- $proof
			[ "$#" = 6 ] || return 1
			limit=${5#limit=} proved=${6#proved_us=}
			loads=1
			if [ "${m2_headers-0}:${m2_rows-0}" = 1:3 ]; then
				[ "$m2_line" = "candidate_m2_v1=valid build=$build sid=$session attempted=3 submitted=3 proved=3 verified=3 pixels=3" ] || return 1
				loads=3
			elif [ "${m2_headers-0}:${m2_rows-0}" = 1:4 ]; then
				[ "$m2_line" = "candidate_m2_v3=valid build=$build sid=$session attempted=4 submitted=4 proved=4 verified=4 pixels=3 cpu_scene=PASS frame_ram=PASS" ] || return 1
				loads=4
			elif [ "${m2_headers-0}:${m2_rows-0}" != 0:0 ]; then
				return 1
			fi
			[ "$proof" = "proof load=$loads restored=7 index=$selected limit=$limit proved_us=$proved" ] || return 1
			for n in "$proved" "$limit"; do
				case "$n" in ''|*[!0-9]*|0*) return 1 ;; esac
				[ "${#n}" -le 18 ] || return 1
			done
			[ "$limit" -le 511 ] && [ "$selected" -ge 8 ] && [ "$selected" -lt "$limit" ] || return 1
			[ "$inventory" -ge 512 ] && [ "$((inventory % 512))" = 0 ] || return 1
			[ "$((inventory / 512))" -le "$((selected - 7))" ] || return 1
			# These canonical counters were parsed by n150_prepare_summary.
			# firstFit skips at most 384 eligible slots per previous page
			# (no four consecutive in 511). Only discovery counts the guard.
			set -- $prepare
            if [ "$v4" = 0 ]; then
            raw_zero=${6#zero=}
			if [ "$eligible" -eq "$(((inventory / 512 - 1) * 384 + raw_zero))" ]; then
				peak=${10#longest=}
				[ "$raw_zero" -le "$(((512 - raw_zero) * peak))" ] || return 1
			fi
			[ "$eligible" -ge "$((raw_zero - 1))" ] || return 1
			[ "$raw_zero" -le 511 ] || raw_zero=511
			[ "$eligible" -le "$(((inventory / 512 - 1) * 384 + raw_zero))" ] || return 1
            fi
            set -- $timing
            begin=${2#start_us=} sent=${4#submit_us=} polled=${5#poll_us=} done_us=${6#return_us=}
			[ "$sent" -gt 0 ] && [ "$polled" -gt 0 ] && [ "$proved" -gt "$sent" ] \
				&& [ "$proved" -ge "$polled" ] && [ "$((proved - sent))" -lt 90000 ] \
				&& [ "$proved" -le "$done_us" ] && [ "$((done_us - begin))" -le "$elapsed" ]
		)
		# Consume one open syslog stream per poll. Nothing survives into
		# the next poll, including when rotation removes part of a session.
		n150_snapshot() (
			LC_ALL=C
			IFS=' '
			expected=
			if [ "$bound" = 1 ]; then
				expected=$(n150_expect_final "$ledger_line") || return 1
				n150_expect_views || return 1
			fi
			origin= sample= build= gt= ctl=
			if [ -n "$telemetry" ]; then
				n150_telemetry_valid && [ -n "$submission_line" ] || return 1
				build=${telemetry#candidate_telemetry=15 build=}
				build=${build%% *}
			fi
			state=enter panel_rows=0 panel_problem=0 proof= submission= cold= csb=
			rows= indices= returned= capture_row= count=0 v4=0 scan4=
			while IFS= read -r line; do
				case "$line" in
					"n150_sid=$session "*|*" n150_sid=$session "*) ;;
					*"n150_sid=$session"*) return 1 ;;
					*) continue ;;
				esac
				case "$line" in *n150_sid=*n150_sid=*) return 1 ;; esac
				body=${line#*"n150_sid=$session "}
				[ "${#body}" -le 256 ] || return 1
				case "$body" in *' end') body=${body% end} ;; *) return 1 ;; esac
				case "$body" in
					'n150_route stage=exercise_enter')
						[ "$state" = enter ] || return 1
						state=return ;;
					'n150_route stage=exercise_return status='*)
						[ "$state" = return ] || return 1
						status=${body##*=}
						[ "$body" = "n150_route stage=exercise_return status=$status" ] || return 1
						case "$status" in
							0) returned=ok ;;
							-*) number=${status#-}
								case "$number" in ''|0*|*[!0-9]*) return 1 ;; esac
								[ "${#number}" -le 10 ] && [ "$number" -le 2147483648 ] || return 1
								returned=nonzero ;;
							*) return 1 ;;
						esac
						case "$expected:$returned" in
							'n150_final outcome=3 '*:ok) ;;
							'n150_final outcome=3 '*|*:ok) return 1 ;;
						esac
						case "$expected" in
							'n150_final outcome=5 '*|*' startup=0 '*|*" startup=$status "*) ;;
							*) return 1 ;;
						esac
						state=final ;;
					'n150_route stage='*)
						# Other panel operations may run concurrently, but
						# cannot be used to establish a successful attempt.
						panel_rows=$((panel_rows+1))
						[ "$panel_rows" -le 32 ] || return 1
						stage=${body#n150_route stage=}
						stage=${stage%% *}
						case "$stage" in
							busy|owner_module|pci_reserve|n150_open|attach|detach|revoke|panel_delete|pci_release|owner_put|exercise_module)
								code=${body##*=}
								[ "$body" = "n150_route stage=$stage status=$code" ] || return 1
								[ "$code" = 0 ] || panel_problem=1
								case "${code#-}" in ''|*[!0-9]*|0?*) return 1 ;; esac
								[ "${#code}" -le 11 ] && [ "$code" -ge -2147483648 ] && [ "$code" -le 2147483647 ] || return 1
								printf 'route=%s status=%s\n' "$stage" "$code" ;;
							clone_rollback) [ "$body" = 'n150_route stage=clone_rollback retained=1' ] || return 1
								panel_problem=1
								printf '%s\n' 'route=clone_rollback retained=1' ;;
							*) return 1 ;;
						esac
						continue ;;
					"$expected") [ "$state" = final ] || return 1; state=prepare ;;
					'n150_prepare '*)
						[ "$state" = prepare ] || return 1
						prepare=$(n150_prepare_summary "${body#n150_prepare }") || return 1
						[ "n150_$prepare" = "$body" ] || return 1
						state=platform ;;
					"$platform") [ "$state" = platform ] || return 1; state=cleanup ;;
					"$cleanup") [ "$state" = cleanup ] || return 1; state=execution ;;
					"$execution") [ "$state" = execution ] || return 1; state=policy ;;
					"$policy") [ "$state" = policy ] || return 1; state=scanout ;;
					"$scanout")
						[ "$state" = scanout ] || return 1
						state=timing
						if [ -n "$submission_line" ]; then state=submission; fi
						if [ -n "$build" ]; then state=origin; fi ;;
					'n150_origin '*)
						[ "$state" = origin ] || return 1
						set -- $body
						[ "$#" = 7 ] || return 1
						sample=${4#sample=} park=${5#park=} gt=${6#gt=} ctl=${7#ctl=}
						[ "${#park}" = 20 ] && [ "${#gt}" = 11 ] || return 1
						case "$park" in *[!0-9a-f]*) return 1 ;; esac
						case "$park" in
							00000000000000000000|01?00000000000000000|03??0000000000000000|07??????000000000000|0f??????????????0000|1f*) ;;
							*) return 1 ;;
						esac
						# Sampling the mode cursor requires a confirmed HWSTAM.
						case "$park" in 1f*)
							hw=${park%????}
							hw=${hw#????????}
							[ "$((0x$hw & 409))" = 409 ] || return 1 ;;
						esac
						case "$sample:$park" in
							2:1f23*) return 1 ;;
							0:00*|1:*|2:1f[23][023]*) ;;
							*) return 1 ;;
						esac
						origin="origin tl=15 build=$build sample=$sample park=$park gt=$gt ctl=$ctl"
						[ "$body" = "n150_$origin" ] || return 1
						state=submission ;;
					'n150_submission '*)
						[ "$state" = submission ] || return 1
						submission=$(n150_submission_summary "${body#n150_submission }" "$gt" "$ctl") || return 1
						state=timing ;;
					'n150_cold '*)
						[ "$state" = timing ] && [ -z "$cold" ] || return 1
						case "$submission" in
							'submission mode=legacy '*.capture.image) return 1 ;;
							'submission mode=legacy '*' stage=admission '*'.capture.'*|'submission mode=legacy '*' stage=admission '*'.activate.'*) ;;
							'submission mode=leg_'*) ;;
							*) return 1 ;;
						esac
						set -- $body
						ver= reset_phase=
						if [ "$#" = 7 ] && [ "$7" = v=15 ]; then
							case "$submission" in 'submission mode=leg_'*) ;; *) return 1 ;; esac
							[ "$sample" = 2 ] && [ "$6" = reset=9 ] || return 1
							ver=' v=15'
							reset_phase=' reset=9'
							state=csb
						elif [ "$#" = 6 ]; then
							[ "$sample" = 1 ] || return 1
							# resetCopy records CTL immediately before testing it.
							# Only completed rounds imply a valid handshake.
							case "$6:$park" in
								reset=[6-9]:??23*) return 1 ;;
								reset=[0-3]:00*|reset=4:00*|reset=4:01[0-7]*) ;;
								reset=5:0[13][23][0-7]*|reset=[67]:03[23][023]*) ;;
								reset=8:07[23][023]*|reset=9:07[23][023]*|reset=9:[01]f[23][023]*) ;;
								*) return 1 ;;
							esac
							case "$6:$submission" in
								reset=0:'submission mode=legacy '*|reset=1:'submission mode=legacy '*.activate.*|reset=[2-9]:'submission mode=leg_init '*) ;;
								*) return 1 ;;
							esac
							reset_phase=" $6"
						else
							[ "$#" = 5 ] && [ -z "$sample" ] || return 1
						fi
						lo=${2#csb_lo=} hi=${3#csb_hi=} eq=${4#eq_invalid=} mask=${5#mask_all=}
						for byte in "$lo" "$hi"; do
							case "$byte" in ''|*[!0-9]*|0?*|????*) return 1 ;; esac
							[ "$byte" -le 255 ] || return 1
						done
						case "$eq:$mask" in [01]:[01]) ;; *) return 1 ;; esac
						if [ "$sample" = 1 ] && [ "$6" = reset=9 ]; then
							# The phase-8 cursor check already succeeded.
							rp=${park#????}
							rp=${rp%????????????}
							case "$((0x$rp))" in 0|28679|"$((lo+256*hi))") ;; *) return 1 ;; esac
						fi
						case "$submission" in
							'submission mode=legacy '*.capture.csb|'submission mode=legacy '*.capture.hws) ;;
							*) if [ "$lo" != "$hi" ] || [ "$lo" -ge 12 ]; then
								case "$lo:$hi:$eq" in 7:0:1|7:112:1) ;; *) return 1 ;; esac
								case "$submission" in
									'submission mode=legacy '*|'submission mode=leg_init '*) ;;
									*) [ -n "$ver" ] || return 1 ;;
								esac
							fi ;;
						esac
						cold="cold csb_lo=$lo csb_hi=$hi eq_invalid=$eq mask_all=$mask$reset_phase$ver"
						[ "n150_$cold" = "$body" ] || return 1 ;;
					'n150_csb '*)
						[ "$state" = csb ] && [ -z "$csb" ] || return 1
						set -- $body
						[ "$#" = 10 ] || return 1
						raw=${2#raw=} seed=${3#seed=} bound_csb=${4#bind=} load_csb=${5#load=}
						done_csb=${6#done=} tail_csb=${7#tail=} stop_csb=${8#stop=} exit_csb=${9#exit=} irq=${10#mask=}
						for num in "$raw" "$seed" "$bound_csb" "$load_csb" "$done_csb" "$tail_csb" "$stop_csb" "$exit_csb" "$irq"; do
							case "$num" in ''|*[!0-9]*|0?*|??????*) return 1 ;; esac
							[ "$num" -le 65536 ] || return 1
						done
						rp=${park#????}
						rp=${rp%????????????}
						mp=${park#????????????????}
						rp=$((0x$rp)) mp=$((0x$mp))
						case "$rp" in 0|28679|"$raw") ;; *) return 1 ;; esac
						case "$mp" in 0|61455|"$rp") ;; *) return 1 ;; esac
						[ "$raw" = "$((lo+256*hi))" ] && [ "$seed" -lt 65536 ] || return 1
						case "$submission" in
							'submission mode=leg_init '*)
								for num in "$bound_csb" "$load_csb" "$done_csb" "$tail_csb" "$stop_csb" "$exit_csb" "$irq"; do
									[ "$num" = 65536 ] || return 1
								done ;;
							*) [ "$seed" = 0 ] || return 1 ;;
						esac
						case "$submission" in
							*' words=0 attempt=0 '*) case "$submission" in
								'submission mode=leg_ok'*) [ "$bound_csb" = "$seed" ] && [ "$irq" -lt 65536 ] || return 1 ;;
							esac ;;
							*) [ "$bound_csb" = "$seed" ] && [ "$irq" -lt 65536 ] || return 1 ;;
						esac
						case "$submission" in
							*' attempt=1 '*) [ "$load_csb" = "$seed" ] && [ "$((irq & 131))" = 0 ] || return 1 ;;
							*) [ "$done_csb:$tail_csb" = 65536:65536 ] || return 1 ;;
						esac
						case "$submission" in
							'submission mode=leg_ok'*)
								[ "$exit_csb" = "$seed" ] || return 1
								case "$submission" in
									*' retired=1 '*) [ "$tail_csb" = 2 ] && { [ "$done_csb" = 2 ] || [ "$done_csb" = 8194 ]; } && [ "$stop_csb" = "$done_csb" ] || return 1 ;;
									*) [ "$stop_csb" = "$seed" ] || return 1 ;;
								esac ;;
						esac
						csb="csb raw=$raw seed=$seed bind=$bound_csb load=$load_csb done=$done_csb tail=$tail_csb stop=$stop_csb exit=$exit_csb mask=$irq"
						[ "n150_$csb" = "$body" ] || return 1
						state=timing ;;
					'n150_timing '*)
						[ "$state" = timing ] || return 1
						case "$sample" in
							0) [ -z "$cold$csb" ] || return 1 ;;
							1) [ -n "$cold" ] && [ -z "$csb" ] || return 1 ;;
							2) [ -n "$cold" ] && [ -n "$csb" ] || return 1 ;;
							'') case "$submission" in
								'submission mode=leg_'*|'submission mode=execlists '*' attempt=1 '*) return 1 ;;
							esac ;;
						esac
						case "$submission" in
							'submission mode=leg_'*|'submission mode=legacy '*.activate.*|\
							'submission mode=legacy '*.capture.hws|'submission mode=legacy '*.capture.csb|\
							'submission mode=legacy '*.capture.sq) [ -n "$cold" ] || return 1 ;;
						esac
						timing=$(n150_trace_summary timing "${body#n150_timing }") || return 1
						[ "n150_$timing" = "$body" ] || return 1
						state=windows
						if [ "$returned" = ok ]; then state=proof; fi ;;
					'n150_proof '*)
						[ "$state" = proof ] || return 1
						proof=${body#n150_}
						state=windows ;;
					'n150_capture '*)
						[ "$state" = windows ] && [ -z "$capture_row" ] || return 1
						capture_row=$(n150_trace_summary capture "${body#n150_capture }") || return 1
						[ "n150_$capture_row" = "$body" ] || return 1 ;;
					'n150_windows '*)
						[ "$state" = windows ] || return 1
						window_row=$(n150_windows_summary "${body#n150_windows }") || return 1
						set -- $window_row
						tried=${3#tried=} first=${4#first=} selected=${5#selected=} reserve=${7#reserve=}
						state=grant ;;
					'n150_grant '*)
						[ "$state" = grant ] || return 1
						grant=${body#n150_grant }
                        n150_grant_summary "$grant" || return 1
                        state=range
                        if [ "$v4" = 1 ]; then state=scan4
                        else case "$prepare" in *' ggtt=leased '*) return 1 ;; esac
                        fi ;;
                    'n150_scan4 '*)
                        [ "$state" = scan4 ] && n150_scan4_summary "$body" || return 1
                        scan4=${body#n150_}
                        state=range ;;
					'n150_range '*)
						[ "$state" = range ] && [ "$count" -lt "$ranges" ] || return 1
						count=$((count + 1))
						set -- $body
						index=${3#index=}
						case "$index" in
							[1-9]|[1-9][0-9]|[1-9][0-9][0-9]) [ "$index" -le 511 ] || return 1 ;;
							*) return 1 ;;
						esac
						case "$indices" in *" $index "*) return 1 ;; esac
						indices="$indices $index "
						[ "$count" != 1 ] || [ "$index" = "$first" ] || return 1
						stats=${body#*" index=$index "}
						checked=$(n150_prepare_summary "reason=range preflight=range $stats") || return 1
						[ "$checked" = "prepare reason=range preflight=range $stats" ] || return 1
						[ "$body" = "n150_range ordinal=$count index=$index $stats" ] || return 1
						rows="$rows${body#n150_}
"
						if [ "$count" = "$ranges" ]; then
							[ "$selected" = none ] || [ "$index" = "$selected" ] || return 1
							[ "${prepare#* ggtt=}" = "${stats#ggtt=}" ] || return 1
						fi ;;
					*) return 1 ;;
				esac
			done
			# A final line lacking its newline was not consumed by read.
			case "$line" in *"n150_sid=$session"*) return 1 ;; esac
			[ "$bound" = 1 ] && [ "$state" = range ] && [ "$count" = "$ranges" ] || return 1
			if [ "$returned" = ok ]; then
				case "$prepare" in 'prepare reason=ready preflight=ready ggtt=ready '*|'prepare reason=ready preflight=ready ggtt=leased '*) ;; *) return 1 ;; esac
				# Removing both telemetry declarations and the complete submission
				# must not turn a damaged positive receipt into a legacy success.
				[ -n "$origin" ] && n150_success_proof || return 1
			fi
			printf '%s\n' 'route=exercise_enter' "route=exercise_return status=$status" \
				"${expected#n150_}" "$failure" "$prepare"
			if [ -n "$origin" ]; then printf '%s\n' "$origin"; fi
			if [ -n "$submission" ]; then printf '%s\n' "$submission"; fi
			if [ -n "$cold" ]; then printf '%s\n' "$cold"; fi
			if [ -n "$csb" ]; then printf '%s\n' "$csb"; fi
			printf '%s\n' "$timing"
			if [ -n "$proof" ]; then printf '%s\n' "$proof"; fi
			printf '%s\n' "$window_row" "grant $grant"
			if [ -n "$scan4" ]; then printf '%s\n' "$scan4"; fi
            printf '%s' "$rows"
			if [ -n "$capture_row" ]; then printf '%s\n' "$capture_row"; fi
			printf '%s\n' 'platform_marker=seen' 'cache_marker=seen' 'windows_marker=seen' \
				"exercise_return_marker=$returned" 'final_marker=seen'
		)

		# Desktop owner. Read only tagged status rows, not process names,
		# addresses, M2 or any other session's evidence.
		n150_desktop_rows() (
			set -- owner_module pci_reserve n150_open attach desktop_start desktop_bind
			failed=0
			stamp='[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9] [0-9][0-9]:[0-9][0-9]:[0-9][0-9] '
			# Haiku rotates syslog at 512 KiB by default. Keep the two
			# segments separate so a torn last record cannot be joined.
			for segment in "$logdir/syslog.1" "$logdir/syslog"; do
				if [ "$segment" = "$logdir/syslog.1" ] && [ ! -e "$segment" ]; then continue; fi
				[ -f "$segment" ] && [ -r "$segment" ] && [ ! -L "$segment" ] || return 1
				while IFS= read -r line; do
					# Haiku syslog_sender batches bytes, not lines. At an 8136-byte
					# boundary syslog_daemon adds its header again without a preceding
					# LF. Only remove one such continuation within this physical line.
					case "$line" in
						"KERN: "*"KERN: "*|$stamp"KERN: "*"KERN: "*)
							prefix=${line%%KERN: *}
							body=${line#*KERN: }
							head=${body%%KERN: *}
							if [ -n "$prefix" ]; then
								case "$head" in *$stamp) head=${head%$stamp} ;; *) head= ;; esac
							fi
							if [ -n "$head" ]; then line="${prefix}KERN: $head${body#*KERN: }"; fi ;;
					esac
					case "$line" in
						"n150_sid=$session n150_route "*|*" n150_sid=$session n150_route "*) ;;
						*"n150_sid=$session n150_route"*) return 1 ;;
						*) continue ;;
					esac
					case "$line" in *n150_sid=*n150_sid=*) return 1 ;; esac
					body=${line#*"n150_sid=$session n150_route "}
					stage=${body#stage=}
					stage=${stage%% *}
					code=${body##*status=}
					code=${code% end}
					[ "$body" = "stage=$stage status=$code end" ] || return 1
					case "${code#-}" in ''|*[!0-9]*|0?*) return 1 ;; esac
					[ "$code" != -0 ] && [ "${#code}" -le 11 ] && [ "$code" -ge -2147483648 ] \
						&& [ "$code" -le 2147483647 ] || return 1
					# Further successful clones by the already bound team are idempotent.
					if [ "$#" = 0 ] && [ "$stage:$code" = desktop_bind:0 ]; then continue; fi
					[ "$#" -gt 0 ] && [ "$stage" = "$1" ] || return 1
					printf 'route=%s status=%s\n' "$stage" "$code" || return 1
					[ "$code" = 0 ] || failed=1
					shift
				done <"$segment" || return 1
			done
			[ "$#:$failed" = 0:0 ]
		)
		n150_desktop_report() (
			notrun=0 groups=0 ids=0 tags=0 builds=0 telemetry= session= profile= m2=
			while IFS= read -r line; do
				case "$line" in
					candidate_telemetry*) telemetry=$line; tags=$((tags+1)) ;;
					candidate_session_v1=*) session=${line#*=}; ids=$((ids+1)) ;;
					candidate_execution=*) [ "$line" = 'candidate_execution=NOT_RUN' ] || exit 1
						notrun=$((notrun+1)) ;;
					candidate_m2_*) m2=$line; groups=$((groups+1)) ;;
					desktop_profile_v1=*) profile=$line; builds=$((builds+1)) ;;
					submission_v1=*|m2_job=*|capture=*|candidate_report=*) exit 1 ;;
				esac
			done <"$report"
			[ "$probe_status:$candidate_status:$tags:$ids:$groups:$notrun:$builds" = 0:0:1:1:1:1:1 ] \
				&& [ "$early_tags:$early_ids:$early_samples:$early_state" = 1:1:1:NOT_RUN ] \
				&& [ "$early_tag" = "$telemetry" ] && [ "$early_session" = "$session" ] \
				&& n150_session_valid "$session" && n150_telemetry_valid || exit 1
			build=${telemetry#candidate_telemetry=15 build=}
			build=${build%% *}
			[ "$m2" = "candidate_m2_v3=NOT_RUN build=$build" ] \
				&& [ "$profile" = "desktop_profile_v1=active build=$build sid=$session" ] || exit 1
			printf '%s\n' 'format=renku_desktop_1' "$telemetry" "candidate_session_v1=$session" || exit 1
			poll=0 ready=incomplete
			while :; do
				snapshot=
				logdir=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
				if [ -n "$logdir" ] && [ -f "$logdir/syslog" ] && [ -r "$logdir/syslog" ] \
					&& snapshot=$(n150_desktop_rows); then
					ready=complete
					break
				fi
				# The kernel sender can wake on its five-second fallback.
				[ "$poll" -lt 6 ] || break
				sleep 1 2>/dev/null || break
				poll=$((poll+1))
			done
			if [ -n "$snapshot" ]; then printf '%s\n' "$snapshot" || exit 1; fi
			printf 'route_capture=%s\nroute_context=end\n' "$ready"
		)
		n150_route_context() (
			# CP37D_ROUTE_BEGIN
			# Passive context only. No driver device, report utility, PCI or MMIO access.
			format=renku_route_3
			if [ -n "$submission_line" ]; then format=renku_route_4; fi
			printf '%s\n' "format=$format" 'scope=observations_only'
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
			poll=0
			ready=incomplete
			seen=unavailable
			snapshot=
			if [ "$identity" = 1 ]; then
				if [ -n "$telemetry" ]; then printf '%s\n' "$telemetry"; fi
				printf 'candidate_session_v1=%s\n' "$session"
				while :; do
					snapshot=
					logdir=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir=
					if [ -n "$logdir" ] && [ -f "$logdir/syslog" ] && [ -r "$logdir/syslog" ]; then
						seen=readable
						if snapshot=$(n150_snapshot <"$logdir/syslog"); then
							ready=complete
							break
						fi
					else
						seen=unavailable
					fi
					[ "$poll" -lt 3 ] || break
					sleep 1 2>/dev/null || break
					poll=$((poll + 1))
				done
			fi
			printf 'syslog=%s\n' "$seen"
			if [ "$ready" = complete ]; then
				printf '%s\n' 'syslog_scope=current_session' "$snapshot"
			else
				# Only whitelisted panel status rows can be emitted before
				# the complete frame check. They are never readiness flags.
				if [ -n "$snapshot" ]; then printf '%s\n' "$snapshot"; fi
				marker=missing
				if [ "$seen" = unavailable ]; then marker=unavailable; fi
				printf '%s\n' 'syslog_scope=unconfirmed' "windows_marker=$marker" \
					"exercise_return_marker=$marker" "final_marker=$marker"
			fi
			printf 'route_polls=%u\nroute_capture=%s\n' "$((poll + 1))" "$ready"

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
		unset N150_CAPTURE_DESKTOP N150_CAPTURE_SESSION N150_OBSERVE_LEDGER N150_EARLY_FD N150_ALLOW_LEGACY_REPORT
		probe_status=0
		/system/bin/n150-report >>"$report" 2>&1 || probe_status=$?
		if [ "$probe_status" -eq 0 ]; then
			while IFS= read -r line; do
				case "$line" in
					'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0')
						export N150_OBSERVE_LEDGER=1 N150_CAPTURE_SESSION=1
						if [ -x /system/bin/n150_desktop_run ]; then export N150_CAPTURE_DESKTOP=1; fi ;;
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
		early_tags=0 tags=0 telemetry= early_tag=
		early_ids=0 early_samples=0 early_session= early_state=
		if [ "${N150_OBSERVE_LEDGER:-0}" = 1 ] || [ "$probe_status" -ne 0 ]; then
			early_status=unavailable
			if (set -C; n150_early >"$early") 2>/dev/null; then
				export N150_EARLY_FD=3
				n150_candidate 3>>"$early" || candidate_status=$?
				while IFS= read -r line; do
					case "$line" in
						candidate_telemetry*) early_tag=$line; early_tags=$((early_tags+1)) ;;
						candidate_session_v1=*) early_session=${line#*=}; early_ids=$((early_ids+1)) ;;
						candidate_early=*) early_state=${line#*=}; early_samples=$((early_samples+1)) ;;
					esac
				done <"$early"
			else
				n150_candidate || candidate_status=$?
			fi
		else
			# Foreign-GPU negative control retains its exact wire grammar.
			n150_candidate || candidate_status=$?
		fi
		if [ "${N150_CAPTURE_DESKTOP:-0}" = 1 ]; then
			trace=$desktop/.renku-n150-route.$$
			route=$desktop/RENKU-N150-ROUTE.txt
			if [ ! -e "$route" ] && [ ! -L "$route" ] && (set -C; n150_desktop_report >"$trace") \
				&& /bin/mv -f "$trace" "$route"; then
				printf '%s\n' 'capture_stage=final early=recorded session=v1' \
					'n150_report_exit=0' 'candidate_report_exit=0' 'capture=complete' >>"$report" || exit 1
			else
				printf 'n150_report_exit=%u\ncandidate_report_exit=%u\ncapture=failed (desktop observation incomplete)\n' \
					"$probe_status" "$candidate_status" >>"$report" || exit 1
			fi
			/bin/mv -f "$report" "$result" || exit 1
			# Live desktop only. Expose a separate Tracker launch, never run it at boot.
			source=/boot/system/data/n150-test/N150-Run.sh
			target=/boot/home/config/settings/N150-Run.sh
			icon="$desktop/N150 GPU Test"
			if [ -f "$source" ] && [ -x /boot/system/bin/n150_desktop_run ] \
				&& [ ! -e "$target" ] && [ ! -L "$target" ] \
				&& [ ! -e "$icon" ] && [ ! -L "$icon" ]; then
				/bin/cp -n "$source" "$target" && /bin/cp -n /boot/system/bin/n150_desktop_run "$icon"
			fi
			exit 0
		fi
		# Confirm that all expected output was actually written. A successful
		# process exit does not cover ENOSPC in the shell's own output.
		header=0 ledger=0 cache=0 ids=0 observations=0 bound=0 identity=0
		m2_headers=0 m2_rows=0 m2_line=
		v1_count=0 v2_count=0 v3_count=0 scan_count=0 submission_count=0 extended=0 submission_line=
		ledger_line= session= initial= v2_line= v3_line= cache_line= scan_line=
		while IFS= read -r line; do
			case "$line" in
				'RENKU-N150 RUN002 read-only report v5') header=$((header + 1)) ;;
				'candidate_execution='*) ledger_line=$line; ledger=$((ledger + 1)) ;;
				'candidate_m2_'*) m2_line=$line; m2_headers=$((m2_headers+1)) ;;
				'm2_job='*) m2_rows=$((m2_rows+1)) ;;
				candidate_telemetry*) telemetry=$line; tags=$((tags+1)) ;;
				'candidate_session_v1='*) session=${line#*=}; ids=$((ids+1)) ;;
				'candidate_observation=bounded first='*)
					observations=$((observations+1))
					case "$line" in *' end=terminal submission=v1') extended=1 ;; esac
					initial=${line#* first=}
					initial=${initial%% *}
					case "$initial" in
						BLOCKED|HARDWARE_PASSED|FAILED|QUARANTINED) initial=terminal ;;
						NOT_RUN|RUNNING) ;;
						*) initial=invalid ;;
					esac ;;
				'submission_v'*) submission_line=$line; submission_count=$((submission_count+1)) ;;
				'platform_v1=valid '*) v1_count=$((v1_count+1)) ;;
				'platform_v2=valid '*) v2_line=$line; v2_count=$((v2_count+1)) ;;
				'platform_v3=valid '*) v3_line=$line; v3_count=$((v3_count+1)) ;;
				'scanout_detail_v1=valid '*) scan_line=$line; scan_count=$((scan_count+1)) ;;
				'cache_policy_v4=valid '*) cache_line=$line; cache=$((cache + 1)) ;;
			esac
		done <"$report" || exit 1
		# Legacy readers have no extension. Foreign M2 has one immutable
		# NOT_RUN build stamp and no rows. The Python reviewer checks each
		# individual receipt, timings, SID and SHA against the other files.
		case "$m2_headers:$m2_rows" in
			0:0) ;;
			1:0) case "$m2_line" in 'candidate_m2_v1=NOT_RUN build='*|'candidate_m2_v3=NOT_RUN build='*) ;; *) candidate_status=2 ;; esac ;;
			1:4) case "$m2_line" in 'candidate_m2_v3=valid build='*) ;; *) candidate_status=2 ;; esac ;;
			1:3) case "$m2_line" in 'candidate_m2_v1=valid build='*) ;; *) candidate_status=2 ;; esac ;;
			*) candidate_status=2 ;;
		esac
		submission_ok=0
		if [ "$submission_count:$extended" = 0:0 ]; then
			submission_ok=1
		elif [ "$submission_count:$extended" = 1:1 ] && n150_submission_summary "${submission_line#* sid=* }" >/dev/null; then
			submission_ok=1
		fi
		if [ "$early_status" != not_requested ]; then
			if [ "${N150_CAPTURE_SESSION:-0}" = 1 ] && [ "$ids:$early_ids:$early_samples:$observations" = 1:1:1:1 ] \
				&& { [ "$tags:$early_tags" = 0:0 ] || { [ "$tags:$early_tags" = 1:1 ] \
					&& [ "$telemetry" = "$early_tag" ] && n150_telemetry_valid; }; } \
				&& n150_session_valid "$session" && [ "$early_session" = "$session" ] \
				&& [ "$initial" != invalid ] && [ "$early_state" = "$initial" ]; then
				identity=1
				early_status=recorded
			fi
			printf 'capture_stage=final early=%s session=v1\n' "$early_status" >>"$report" || exit 1
		fi
		printf 'n150_report_exit=%u\ncandidate_report_exit=%u\n' \
			"$probe_status" "$candidate_status" >>"$report" || exit 1
		if [ "$probe_status" -eq 0 ] && [ "$candidate_status" -eq 0 ] \
			&& [ "$submission_ok" = 1 ] && [ "$early_status" != unavailable ] && [ "$header:$ledger:$cache" = 1:1:1 ] \
			&& { [ "$early_status" = not_requested ] || [ "$v1_count:$v2_count:$v3_count:$scan_count" = 1:1:1:1 ]; }; then
			if [ "$early_status" = recorded ]; then bound=1; fi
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
