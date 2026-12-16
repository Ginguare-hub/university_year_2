#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <sys/io.h>

#include "pci_c_header.h"

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA 0xCFC

/* Формирование адреса для доступа к конфигурационному пространству PCI */
static uint32_t pci_make_address(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg)
{
    return ((uint32_t)1 << 31) |
           ((uint32_t)bus << 16) |
           ((uint32_t)(dev & 0x1F) << 11) |
           ((uint32_t)(func & 0x07) << 8) |
           (reg & 0xFC);
}

/* Чтение 32-битного регистра конфигурационного пространства */
static uint32_t pci_read32(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg)
{
    outl(pci_make_address(bus, dev, func, reg), PCI_CONFIG_ADDRESS);
    return inl(PCI_CONFIG_DATA);
}

/* Чтение 16-битного значения из 32-битного регистра */
static uint16_t pci_read16(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg)
{
    uint32_t value = pci_read32(bus, dev, func, reg);
    int shift = (reg & 2) * 8;
    return (uint16_t)((value >> shift) & 0xFFFF);
}

/* Чтение 8-битного значения из 32-битного регистра */
static uint8_t pci_read8(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg)
{
    uint32_t value = pci_read32(bus, dev, func, reg);
    int shift = (reg & 3) * 8;
    return (uint8_t)((value >> shift) & 0xFF);
}

/* Проверка: существует ли устройство (Vendor ID != 0xFFFF) */
static int pci_device_exists(uint8_t bus, uint8_t dev, uint8_t func)
{
    uint16_t vendor_id = pci_read16(bus, dev, func, 0x00);
    return vendor_id != 0xFFFF;
}

/* Получение типа заголовка (младшие 7 бит, без бита multifunction) */
static uint8_t pci_get_header_type(uint8_t bus, uint8_t dev, uint8_t func)
{
    uint8_t header_type = pci_read8(bus, dev, func, 0x0E);
    return header_type & 0x7F;
}

/* Проверка: multifunction-устройство (бит 7 Header Type) */
static int pci_is_multifunction(uint8_t bus, uint8_t dev)
{
    uint8_t header_type = pci_read8(bus, dev, 0, 0x0E);
    return (header_type & 0x80) != 0;
}

/* Декодирование Interrupt Pin (для варианта 7, задание №6) */
static const char *decode_interrupt_pin(uint8_t pin)
{
    switch (pin)
    {
    case 0:
        return "not used";
    case 1:
        return "INTA#";
    case 2:
        return "INTB#";
    case 3:
        return "INTC#";
    case 4:
        return "INTD#";
    default:
        return "reserved";
    }
}

/* Декодирование Interrupt Line (для варианта 7, задание №7) */
static void print_interrupt_line(uint8_t line)
{
    if (line == 0xFF)
    {
        printf("Interrupt Line: 0xFF (not assigned / not used)\n");
    }
    else if (line <= 15)
    {
        printf("Interrupt Line: %u (IRQ%u)\n", line, line);
    }
    else
    {
        printf("Interrupt Line: %u (system-specific routing)\n", line);
    }
}

/* Печать общих полей устройства (п. 4.1 - 4.4 задания) */
static void print_common_info(const PciDb *db, uint8_t bus, uint8_t dev, uint8_t func)
{
    uint16_t vendor_id = pci_read16(bus, dev, func, 0x00);
    uint16_t device_id = pci_read16(bus, dev, func, 0x02);
    const char *vendor_name = pci_db_find_vendor(db, vendor_id);
    const char *device_name = pci_db_find_device(db, vendor_id, device_id);

    printf("Bus: %02Xh, Device: %02Xh, Function: %Xh\n", bus, dev, func);
    printf("Vendor ID: %04Xh\n", vendor_id);
    printf("Device ID: %04Xh\n", device_id);
    printf("Vendor: %s\n", vendor_name);
    printf("Device: %s\n", device_name);
}

