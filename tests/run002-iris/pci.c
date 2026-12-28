// SPDX-License-Identifier: MIT
#include "IrisNode.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>

struct intel_device_info {
	int ver, pci_domain, pci_bus, pci_dev, pci_func, pci_device_id, pci_revision_id;
	bool no_hw;
};
static bool accept,identity;
static unsigned queries;

int __wrap_ioctl(int fd,unsigned long command,...)
{
	assert(fd==17 && command==DRM_HAIKU_IOCTL_DEVICE_INFO);
	++queries;
	va_list args;
	va_start(args,command);
	struct drm_haiku_device_info* p=va_arg(args,struct drm_haiku_device_info*);
	assert(va_arg(args,size_t)==sizeof(*p));
	va_end(args);
	*p=(struct drm_haiku_device_info){128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,
		0x8039,0x030000,{4,0},{!identity,0}};
	return 0;
}
static bool intel_device_info_init_common(int id,bool skip,struct intel_device_info* d)
{
	assert(id==0x46d4 && !skip);
	d->ver=12;
	return accept;
}
static bool discover(int fd,struct intel_device_info* devinfo,int min_ver,int max_ver)
{
#include "pci.inc"
	return true;
}
int main(void)
{
	struct intel_device_info d={.no_hw=true};
	assert(!discover(17,&d,8,-1) && !d.ver);
	identity=true;
	assert(!discover(17,&d,8,-1));
	accept=true;
	assert(!discover(17,&d,13,-1));
	assert(!discover(17,&d,8,11));
	assert(discover(17,&d,8,-1));
	assert(!d.pci_domain && !d.pci_bus && d.pci_dev==2 && !d.pci_func);
	assert(d.pci_device_id==0x46d4 && !d.pci_revision_id && !d.no_hw && queries==5);
	puts("PASS Intel discovery from owned fd, same PCI ID and version limits, GPU=NOT_RUN");
}
