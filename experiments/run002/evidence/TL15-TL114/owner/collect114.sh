#!/bin/sh
# Copy existing reports to a new directory beside this file on a second USB.
# No driver calls, device access, mounting or boot. No upload.
set -u
umask 077
case "$0" in
  */*) dest=${0%/*} ;;
  *) dest=. ;;
esac
cd "$dest" || exit 1
out=REPORT-114
if ! mkdir "$out"; then
    echo "STOP. Cannot create REPORT-114. Leave any existing folder intact. Copy available reports manually."
    exit 1
fi
n=0
copy_one() {
    if [ -f "$1" ] && [ -r "$1" ] && [ -s "$1" ] && cp "$1" "$out/$2" && [ -s "$out/$2" ]; then
        printf 'Copied %s\n' "$2"
        n=$((n+1))
    else
        printf 'Missing or incomplete: %s\n' "$2"
    fi
}
for part in EARLY RUN002 ROUTE; do
    file="RENKU-N150-$part.txt"
    copy_one "/boot/home/Desktop/$file" "$file"
done
logs=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logs=
if [ -n "$logs" ]; then
    copy_one "$logs/syslog" syslog
else
    echo "Missing system log directory. Copy syslog manually if available."
fi
printf 'Files copied: %s/4 to %s/%s\n' "$n" "$PWD" "$out"
printf 'Save what is available. Do not boot again. File count is not a GPU result.\n'
[ "$n" -eq 4 ]
