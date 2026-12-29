// SPDX-License-Identifier: MIT
// Report files only. No link to the Interface Kit benchmark or device APIs.
#include "N150SuiteArchive.h"
#include "N150SuiteStats.h"
int main(int argc,char** argv)
{
	if (argc!=2) return 2;
	if (!strcmp(argv[1],"archive"))
		return n150_archive::save("/boot/home/Desktop/N150-Results",
			"/boot/home/Desktop/N150-Results.zip");
	if (!strcmp(argv[1],"cpu")) return n150SuiteStats("/boot/home/Desktop/N150-Results/cpu.log");
	if (!strcmp(argv[1],"server")) return n150SuiteStats("/boot/home/Desktop/N150-Results/server.log");
	return 2;
}
