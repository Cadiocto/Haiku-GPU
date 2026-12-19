// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <va/va.h>
#include "va_renku.h"

int main()
{
	const char* status=vaErrorStr(VA_STATUS_ERROR_INVALID_DISPLAY);
	int major=-1,minor=-1;
	const int other=open("/dev/null",O_RDONLY);
	const bool absent=other>=0 && !vaGetDisplayRenkuN150(other) && fcntl(other,F_GETFD)>=0;
	if (other>=0) close(other);
	const bool ok=absent && !vaGetDisplayRenkuN150(-1) &&VA_CHECK_VERSION(1,22,0) && status && status[0]
		&& vaInitialize(nullptr,&major,&minor)==VA_STATUS_ERROR_INVALID_DISPLAY
		&& vaTerminate(nullptr)==VA_STATUS_ERROR_INVALID_DISPLAY;
	printf("va_core=%s va_api=%s backend=not_selected gpu_decode=not_tested\n",
		ok ? "PASS" : "FAIL",VA_VERSION_S);
	return ok ? 0 : 1;
}
