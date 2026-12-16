#ifndef PCI_C_HEADER_H
#define PCI_C_HEADER_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_NAME_LEN 128
#define MAX_VENDORS  4096
#define MAX_DEVICES  16384

typedef struct {
    uint16_t id;
    char name[MAX_NAME_LEN];
} PciVendor;

typedef struct {
    uint16_t vendor_id;
    uint16_t device_id;
    char name[MAX_NAME_LEN];
} PciDevice;

typedef struct {
    PciVendor vendors[MAX_VENDORS];
    int vendor_count;
    PciDevice devices[MAX_DEVICES];
    int device_count;
} PciDb;

/* Убирает символ перевода строки в конце строки */
static void trim_newline(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

/* Инициализация пустой базы */
static void pci_db_init(PciDb *db)
{
    db->vendor_count = 0;
    db->device_count = 0;
}

/*
 * Загрузка базы из PCI_DEVS.TXT / pci.ids.
 * Формат (упрощённо):
 *   VVVV  Vendor Name
 *   \tDDDD  Device Name
 * Строки с '#' и пустые строки пропускаются.
 */
static int pci_db_load(PciDb *db, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[512];
    uint16_t current_vendor = 0xFFFF;
    int has_vendor = 0;

    if (f == NULL) {
        return -1;
    }

    while (fgets(line, sizeof(line), f) != NULL) {
        unsigned int id = 0;
        unsigned int dev_id = 0;
        char name[MAX_NAME_LEN];

        trim_newline(line);

        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        /* Подстрока устройства (начинается с табуляции): \tDDDD  Name */
        if (line[0] == '\t' && line[1] != '\t' && has_vendor) {
            if (sscanf(line + 1, "%4x %[^\n]", &dev_id, name) == 2) {
                if (db->device_count < MAX_DEVICES) {
                    db->devices[db->device_count].vendor_id = current_vendor;
                    db->devices[db->device_count].device_id = (uint16_t)dev_id;
                    strncpy(db->devices[db->device_count].name, name, MAX_NAME_LEN - 1);
                    db->devices[db->device_count].name[MAX_NAME_LEN - 1] = '\0';
                    db->device_count++;
                }
            }
            continue;
        }

        /* Строка производителя: VVVV  Name */
        if (line[0] != '\t') {
            if (sscanf(line, "%4x %[^\n]", &id, name) == 2) {
                current_vendor = (uint16_t)id;
                has_vendor = 1;

                if (db->vendor_count < MAX_VENDORS) {
                    db->vendors[db->vendor_count].id = current_vendor;
                    strncpy(db->vendors[db->vendor_count].name, name, MAX_NAME_LEN - 1);
                    db->vendors[db->vendor_count].name[MAX_NAME_LEN - 1] = '\0';
                    db->vendor_count++;
                }
            } else {
                has_vendor = 0;
            }
        }
    }

    fclose(f);
    return 0;
}

/* Поиск имени производителя по Vendor ID */
static const char *pci_db_find_vendor(const PciDb *db, uint16_t vendor_id)
{
    int i;
    for (i = 0; i < db->vendor_count; i++) {
        if (db->vendors[i].id == vendor_id) {
            return db->vendors[i].name;
        }
    }
    return "Unknown vendor";
}

/* Поиск имени устройства по Vendor ID + Device ID */
static const char *pci_db_find_device(const PciDb *db, uint16_t vendor_id, uint16_t device_id)
{
    int i;
    for (i = 0; i < db->device_count; i++) {
        if (db->devices[i].vendor_id == vendor_id &&
            db->devices[i].device_id == device_id) {
            return db->devices[i].name;
        }
    }
    return "Unknown device";
}

#endif /* PCI_C_HEADER_H */