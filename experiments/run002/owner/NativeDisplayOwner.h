// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_DISPLAY_OWNER_H
#define RENKU_RUN002_NATIVE_DISPLAY_OWNER_H
#include <module.h>
#include <PCI.h>
#include <stdint.h>
#include "ScanoutGate.h"
#ifdef N150_DESKTOP_SESSION
#define RENKU_N150_DISPLAY_OWNER "generic/n150_display_owner/v9"
#else
#define RENKU_N150_DISPLAY_OWNER "generic/n150_display_owner/v7"
#endif
#define RENKU_N150_PANEL_CUSTODY_VERSION 1
namespace n150_copy { struct NativeScanoutInfo; }

// Resident storage. Publisher writes under gLock, before attach or after
// detach. Quarantined IDs must outlive the disposable driver and intel_info.
struct n150_panel_record {
    int32_t area=-1, temporary=-1, orphan=-1;
    void* address=nullptr;
    uint64_t physical=0;
    uint32_t spec=0, protection=0, pitch=0;
    bool retained=false;
    // Resident device reservation, distinct from retained panel mappings.
    bool nativeBcs=false;
};

enum n150_screen_op { N150_SCREEN_TAKE, N150_SCREEN_CONFIRM, N150_SCREEN_CHECK, N150_SCREEN_ENTER,
	N150_SCREEN_LEAVE, N150_SCREEN_FINISH, N150_SCREEN_KEEP_PCI, N150_SCREEN_AUDIT };
// Audit can authorize recovery while refusing all normal work.
constexpr int32_t N150_SCREEN_RECOVERY_ONLY = -17001;
// Kernel-only coexistence protocol. No user pointer or GPU commands.
struct n150_display_owner_info {
	module_info info;
	status_t (*attach)(const pci_info*, int32_t panelArea, uint64_t*);
	// B_BUSY revokes the publisher, but its PCI reservation and this
	// module must be retained for quarantined execution until reboot.
	status_t (*detach)(uint64_t publisher);
	status_t (*observe)(uint32_t* displayState);
	// Retains native PCI config/D0 against bus-manager writers. Does not
	// prove ACPI/VT-d, address ownership, GT power or retirement.
	status_t (*hold_display)(uint64_t* lease);
	bool (*check_display)(uint64_t lease);
	status_t (*release_display)(uint64_t lease, bool knownUnpublishedOrRetired);
	// Recheck actual panel and protected PTEs; revoke on change. Kernel-only.
	status_t (*scanout)(uint64_t lease,n150_copy::NativeScanoutInfo*);
	// Kernel-owned storage only, never mapped to a client.
	status_t (*picture)(uint64_t lease,void* copy,bool compare);
    n150_panel_record* panel=nullptr;
    bool (*exclusive)(uint64_t lease)=nullptr;
    bool (*clone_ready)(uint64_t publisher)=nullptr;
    int32_t (*screen)(uint64_t epoch,n150_screen_op op,bool recovery)=nullptr;
#ifdef N150_DESKTOP_SESSION
	bool (*present)(uint64_t publisher,uint64_t epoch)=nullptr;
	bool (*mutablePanel)(uint64_t epoch)=nullptr;
	// Kernel publisher only. Authenticate the team before opening and on
	// each publication. Revoke its RAM clone before close. Pause after
	// draining producers, then resume only after the renderer has stopped.
	status_t (*ram_open)(const n150_cpu_binding&,int32_t* staging)=nullptr;
	status_t (*ram_publish)(const n150_cpu_update&)=nullptr;
	status_t (*ram_pause)(const n150_cpu_binding&)=nullptr;
	status_t (*ram_resume)(const n150_cpu_binding&,uint64_t nextGeneration)=nullptr;
	status_t (*ram_close)(const n150_cpu_binding&)=nullptr;
#endif
};
#endif
