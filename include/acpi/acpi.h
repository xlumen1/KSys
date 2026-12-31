#pragma once

#include "../ksys.h"
#include "../types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct acpi_data {
	char signature[8];
	uint8_t checksum;
	char oemId[6];
	uint8_t revision;
	uint32_t rsdtAddress; // Deprecated since ACPI 2.0
	// ACPI 2.0+ Only
	uint32_t length;
	uint64_t xsdtAddress;
	uint8_t extendedChecksum;
	uint8_t reserved[3];
} __attribute__((packed));

struct acpi_xsdt_header {
	char signature[4];
	uint32_t length;
	uint8_t revision;
	uint8_t checksum;
	char oemId[6];
	char oemTableId[8];
	uint32_t oemRevision;
	uint32_t creatorId;
	uint32_t creatorRevision;
} __attribute__((packed));

struct acpi_pointers {
	void *apic;
	void *bgrt;
	void *bert;
	void *cpep;
	void *dsdt;
	void *ecdt;
	void *einj;
	void *erst;
	void *facp;
	void *facs;
	void *hest;
	void *hpet;
	void *mcfg;
	void *msct;
	void *mpst;
	void *pmtt;
	void *psdt;
	void *rasf;
	void *rsdt;
	void *sbst;
	void *slit;
	void *srat;
	void *ssdt;
	void *xsdt;
};

extern struct acpi_pointers gAcpiTables;

bool_t acpi_validate(void);
bool_t acpi_validateXsdt(void);
void acpi_init(void);

#ifdef __cplusplus
}
#endif
