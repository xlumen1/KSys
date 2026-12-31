#include "acpi/acpi.h"
#include "ksys.h"
#include "types.h"
#include "util.h"

#include "terminal/terminal.h"

struct acpi_pointers gAcpiTables = {0};

static void print_hex(const char *label, uint64_t value) {
	char buf[19] = "0x";
	for (int i = 0; i < 16; i++)
		buf[2 + i] = "0123456789ABCDEF"[(value >> (60 - 4 * i)) & 0xF];
	buf[18] = '\0';
	terminal_print(label);
	terminal_print(buf);
	terminal_print("\n");
}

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

	if (rootTable->revision < 2 || !rootTable->xsdtAddress) return FALSE;

	char sig[4] = {'X', 'S', 'D', 'T'};
	for (size_t i = 0; i < sizeof(sig); i++) {
		if (data->signature[i] != sig[i]) return FALSE;
	}

	if (!acpi_checksum(ptr, data->length)) return FALSE;

	return TRUE;
}

static bool_t sig_is(const struct acpi_xsdt_header *h, const char *sig) {
	for (size_t i = 0; i < 4; i++) {
		if (h->signature[i] != sig[i]) return FALSE;
	}
	return TRUE;
}

static void *check_table(uint64_t addr) {
	if (!addr) return 0;

	struct acpi_xsdt_header *h = (void *)addr;
	if (h->length < sizeof(*h) || !acpi_checksum(h, h->length)) return 0;
	return h;
}

static void parse_fadt(const struct acpi_xsdt_header *fadt) {
	const uint8_t *p = (const uint8_t *)fadt;
	uint32_t facs32 = 0, dsdt32 = 0;
	uint64_t facs64 = 0, dsdt64 = 0;

	if (fadt->length >= 44) {
		memcpy(&facs32, p + 36, 4);
		memcpy(&dsdt32, p + 40, 4);
	}
	if (fadt->length >= 148) {
		memcpy(&facs64, p + 132, 8);
		memcpy(&dsdt64, p + 140, 8);
	}

	// Prefer the 64-bit fields. FACS has no checksum.
	gAcpiTables.facs = (void *)(facs64 ? facs64 : (uint64_t)facs32);
	gAcpiTables.dsdt = check_table(dsdt64 ? dsdt64 : (uint64_t)dsdt32);
}


void acpi_init(void) {
	struct acpi_data *rsdt = gBootInfo->acpiTableAddress;
	struct acpi_xsdt_header *xsdt = (void *)rsdt->xsdtAddress;

	gAcpiTables.xsdt = xsdt;
	gAcpiTables.rsdt = (void *)(uint64_t)rsdt->rsdtAddress;

	const struct { const char *sig; void **slot; } known[] = {
		{"APIC", &gAcpiTables.apic}, {"BGRT", &gAcpiTables.bgrt},
		{"BERT", &gAcpiTables.bert}, {"CPEP", &gAcpiTables.cpep},
		{"ECDT", &gAcpiTables.ecdt}, {"EINJ", &gAcpiTables.einj},
		{"ERST", &gAcpiTables.erst}, {"FACP", &gAcpiTables.facp},
		{"HEST", &gAcpiTables.hest}, {"HPET", &gAcpiTables.hpet},
		{"MCFG", &gAcpiTables.mcfg}, {"MSCT", &gAcpiTables.msct},
		{"MPST", &gAcpiTables.mpst}, {"PMTT", &gAcpiTables.pmtt},
		{"PSDT", &gAcpiTables.psdt}, {"RASF", &gAcpiTables.rasf},
		{"SBST", &gAcpiTables.sbst}, {"SLIT", &gAcpiTables.slit},
		{"SRAT", &gAcpiTables.srat}, {"SSDT", &gAcpiTables.ssdt}
	};

	size_t count = (xsdt->length - sizeof(*xsdt)) / 8;
	const uint8_t *entries = (const uint8_t *)xsdt + sizeof(*xsdt);

	print_hex("acpi_init xsdt: ", (uint64_t)xsdt);
	print_hex("xsdt length: ", xsdt->length);
	print_hex("entry count: ", count);

	for (size_t i = 0; i < count; i++) {
		uint64_t addr;
		memcpy(&addr, entries + i * 8, 8);
		print_hex("addr: ", addr);

		if (addr) {
			struct acpi_xsdt_header *t = (void *)addr;
			terminal_write(t->signature, 4);
			terminal_sendchar('\n');
			print_hex("length: ", t->length);

			uint8_t sum = 0;
			for (size_t k = 0; k < t->length && k < 0x10000; k++)
				sum += ((const uint8_t *)t)[k];
			print_hex("sum: ", sum);
		}
		terminal_flush();


		struct acpi_xsdt_header *h = check_table(addr);
		if (!h) continue;

		terminal_write(h->signature, 4);
		terminal_sendchar('\n');

		for (size_t j = 0; j < sizeof(known) / sizeof(known[0]); j++) {
			if (sig_is(h, known[j].sig) && !*known[j].slot) {
				*known[j].slot = h;
			}
		}

		if (sig_is(h, "FACP")) parse_fadt(h);
	}
	terminal_flush();
}
