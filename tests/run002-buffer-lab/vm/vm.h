// SPDX-License-Identifier: MIT
#pragma once
#include <KernelExport.h>
#include <team.h>
enum { B_READ_AREA=1, B_WRITE_AREA=2, B_KERNEL_AREA=4,
	B_RANDOMIZED_ANY_ADDRESS=5, REGION_NO_PRIVATE_MAP=6 };
struct area_info { team_id team; void* address; unsigned protection; };
area_id vm_clone_area(team_id,const char*,void**,unsigned,unsigned,unsigned,area_id,bool);
status_t get_area_info(area_id,area_info*);
status_t vm_change_clones_to_null_areas(area_id);
status_t vm_delete_area(team_id,area_id,bool);
