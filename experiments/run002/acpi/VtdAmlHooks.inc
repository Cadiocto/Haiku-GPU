// SPDX-License-Identifier: MIT
#include <kernel.h>
#include <util/AutoLock.h>
#include "NativeAmlVtd.h"
#include "VtdAmlHooks.h"

namespace {
spinlock sN150AmlLock=B_SPINLOCK_INITIALIZER;
n150_copy::VtdAmlFence sN150Aml;
using n150_copy::AmlWriter;
bool beginN150Aml(AmlWriter kind,uint64_t address=0,uint64_t bytes=1)
{
	InterruptsSpinLocker _(sN150AmlLock);
	if (gKernelShutdown) sN150Aml.terminal();
	return sN150Aml.begin(kind,address,bytes);
}
void terminalN150Aml()
{
	InterruptsSpinLocker _(sN150AmlLock);
	sN150Aml.terminal();
}
status_t holdN150Aml(uint64_t epoch,const n150_copy::AmlRange* r,size_t n)
{
	InterruptsSpinLocker _(sN150AmlLock);
	return !gKernelShutdown && sN150Aml.hold(epoch,r,n) ? B_OK : B_BUSY;
}
bool liveN150Aml(uint64_t epoch)
{
	InterruptsSpinLocker _(sN150AmlLock);
	return !gKernelShutdown && sN150Aml.live(epoch);
}
status_t dropN150Aml(uint64_t epoch)
{
	InterruptsSpinLocker _(sN150AmlLock);
	return sN150Aml.drop(epoch) ? B_OK : B_BUSY;
}
status_t n150AmlOps(int32 op,...)
{
	if (op==B_MODULE_INIT) return B_OK;
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	InterruptsSpinLocker _(sN150AmlLock);
	return sN150Aml.resident() ? B_BUSY : B_OK;
}
}
n150_aml_vtd_info gN150AmlVtd={{RENKU_N150_AML_VTD,0,n150AmlOps},
	holdN150Aml,liveN150Aml,dropN150Aml};
extern "C" int n150_aml_memory_begin(uint64_t at,uint64_t n)
{
	return beginN150Aml(AmlWriter::SystemMemory,at,n);
}
extern "C" void n150_aml_write_end()
{
	InterruptsSpinLocker _(sN150AmlLock);
	sN150Aml.end();
}
bool n150_aml_power_begin(bool terminal)
{
	if (terminal) terminalN150Aml();
	return beginN150Aml(AmlWriter::Power);
}
bool n150_aml_pci_begin() { return beginN150Aml(AmlWriter::Pci); }
bool n150_aml_config_port_begin() { return beginN150Aml(AmlWriter::ConfigPort); }
