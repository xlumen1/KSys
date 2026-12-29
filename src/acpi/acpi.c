#include "acpi/acpi.h"

struct acpi_pointers gAcpiTables = {0};

bool_t acpi_checksum(const void *ptr, size_t length) {
	const uint8_t *bytes = ptr;
	uint8_t sum = 0;
	for (size_t i = 0; i < length; i++) {
		sum += bytes[i];
	}
	return sum == 0;
}

bool_t acpi_validate(void) {
	char *ptr = gBootInfo->acpiTableAddress;
	struct acpi_data *data = gBootInfo->acpiTableAddress;

	char sig[8] = {'R', 'S', 'D', ' ', 'P', 'T', 'R', ' '};
	for (size_t i = 0; i < sizeof(sig); i++) {
		if (ptr[i] != sig[i]) {
			return FALSE;
		}
	}

	// Basic Checksum
	if (!acpi_checksum(ptr, 20)) {
		return FALSE;
	}

	if (data->revision < 2) {
		return TRUE; // Already valid
	}

	if (data->length < 36) return FALSE;
	if (!acpi_checksum(ptr, data->length)) return FALSE; // Extented Checksum

	return TRUE;
}

bool_t acpi_validateXsdt(void) {
	struct acpi_data *rootTable = gBootInfo->acpiTableAddress;
	struct acpi_xsdt_header *data = (void *)rootTable->xsdtAddress;
	char *ptr = (void *)data;

	char sig[4] = {'X', 'S', 'D', 'T'};
	for (size_t i = 0; i < sizeof(sig); i++) {
		if (data->signature[i] != sig[i]) return FALSE;
	}

	if (!acpi_checksum(ptr, data->length)) return FALSE;

	return TRUE;
}

void acpi_init(void) {
	
}
