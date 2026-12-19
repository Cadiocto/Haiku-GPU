// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_PCI_LEASE_H
#define RENKU_RUN002_NATIVE_PCI_LEASE_H
#include <module.h>
#include <stdint.h>
#define RENKU_N150_PCI_LEASE "bus_managers/pci/n150_config_lease/v3"
// Candidate Live only. Serializes PCI bus-manager config writes against one
// retained D0 lease for 00:02.0. Does not grant VT-d, firmware or engine rights.
struct n150_pci_lease_info {
	module_info info;
	status_t (*acquire)(uint64_t*);
	bool (*check)(uint64_t);
	status_t (*release)(uint64_t);
	status_t (*stolen)(uint64_t,uint64_t* base,uint64_t* bytes,uint32_t* ggc,uint64_t* ecamPage);
};
#endif
