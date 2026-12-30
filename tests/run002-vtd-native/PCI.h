#pragma once
// SPDX-License-Identifier: MIT
#include "mock.h"
#define B_PCI_MODULE_NAME "bus_managers/pci/v1"
enum { PCI_base_registers=0x10,PCI_command=4,PCI_command_memory=2,PCI_command_master=4 };
struct pci_info {
	uint8_t bus,device,function,header_type;
	union { struct {
		uint32_t base_registers[6],base_register_sizes[6];
#ifdef N150_DESKTOP_LIVE_PORTS
		uint8_t base_register_flags[6];
		uint16_t subsystem_vendor_id,subsystem_id;
#endif
	} h0; } u;
#ifdef N150_DESKTOP_LIVE_PORTS
	uint16_t vendor_id,device_id;
	uint8_t revision,class_base,class_sub,class_api;
#endif
};
struct pci_module_info {
	module_info info;
	uint32_t (*read_pci_config)(int,int,int,unsigned,unsigned);
	status_t (*get_nth_pci_info)(unsigned,pci_info*);
};
