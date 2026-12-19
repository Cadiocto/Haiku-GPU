#!/bin/bash
set -u
echo "RenkuOS N150"
uname -vrm
screenmode --get-rotation
screenmode -l | head -15
screenmode
listimage 1 app_server | grep -E 'intel_extreme|framebuffer.accelerant' | head -12
for log in /var/log/syslog /boot/system/var/log/syslog; do
  if [ -r "$log" ]; then grep -F 'intel_extreme: N150:' "$log" | tail -25; break; fi
done