/* Печать данных для устройства (Header Type = 0) — вариант 7: задания 6 и 7 */
static void print_type0_info(uint8_t bus, uint8_t dev, uint8_t func)
{
    uint8_t interrupt_line = pci_read8(bus, dev, func, 0x3C);
    uint8_t interrupt_pin = pci_read8(bus, dev, func, 0x3D);

    /* Задание 6: Interrupt Pin */
    printf("Interrupt Pin: %u (%s)\n", interrupt_pin, decode_interrupt_pin(interrupt_pin));

    /* Задание 7: Interrupt Line */
    print_interrupt_line(interrupt_line);
}

/* Печать данных для моста (Header Type = 1) — вариант 7: задание 8 */
static void print_type1_info(uint8_t bus, uint8_t dev, uint8_t func)
{
    uint32_t reg18 = pci_read32(bus, dev, func, 0x18);
    uint8_t primary_bus = (uint8_t)(reg18 & 0xFF);
    uint8_t secondary_bus = (uint8_t)((reg18 >> 8) & 0xFF);
    uint8_t subordinate_bus = (uint8_t)((reg18 >> 16) & 0xFF);

    printf("Primary Bus Number:      %u (0x%02X)\n", primary_bus, primary_bus);
    printf("Secondary Bus Number:    %u (0x%02X)\n", secondary_bus, secondary_bus);
    printf("Subordinate Bus Number:  %u (0x%02X)\n", subordinate_bus, subordinate_bus);
}

/* Обработка одной PCI-функции */
static void handle_function(const PciDb *db, uint8_t bus, uint8_t dev, uint8_t func)
{
    uint8_t header_type;

    if (!pci_device_exists(bus, dev, func))
    {
        return;
    }

    header_type = pci_get_header_type(bus, dev, func);

    printf("------------------------------------------------------------\n");
    print_common_info(db, bus, dev, func);
    printf("Header Type: 0x%02X\n", header_type);

    if (header_type == 0x00)
    {
        print_type0_info(bus, dev, func);
    }
    else if (header_type == 0x01)
    {
        print_type1_info(bus, dev, func);
    }
    else
    {
        printf("Header Type is not 0 or 1 (no individual variant output).\n");
    }

    printf("\n");
}

/* Перебор всех шин/устройств/функций PCI */
static void scan_pci_bus(const PciDb *db)
{
    unsigned int bus;
    unsigned int dev;
    unsigned int func;

    for (bus = 0; bus < 256; bus++)
    {
        for (dev = 0; dev < 32; dev++)
        {
            if (!pci_device_exists((uint8_t)bus, (uint8_t)dev, 0))
            {
                continue;
            }

            handle_function(db, (uint8_t)bus, (uint8_t)dev, 0);

            if (pci_is_multifunction((uint8_t)bus, (uint8_t)dev))
            {
                for (func = 1; func < 8; func++)
                {
                    handle_function(db, (uint8_t)bus, (uint8_t)dev, (uint8_t)func);
                }
            }
        }
    }
}

int main(void)
{
    PciDb db;

    pci_db_init(&db);

    /* Пробуем загрузить базу ID (файл рядом с программой) */
    if (pci_db_load(&db, "PCI_DEVS.TXT") != 0 &&
        pci_db_load(&db, "pci.ids") != 0 &&
        pci_db_load(&db, "pcidevs.txt") != 0)
    {
        printf("Warning: PCI_DEVS.TXT/pci.ids not found. Vendor/Device names will be unknown.\n\n");
    }

    /* Получение прав доступа к портам ввода-вывода (Linux, root) */
    if (iopl(3) != 0)
    {
        printf("I/O privilege level change error: %s\n", strerror(errno));
        printf("Try running under ROOT user.\n");
        return 1;
    }

    printf("PCI devices scan (Lab 4, Variant 7)\n\n");
    scan_pci_bus(&db);

    return 0;
}