// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_AUTHORITY_PATH_H
#define RENKU_RUN002_NATIVE_AUTHORITY_PATH_H
#include <module.h>
// Haiku resolves the prefix to an add-on file on disk. A provider in
// another image cannot reliably publish a sibling of the consumer by
// name alone. Keep the two legacy names for existing independent owners.
#define RENKU_BOARD_QUALIFICATION "generic/n150_platform_46d4_contract/qualification/v1"
#define RENKU_BOARD_IRIS "generic/n150_platform_46d4_contract/iris_authority/v1"
#define RENKU_BOARD_MEDIA "generic/n150_platform_46d4_contract/media_authority/v1"

namespace n150_copy {
template<class T>
status_t acquireAuthority(const char* primary,const char* secondary,
	const char*& held,T*& value)
{
	if (held || value) return B_BAD_VALUE;
	module_info* info=nullptr;
	const char* name=primary;
	status_t rc=get_module(name,&info);
#ifdef N150_DESKTOP_LIVE_PORTS
	// A present provider owns its decision, even for an invalid table.
	// Fall back only if Haiku found no initialized module under that name.
	if (rc==B_ENTRY_NOT_FOUND && !info) {
		name=secondary;
		rc=get_module(name,&info);
	}
#else
	(void)secondary;
#endif
	if (rc!=B_OK) return info ? B_BAD_DATA:rc;
	held=name;
	value=reinterpret_cast<T*>(info);
	return B_OK;
}
}
#endif
