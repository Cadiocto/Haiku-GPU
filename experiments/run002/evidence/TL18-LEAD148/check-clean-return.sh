#!/usr/bin/env bash
# Synthetic logs only. No driver execution. Run on a trusted b76af168 checkout.
set -euo pipefail
root=$(realpath "$1")
traces=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
source <(sed -n '/^iris_rejected() {/,/^}/p' "$root/app_server/N150-Run.sh")
declare -F iris_rejected >/dev/null
board_seen=1 iris=ready status=1 fd_count=1 bad=0 matched=0 words=0 failures=1 got=1 baseline=0 g=100 c=3 opened=(4)
for file in draw texture; do
  for seed in 1 17; do
    trace="$traces/server16-uncompressed-$file-$seed.txt"
    { echo "N150_IRIS_FILE gen=100 team=42 file=4 measure=0 issued=1"
      awk '/^XREQ/&&++n<7 {print "N150_RCS_IRIS gen=100 team=42 file=4 seq="n" slot="($5=="0xc1801" ? 1:0)" bytes="$4" objects="$6" returned=1 state="(n<6 ? "completed stage=return":"refused stage=profile")}' "$trace"
      echo 'N150_IRIS_RETURN gen=100 team=42 file=4 returned=1'
    } >kernel.log
    { echo 'IRIS_FD file=4'
      if [[ $file == draw ]]; then echo "IRIS_RCS_FRAME=1 completed=5 submitted=5 pixels=1024"
      else echo "IRIS_RCS_TEXTURE=1 completed=5 submitted=5 pixels=16384 new_requests=3"; fi
      echo 'FAIL unsupported Iris submission'
    } >"$file.log"
    if iris_rejected; then echo "$file $seed matched clean refusal"; else echo "unexpected mismatch"; exit 1; fi
    sed -i '$d' kernel.log
    if iris_rejected; then echo "unexpected acceptance"; exit 1; else echo "$file $seed missing return rejected"; fi
  done
done
echo 'SYNTHETIC_RETURN_CHECK=PASS REJECTION_IS_NOT_GPU_SUCCESS GPU=NOT_RUN'
