#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Host-only x86-64 ABI/disassembly fixture, never run any built ELF.
set -euo pipefail
src=$(cd "${1:?pass repository root}" && pwd)
out=$(realpath -m "${2:?pass a fresh output directory}")
mkdir "$out"
cd "$out"
run="$src/experiments/run002"
mock="$src/tests/run002-vtd-native"
mkdir -p include/vm
git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - <"$run/boot/renku-efi-inventory.patch"
cp "$mock"/{mock.h,boot_item.h,module.h,kernel.h,PCI.h} include/
sed -i 's/^const void\* get_boot_item/extern "C" const void* get_boot_item/;s/^int64_t system_time/extern "C" int64_t system_time/;s/^status_t get_module/extern "C" status_t get_module/;s/^status_t put_module/extern "C" status_t put_module/' include/mock.h
cat >include/lock.h <<'H'
#pragma once
struct mutex { unsigned dummy; };
extern "C" void mutex_lock(mutex*);
extern "C" void mutex_unlock(mutex*);
extern "C" void mutex_init(mutex*,const char*);
extern "C" void mutex_destroy(mutex*);
struct MutexLocker {
    mutex* p;
    explicit MutexLocker(mutex& lock):p(&lock){ mutex_lock(p); }
    ~MutexLocker(){ mutex_unlock(p); }
};
H
cat >kernel-fixture.cpp <<'CPP'
#include <stdint.h>
#include <stddef.h>
extern bool gKernelShutdown,gKernelStartup;
extern "C" int64_t system_time();
extern "C" int32_t delete_area(int32_t);
extern "C" void* thread_get_current_thread();
extern "C" bool are_interrupts_enabled();
extern "C" void snooze(int64_t);
#define N150_GATE_KERNEL
#define N150_GATE_DEFINE
#include "N150GateCore.h"
extern "C" int add_boot_item(const char*,void*,size_t);
volatile int postResult;
extern "C" void frame_buffer_console_init_post_vm() {
    postResult = add_boot_item(RENKU_GGTT_GATE_ITEM,&n150_gate::sGgttService,sizeof(n150_gate::sGgttService));
}
CPP
cat >os-fixture.cpp <<'CPP'
#include <stdint.h>
#include <stddef.h>
extern "C" int memcmp(const void*,const void*,size_t){ return -1; }
bool gKernelShutdown=false,gKernelStartup=false;
extern "C" int64_t system_time(){ return 1; }
extern "C" int32_t delete_area(int32_t){ return -1; }
extern "C" void* thread_get_current_thread(){ return nullptr; }
extern "C" bool are_interrupts_enabled(){ return false; }
extern "C" void snooze(int64_t){}
extern "C" int add_boot_item(const char*,void*,size_t){ return -1; }
namespace n150_gate { int32_t mapGgttPage(unsigned,uint64_t,void**){ return -1; } }
CPP
flags=(-std=c++17 -Os -fno-exceptions -fno-rtti -fno-omit-frame-pointer -fno-strict-aliasing
    -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -fno-stack-protector
    -Iinclude -Iheaders/private/kernel -I"$mock" -I"$src/tests/run002-mock"
    -I"$run" -I"$run"/{boot,kernel,owner,acpi,pci} -I"$src/headers/private/graphics/intel_extreme")
g++ "${flags[@]}" -fno-pie -mcmodel=kernel -nostdlib -no-pie kernel-fixture.cpp os-fixture.cpp \
    -Wl,-Ttext-segment=0xffffffff80000000,-e,frame_buffer_console_init_post_vm,--unresolved-symbols=ignore-all -o kernel_x86_64
g++ "${flags[@]}" -fPIC -shared -nostdlib "$run/kernel"/{CandidateVendorProfile,NativeGpuMmio,NativeTranslatedDma,NativeCopyController}.cpp \
    "$run"/{GgttReservation,CopyJob,PinnedCopyMemory,BcsDispatch}.cpp -o n150_offscreen_review
g++ "${flags[@]}" -fPIC -shared -nostdlib "$run/kernel"/{Platform46d4,NativeEnginePark}.cpp -o n150_platform_46d4_contract
bash "$src/tests/run002-probe-stack/prepare-probe-mock.sh" "$src"
sed -i 's/^const void\* get_boot_item/extern "C" const void* get_boot_item/' mock/boot_item.h
cp -R "$src/src/add-ons/kernel/drivers/graphics/intel_extreme" candidate
cp "$run"/owner/{ScanoutGate.h,NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} candidate/
python3 -B "$src/tests/run002-panel/prepare.py" "$run/owner/stage-display-candidate.sh"
cp include/lock.h mock/lock.h
g++ -Imock "${flags[@]}" -fPIC -shared -nostdlib "$run/owner"/{NativeDisplayOwner,NativeScanout}.cpp -o n150_display_owner
