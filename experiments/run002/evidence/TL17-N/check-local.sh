#!/bin/bash
set -euxo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all -Itests/run002-mock -I"$base")
g++ "${flags[@]}" tests/run002_pinned_rcs.cpp "$base"/{PinnedRcsMemory,rcs/RcsStage,rcs/RcsContext,GgttReservation,kernel/NativeRcsGgtt}.cpp -o "$tmp/rcs"
"$tmp/rcs"
g++ "${flags[@]}" tests/run002_rcs_context.cpp "$base/rcs/RcsContext.cpp" -o "$tmp/ctx"
"$tmp/ctx"
g++ "${flags[@]}" -D__HAIKU__ -c "$base/PinnedRcsMemory.cpp" -o "$tmp/pinned.o"
nm -C "$tmp/pinned.o" | grep ' T .*RcsExeclist::'
bash tests/run002-buffer-lab/check.sh
cat > "$tmp/access.cpp" <<'CPP'
#include "RcsExeclist.h"
#include <type_traits>
using namespace n150_copy;
template<typename T,typename = void> struct inject : std::false_type {};
template<typename T> struct inject<T,std::void_t<decltype(&T::start)>> : std::true_type {};
template<typename T,typename = void> struct booleanRetire : std::false_type {};
template<typename T> struct booleanRetire<T,std::void_t<decltype(&T::retire),decltype(&T::retireBound)>> : std::true_type {};
static_assert(!inject<RcsEngineOwner>::value && !booleanRetire<PinnedRcsMemory>::value);
static_assert(std::is_member_function_pointer_v<decltype(&RcsExeclist::submit)>);
CPP
g++ "${flags[@]}" -D__HAIKU__ -fsyntax-only "$tmp/access.cpp"
echo 'PASS simulated __HAIKU__ interface on Linux, synthetic transport inaccessible'
