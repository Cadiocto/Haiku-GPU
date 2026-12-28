set -eu
cd experiments/run002/integration
repo=$(cd ../../.. && pwd)
work=$repo/tmp/negative
mkdir "$work"
python3 -B - "$work" <<'PY'
from pathlib import Path
import stage,sys
stage.copy_sources(Path(sys.argv[1]),stage.sources())
PY
comp="$work/src/add-ons/kernel/generic/n150_components"
cxx=(g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I"$repo/tests/run002-mock" -I"$comp")
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
build(){
 "${cxx[@]}" RcsLifecycleCheck.cpp "$comp"/{PinnedRcsMemory,GgttReservation,NativeRcsGgtt,Run002Rcs}.cpp -o "$work/check"
}
build
"$work/check"
for target in rcs/RcsContext.cpp PinnedRcsMemory.cpp; do
 cp "$comp/$target" "$work/save"
 if [[ $target == rcs/RcsContext.cpp ]]; then
   sed -i 's/regs\[0x31\]=uint32_t(vm\[0\].dma>>32);/regs[0x31]=0;/' "$comp/$target"
   expected='root==device(0)'
 else
   sed -i 's/if (result != B_OK) return result;/if (result != B_OK) return B_OK;/' "$comp/$target"
   expected='memory.clear()==B_BUSY && !held && pinned'
 fi
 ! cmp -s "$work/save" "$comp/$target" || exit 4
 build
 rc=0
 "$work/check" > "$work/log" 2>&1 || rc=$?
 test "$rc" = 134
 grep -F "$expected" "$work/log"
 echo "PASS caught simulated regression in $target rc=$rc"
 cp "$work/save" "$comp/$target"
done
