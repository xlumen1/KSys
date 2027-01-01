#include "acpi/acpi.h"
#include "ksys.h"
#include "mm/phys.h"
#include "types.h"
#include "util.h"

#include "terminal/terminal.h"

struct AcpiPointers g_acpi_tables = {0};

static void printHex(const char *label, uint64_t value) {
    char buf[19] = "0x";
    for (int i = 0; i < 16; i++) {
        buf[2 + i] = "0123456789ABCDEF"[(value >> (60U - (4U * i))) & 0xFU];
    }
    buf[18] = '\0';
    terminalPrint(label);
    terminalPrint(buf);
    terminalPrint("\n");
}

static bool_t acpiChecksum(const void *ptr, size_t length) {
    const uint8_t *bytes = ptr;
    uint8_t sum = 0;
    for (size_t i = 0; i < length; i++) {
        sum += bytes[i];
    }
    return sum == 0;
}

bool_t acpiValidate() {
    char *ptr = physToVirt(g_boot_info->acpiTableAddress);
    struct AcpiData *data = physToVirt(g_boot_info->acpiTableAddress);

    char sig[8] = {'R', 'S', 'D', ' ', 'P', 'T', 'R', ' '};
    for (size_t i = 0; i < sizeof(sig); i++) {
        if (ptr[i] != sig[i]) {
            return FALSE;
        }
    }

    // Basic Checksum
    if (!acpiChecksum(ptr, 20)) {
        return FALSE;
    }

    if (data->revision < 2) {
        return TRUE; // Already valid
    }

    if (data->length < 36) {
        return FALSE;
    }
    if (!acpiChecksum(ptr, data->length)) {
        return FALSE;
    } // Extented Checksum

    return TRUE;
}

bool_t acpiValidateXsdt(void) {
    struct AcpiData *root_table = physToVirt(g_boot_info->acpiTableAddress);
    struct AcpiXsdtHeader *data = physToVirt(root_table->xsdtAddress);
    char *ptr = (void *)data;

    if (root_table->revision < 2 || !root_table->xsdtAddress) {
        return FALSE;
    }

    char sig[4] = {'X', 'S', 'D', 'T'};
    for (size_t i = 0; i < sizeof(sig); i++) {
        if (data->signature[i] != sig[i]) {
            return FALSE;
        }
    }

    if (!acpiChecksum(ptr, data->length)) {
        return FALSE;
    }

    return TRUE;
}

static bool_t sigIs(const struct AcpiXsdtHeader *header, const char *sig) {
    for (size_t i = 0; i < 4; i++) {
        if (header->signature[i] != sig[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

static void *checkTable(uint64_t addr) {
    if (!addr) {
        return nullptr;
    }

    struct AcpiXsdtHeader *header = physToVirt(addr);
    if (header->length < sizeof(*header) || !acpiChecksum(header, header->length)) {
        return nullptr;
    }
    return header;
}

static void parseFadt(const struct AcpiXsdtHeader *fadt) {
    const uint8_t *fadt_ptr = (const uint8_t *)fadt;
    uint32_t facs32 = 0;
    uint32_t dsdt32 = 0;
    uint64_t facs64 = 0;
    uint64_t dsdt64 = 0;

    if (fadt->length >= 44) {
        memcpy(&facs32, fadt_ptr + 36, 4);
        memcpy(&dsdt32, fadt_ptr + 40, 4);
    }
    if (fadt->length >= 148) {
        memcpy(&facs64, fadt_ptr + 132, 8);
        memcpy(&dsdt64, fadt_ptr + 140, 8);
    }

    // Prefer the 64-bit fields. FACS has no checksum.
    g_acpi_tables.facs = physToVirtOrNull(facs64 ? facs64 : (uint64_t)facs32);
    g_acpi_tables.dsdt = checkTable(dsdt64 ? dsdt64 : (uint64_t)dsdt32);
}

void acpiInit(void) {
    struct AcpiData *rsdt = physToVirt(g_boot_info->acpiTableAddress);
    struct AcpiXsdtHeader *xsdt = physToVirt(rsdt->xsdtAddress);

    g_acpi_tables.xsdt = xsdt;
    g_acpi_tables.rsdt = physToVirtOrNull(rsdt->rsdtAddress);

    const struct {
        const char *sig;
        void **slot;
    } known[] = {
        {"APIC", &g_acpi_tables.apic}, {"BGRT", &g_acpi_tables.bgrt}, {"BERT", &g_acpi_tables.bert},
        {"CPEP", &g_acpi_tables.cpep}, {"ECDT", &g_acpi_tables.ecdt}, {"EINJ", &g_acpi_tables.einj},
        {"ERST", &g_acpi_tables.erst}, {"FACP", &g_acpi_tables.facp}, {"HEST", &g_acpi_tables.hest},
        {"HPET", &g_acpi_tables.hpet}, {"MCFG", &g_acpi_tables.mcfg}, {"MSCT", &g_acpi_tables.msct},
        {"MPST", &g_acpi_tables.mpst}, {"PMTT", &g_acpi_tables.pmtt}, {"PSDT", &g_acpi_tables.psdt},
        {"RASF", &g_acpi_tables.rasf}, {"SBST", &g_acpi_tables.sbst}, {"SLIT", &g_acpi_tables.slit},
        {"SRAT", &g_acpi_tables.srat}, {"SSDT", &g_acpi_tables.ssdt},
    };

    size_t count = (xsdt->length - sizeof(*xsdt)) / 8;
    const uint8_t *entries = (const uint8_t *)xsdt + sizeof(*xsdt);

    printHex("acpi_init xsdt: ", (uint64_t)xsdt);
    printHex("xsdt length: ", xsdt->length);
    printHex("entry count: ", count);

    for (size_t i = 0; i < count; i++) {
        uint64_t addr;
        memcpy(&addr, entries + (i * 8), 8);
        printHex("addr: ", addr);

        if (addr) {
            struct AcpiXsdtHeader *header = physToVirt(addr);
            terminalWrite(header->signature, 4);
            terminalSendchar('\n');
            printHex("length: ", header->length);

            uint8_t sum = 0;
            for (size_t k = 0; k < header->length && k < 0x10000; k++) {
                sum += ((const uint8_t *)header)[k];
            }
            printHex("sum: ", sum);
        }
        terminalFlush();

        struct AcpiXsdtHeader *header = checkTable(addr);
        if (!header) {
            continue;
        }

        terminalWrite(header->signature, 4);
        terminalSendchar('\n');

        for (size_t j = 0; j < sizeof(known) / sizeof(known[0]); j++) {
            if (sigIs(header, known[j].sig) && !*known[j].slot) {
                *known[j].slot = header;
            }
        }

        if (sigIs(header, "FACP")) {
            parseFadt(header);
        }
    }
    terminalFlush();
}
