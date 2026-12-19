				# Separate runtime evidence; neither test asserts GPU execution.
				{
					printf '\n[OpenGL pixel check]\n'
					if [ -x /bin/timeout ] && [ -x /bin/n150-gl-probe ]; then
						/bin/timeout 12 /bin/n150-gl-probe
						printf 'gl_probe_exit=%d\n' "$?"
					else
						printf 'gl_probe=unavailable\n'
					fi
					printf '\n[FFmpeg backend catalogue]\n'
					if [ -x /bin/timeout ] && [ -x /bin/n150-codecs ]; then
						/bin/timeout 8 /bin/n150-codecs
						printf 'codec_catalogue_exit=%d\n' "$?"
					else
						printf 'codec_catalogue=unavailable\n'
					fi
					printf "\n[Native buffer lifetime and access test]\n"
					if [ -x /bin/timeout ] && [ -x /bin/n150-buffer-lab-smoke ]; then
						/bin/timeout 8 /bin/n150-buffer-lab-smoke
						printf "buffer_lab_exit=%d\n" "$?"
					else
						printf "buffer_lab=unavailable\n"
					fi
					printf "\n[Media Kit synthetic software smoke]\n"
					if [ -x /bin/timeout ] && [ -x /bin/n150-media-smoke ]; then
						/bin/timeout 24 /bin/n150-media-smoke
						printf "media_smoke_exit=%d\n" "$?"
					else
						printf "media_smoke=unavailable\n"
					fi
				} >>"$report" 2>&1
