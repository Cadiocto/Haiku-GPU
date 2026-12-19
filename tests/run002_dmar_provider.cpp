// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using uint8 = uint8_t;
using uint32 = uint32_t;
using UINT32 = uint32_t;
using status_t = int;
using ACPI_STATUS = int;
enum { B_OK, B_ERROR = -1, B_BAD_VALUE = -2, B_NO_MEMORY = -3,
	B_ENTRY_NOT_FOUND = -4, B_BAD_DATA = -5, B_NAME_IN_USE = -6,
	B_BUFFER_OVERFLOW = -7, B_NOT_SUPPORTED = -8 };
enum { ACPI_MTX_TABLES, ACPI_TABLE_ORIGIN_MASK = 3,
	ACPI_TABLE_ORIGIN_INTERNAL_PHYSICAL = 1, ACPI_MAX_TABLE_VALIDATIONS = 65535 };
#define RENKU_N150_DMAR_CAPACITY 4096
#define ACPI_SUCCESS(x) ((x) == 0)
#define ACPI_FAILURE(x) ((x) != 0)
struct ACPI_TABLE_HEADER { uint8 bytes[60]; };
struct ACPI_TABLE_DESC {
	uint64_t Address;
	struct { char Ascii[4]; } Signature;
	unsigned Length, Flags, ValidationCount;
};
static ACPI_TABLE_DESC entries[2];
static struct {
	UINT32 CurrentTableCount, MaxTableCount;
	ACPI_TABLE_DESC* Tables;
} AcpiGbl_RootTableList{1, 2, entries};
static ACPI_TABLE_HEADER raw;
static bool locked, failGet;
static unsigned putsCount;
static ACPI_STATUS AcpiUtAcquireMutex(int) { assert(!locked); locked = true; return 0; }
static ACPI_STATUS AcpiUtReleaseMutex(int) { assert(locked); locked = false; return 0; }
static ACPI_STATUS AcpiTbGetTable(ACPI_TABLE_DESC* d, ACPI_TABLE_HEADER** table)
{
	assert(locked && d == &entries[0]);
	if (failGet) return 1;
	d->ValidationCount++;
	*table = &raw;
	return 0;
}
static void AcpiTbPutTable(ACPI_TABLE_DESC* d)
{
	assert(locked && d->ValidationCount == 1);
	d->ValidationCount--; ++putsCount;
}
#include "../experiments/run002/acpi/Provider.inc"

int main()
{
	entries[0] = {0x1000, {{'D','M','A','R'}}, 48, 1, 0};
	memcpy(raw.bytes, "DMAR", 4);
	raw.bytes[4] = 48;
	for (unsigned i = 0; i < 48; i++)
		if (i != 9) raw.bytes[9] -= raw.bytes[i];
	uint8 output[4096];
	memset(output, 0xff, sizeof(output));
	size_t actual = SIZE_MAX;
	AcpiGbl_RootTableList.CurrentTableCount = 0;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_ENTRY_NOT_FOUND);
	AcpiGbl_RootTableList.CurrentTableCount = 2;
	entries[1] = entries[0];
	entries[1].Address = 0x2000;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_NAME_IN_USE);
	AcpiGbl_RootTableList.CurrentTableCount = 1;
	entries[0].Length = 47;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_BUFFER_OVERFLOW);
	entries[0].Length = 48;
	failGet = true;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_ERROR);
	assert(actual == SIZE_MAX && putsCount == 0 && output[0] == 0xff);
	failGet = false;
	raw.bytes[9]++;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_BAD_DATA);
	assert(actual == SIZE_MAX && putsCount == 1 && output[0] == 0xff);
	raw.bytes[9]--;
	assert(n150_snapshot_dmar(output, sizeof(output), &actual) == B_OK);
	assert(actual == 48 && putsCount == 2 && !locked
		&& entries[0].ValidationCount == 0 && memcmp(output, &raw, actual) == 0
		&& output[48] == 0xff);
	assert(n150_snapshot_mcfg(output,sizeof(output),&actual)==B_ENTRY_NOT_FOUND);
	memcpy(entries[0].Signature.Ascii,"MCFG",4);
	memcpy(raw.bytes,"MCFG",4);
	raw.bytes[4]=60;
	raw.bytes[9]=0;
	uint8 sum=0;
	for (auto b:raw.bytes) sum+=b;
	raw.bytes[9]=uint8(-sum);
	assert(n150_snapshot_mcfg(output,sizeof(output),&actual)==B_BUFFER_OVERFLOW);
	entries[0].Length=60;
	assert(n150_snapshot_mcfg(output,59,&actual)==B_BAD_VALUE);
	assert(n150_snapshot_mcfg(output,sizeof(output),&actual)==B_OK
		&& actual==60 && putsCount==3 && !locked && entries[0].ValidationCount==0);
	entries[1]=entries[0];
	AcpiGbl_RootTableList.CurrentTableCount=2;
	assert(n150_snapshot_mcfg(output,sizeof(output),&actual)==B_NAME_IN_USE && putsCount==3);
	puts("PASS: mock ACPICA DMAR and MCFG snapshots, extent, uniqueness, balanced references and errors");
}
