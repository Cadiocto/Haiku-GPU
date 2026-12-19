#!/bin/bash
# RenkuOS Live RC2. Read-only probes. Only the report is written.
umask 077
export LC_ALL=C
name=N150-RC2-$(date +%Y%m%d-%H%M%S)-$$.txt
for dir in "$HOME/Desktop" "$PWD" "$HOME" /tmp; do
    if [ -d "$dir" ] && { set -C; exec 3>"$dir/$name"; } 2>/dev/null; then
        report="$dir/$name"
        break
    fi
done
[ -n "$report" ] || { echo "Cannot create report" >&2; exit 1; }
probe() {
    command -v "$1" >/dev/null || return 127
    if command -v timeout >/dev/null; then timeout 8 "$@"; else "$@"; fi
}
show() {
    echo "--- $*"
    probe "$@" || echo "Unavailable ($?)"
}
sample() {
    echo "=== $1 ==="
    show screenmode
    show screenmode --get-rotation
    echo "--- app_server loaded accelerants"
    probe listimage app_server | awk '
    {for(i=1;i<=NF;i++) if ($i ~ /\.accelerant$/) {
        n=split($i,p,"/"); print p[n]; found=1
    }}
    END {if(!found) print "unknown"}'
    echo "--- kernel graphics images"
    probe listimage 1 | awk '/intel_extreme|framebuffer|vesa|intel_gart/ {print $NF; found=1}
        END {if(!found) print "unknown"}'
}
logs() {
    awk 'i=index($0,"intel_extreme: N150:"){print substr($0,i,300)}' | tail -50
}
check_file() {
    for base in /boot/system/add-ons /boot/system/non-packaged/add-ons "$HOME/config/non-packaged/add-ons"; do
        file="$base/$1"
        [ -f "$file" ] || continue
        hash=$(probe sha256sum "$file" | awk 'NR==1{print $1}')
        result=unknown
        if [ -n "$hash" ]; then
            if [ "$hash" = "$2" ]; then result=match; else result=different; fi
        fi
        echo "$file RC2=$result $hash"
    done
}
echo "Move a window and check all four screen corners. Keep rotation unchanged."
{
    echo "N150 Live RC2 diagnostics v1"
    show uname -rv
    sample first
    show screeninfo
    echo "--- graphics nodes"
    for node in /dev/graphics/*; do [ -e "$node" ] && echo "$node"; done
    echo "--- PCI identifiers"
    probe listdev | grep -Ei '46d4|1e50.*8039|Alder Lake.*(Graphics|VGA)' | head -10
    echo "--- files on disk vs ISO 50503716690"
    check_file kernel/drivers/bin/intel_extreme 4fbeb22eb915e263711c11ac7942e1b7b370df7025e0827453f6738fcae4aa61
    check_file accelerants/intel_extreme_n150.accelerant 6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4
    sleep 15
    sample second
    echo "--- N150 driver records"
    for f in /var/log/syslog /boot/system/var/log/syslog; do
        [ -r "$f" ] || continue
        echo "$f"
        logs <"$f"
        break
    done
    echo "--- kernel buffer"
    probe dmesg | logs
    echo "END"
} >&3 2>/dev/null
exec 3>&-
if [ "$(tail -1 "$report")" = END ]; then echo "Report saved: $report"; else echo "Incomplete report: $report"; exit 1; fi
