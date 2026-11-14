#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "vm/blockdev.h"

enum {
    ATA_SR_ERR  = 0x01,
    ATA_SR_DRQ  = 0x08,
    ATA_SR_DRDY = 0x40,
    ATA_SR_BSY  = 0x80
};

typedef struct ata_device {
    blockdev_t disk;
    uint8_t error, features;
    uint8_t sector_count;
    uint8_t lba_low, lba_mid, lba_high;
    uint8_t drive_head;
    uint8_t status;
    uint8_t command;
    uint8_t control;
    uint16_t data[256];
    unsigned data_index;
    unsigned data_words;
    uint32_t transfer_lba;
    uint16_t transfer_remaining;
    bool identify_active;
    bool read_active;
} ata_device_t;

void ata_init(ata_device_t *a);
void ata_reset(ata_device_t *a);
bool ata_attach(ata_device_t *a, const char *path);
bool ata_attach_raw(ata_device_t *a, const char *path); /* compatibility */
void ata_detach(ata_device_t *a);
uint8_t ata_io_read8(ata_device_t *a, uint16_t port);
uint16_t ata_io_read16(ata_device_t *a, uint16_t port);
void ata_io_write8(ata_device_t *a, uint16_t port, uint8_t value);
void ata_io_write16(ata_device_t *a, uint16_t port, uint16_t value);
