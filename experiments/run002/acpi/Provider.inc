// SPDX-License-Identifier: MIT
// Included only inside the pinned ACPICA provider build, not in intel_extreme.
static bool
n150_valid_table_snapshot(const uint8* bytes, size_t length,const char* signature)
{
	const uint32 declared = uint32(bytes[4]) | (uint32(bytes[5]) << 8)
		| (uint32(bytes[6]) << 16) | (uint32(bytes[7]) << 24);
	if (memcmp(bytes, signature, 4) != 0 || declared != length)
		return false;
	uint8 sum = 0;
	for (size_t i = 0; i < length; i++)
		sum += bytes[i];
	return sum == 0;
}

static status_t
n150_snapshot_firmware_table(void* output,size_t capacity,size_t* lengthOut,
	const char* signature,size_t minimum,size_t maximum)
{
	if (!output || !lengthOut || capacity < maximum)
		return B_BAD_VALUE;
	uint8* staging = (uint8*)malloc(maximum);
	if (!staging)
		return B_NO_MEMORY;
	status_t result = B_ERROR;
	size_t length = 0;
	const ACPI_STATUS acquire = AcpiUtAcquireMutex(ACPI_MTX_TABLES);
	if (ACPI_SUCCESS(acquire)) {
		ACPI_TABLE_DESC* selected = NULL;
		const UINT32 count = AcpiGbl_RootTableList.CurrentTableCount;
		result = B_ENTRY_NOT_FOUND;
		if (count > AcpiGbl_RootTableList.MaxTableCount
			|| (count != 0 && !AcpiGbl_RootTableList.Tables)) {
			result = B_BAD_DATA;
		} else {
			for (UINT32 i = 0; i < count; i++) {
				ACPI_TABLE_DESC* entry = &AcpiGbl_RootTableList.Tables[i];
				if (!entry->Address || memcmp(entry->Signature.Ascii, signature, 4))
					continue;
				if (selected) {
					result = B_NAME_IN_USE;
					selected = NULL;
					break;
				}
				selected = entry;
			}
			if (selected) {
				length = selected->Length; // Descriptor extent, not the table header.
				if (length < minimum || length > maximum) {
					result = B_BUFFER_OVERFLOW;
				} else if ((selected->Flags & ACPI_TABLE_ORIGIN_MASK)
						!= ACPI_TABLE_ORIGIN_INTERNAL_PHYSICAL
					|| selected->ValidationCount >= ACPI_MAX_TABLE_VALIDATIONS - 1) {
					result = B_NOT_SUPPORTED;
				} else {
					ACPI_TABLE_HEADER* table = NULL;
					const ACPI_STATUS status = AcpiTbGetTable(selected, &table);
					result = B_ERROR;
					if (ACPI_SUCCESS(status)) {
						if (table && selected->Length == length) {
							memcpy(staging, table, length);
							result = B_OK;
						}
						AcpiTbPutTable(selected);
					}
				}
			}
		}
		if (ACPI_FAILURE(AcpiUtReleaseMutex(ACPI_MTX_TABLES)))
			result = B_ERROR;
	}
	if (result == B_OK && !n150_valid_table_snapshot(staging,length,signature))
		result = B_BAD_DATA;
	if (result == B_OK) {
		memcpy(output, staging, length);
		*lengthOut = length;
	}
	free(staging);
	return result;
}


status_t
n150_snapshot_dmar(void* output,size_t capacity,size_t* lengthOut)
{
	return n150_snapshot_firmware_table(output,capacity,lengthOut,"DMAR",48,RENKU_N150_DMAR_CAPACITY);
}

status_t
n150_snapshot_mcfg(void* output,size_t capacity,size_t* lengthOut)
{
	// Candidate admission supports exactly one root bridge allocation.
	return n150_snapshot_firmware_table(output,capacity,lengthOut,"MCFG",60,60);
}
