#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Deliberately separate synthetic Linux DSO disassembly from actual target.
set -eu
src=$(realpath "${1:?repository}")
out=$(realpath -m "${2:?new output directory}")
mkdir "$out"
run="$src/experiments/run002"
mock="$src/tests/run002-vtd-native"
cd "$out"
git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - <"$run/boot/renku-efi-inventory.patch"
mkdir include
sed "s/using mutex=std::mutex;/struct mutex { void lock(); void unlock(); };/" "$mock/lock.h" >include/lock.h
cp "$mock"/{mock.h,boot_item.h,module.h,kernel.h,PCI.h} include/
sed -i 's/^const void\* get_boot_item/extern "C" const void* get_boot_item/;s/^int64_t system_time/extern "C" int64_t system_time/;s/^status_t get_module/extern "C" status_t get_module/;s/^status_t put_module/extern "C" status_t put_module/' include/mock.h
trace='-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"'
flags=("$trace" -std=c++17 -O2 -fno-reorder-blocks-and-partition -fno-exceptions -fno-rtti -fno-omit-frame-pointer -fno-strict-aliasing
    -mno-red-zone -fno-stack-protector -mno-sse -mno-sse2 -mno-mmx
    -Iinclude -Iheaders/private/kernel -I"$mock" -I"$src/tests/run002-mock"
    -I"$run" -I"$run"/{boot,kernel,owner,acpi,pci} -I"$src/headers/private/graphics/intel_extreme"
    -fPIC -fno-semantic-interposition -shared -nostdlib)
g++ "${flags[@]}" "$run/kernel"/{NativeGpuMmio,NativeForcewake,NativeCopySession,CandidateBootExercise,CandidateVendorProfile,NativeTranslatedDma,NativeCopyController}.cpp "$run"/{GgttReservation,PinnedCopyMemory,BcsDispatch,BcsPollingBinding,CopyJob}.cpp -o n150_offscreen_review
g++ "${flags[@]}" "$run/kernel"/NativeEnginePark.cpp -o n150_platform_46d4_contract

g++ "${flags[@]}" "$run/kernel/n150-candidate-report.cpp" -o n150-candidate-report
