#include "vm/ata.h"
#include <string.h>

static void ata_model_word_string(uint16_t *dst, unsigned words, const char *s)
{
    unsigned i;
    for (i = 0; i < words; ++i) {
        uint8_t a = ' ', b = ' ';
        if (*s) a = (uint8_t)*s++;
        if (*s) b = (uint8_t)*s++;
        dst[i] = (uint16_t)(((uint16_t)a << 8) | b);
    }
}

static bool ata_master_selected(const ata_device_t *a)
{
    return a && (a->drive_head & 0x10u) == 0u;
}

static uint32_t ata_lba28(const ata_device_t *a)
{
    return ((uint32_t)(a->drive_head & 0x0Fu) << 24) |
           ((uint32_t)a->lba_high << 16) |
           ((uint32_t)a->lba_mid << 8) |
           (uint32_t)a->lba_low;
}

static void ata_finish_data(ata_device_t *a)
{
    a->data_index = 0;
    a->data_words = 0;
    a->identify_active = false;
    a->read_active = false;
    a->status = a->disk.attached ? ATA_SR_DRDY : 0u;
}

static void ata_prepare_identify(ata_device_t *a)
{
    uint64_t n;
    memset(a->data, 0, sizeof(a->data));
    a->data[0] = 0x0040u;        /* fixed disk */
    a->data[1] = 1024u;          /* legacy geometry hint */
    a->data[3] = 16u;
    a->data[6] = 63u;
    ata_model_word_string(&a->data[10], 10, "X86NODE000000000001");
    ata_model_word_string(&a->data[23], 4, "0.1 ");
    ata_model_word_string(&a->data[27], 20, "X86 VIRTUAL ATA DISK");
    a->data[49] = 0x0200u;       /* LBA supported */
    n = a->disk.sector_count;
    if (n > 0x0FFFFFFFu) n = 0x0FFFFFFFu;
    a->data[60] = (uint16_t)(n & 0xFFFFu);
    a->data[61] = (uint16_t)((n >> 16) & 0xFFFFu);
    a->data_index = 0;
    a->data_words = 256;
    a->identify_active = true;
    a->read_active = false;
    a->error = 0;
    a->status = ATA_SR_DRDY | ATA_SR_DRQ;
}

static bool ata_load_sector(ata_device_t *a, uint32_t lba)
{
    uint8_t raw[512];
    unsigned i;
    if (!blockdev_read(&a->disk, lba, 1, raw)) return false;
    for (i = 0; i < 256u; ++i)
        a->data[i] = (uint16_t)(raw[i * 2u] | ((uint16_t)raw[i * 2u + 1u] << 8));
    a->data_index = 0;
    a->data_words = 256;
    a->status = ATA_SR_DRDY | ATA_SR_DRQ;
    return true;
}

static void ata_command_read(ata_device_t *a)
{
    uint16_t count;
    uint32_t lba;
    if (!a->disk.attached) { a->status = 0; return; }
    lba = ata_lba28(a);
    count = a->sector_count ? a->sector_count : 256u;
    if ((uint64_t)lba + count > a->disk.sector_count || !ata_load_sector(a, lba)) {
        a->error = 0x04u; /* ABRT */
        a->status = ATA_SR_DRDY | ATA_SR_ERR;
        return;
    }
    a->transfer_lba = lba;
    a->transfer_remaining = count;
    a->read_active = true;
    a->identify_active = false;
}

void ata_init(ata_device_t *a)
{
    if (!a) return;
    memset(a, 0, sizeof(*a));
    blockdev_init(&a->disk);
}

void ata_reset(ata_device_t *a)
{
    if (!a) return;
    a->error = a->features = 0;
    a->sector_count = 1u;
    a->lba_low = 1u;
    a->lba_mid = a->lba_high = 0u;
    a->drive_head = 0xE0u;
    a->command = a->control = 0;
    a->data_index = a->data_words = 0;
    a->transfer_lba = 0;
    a->transfer_remaining = 0;
    a->identify_active = a->read_active = false;
    a->status = a->disk.attached ? ATA_SR_DRDY : 0u;
}

bool ata_attach(ata_device_t *a, const char *path)
{
    if (!a) return false;
    if (!blockdev_attach(&a->disk, path, false)) return false;
    ata_reset(a);
    return true;
}

bool ata_attach_raw(ata_device_t *a, const char *path)
{
    return ata_attach(a, path);
}

void ata_detach(ata_device_t *a)
{
    if (!a) return;
    blockdev_detach(&a->disk);
    ata_reset(a);
}

static uint16_t ata_data_read(ata_device_t *a)
{
    uint16_t v;
    if (!a || !(a->status & ATA_SR_DRQ) || a->data_index >= a->data_words)
        return 0xFFFFu;
    v = a->data[a->data_index++];
    if (a->data_index >= a->data_words) {
        if (a->read_active && a->transfer_remaining > 0u) {
            a->transfer_remaining--;
            if (a->transfer_remaining > 0u) {
                a->transfer_lba++;
                if (!ata_load_sector(a, a->transfer_lba)) {
                    a->error = 0x04u;
                    a->status = ATA_SR_DRDY | ATA_SR_ERR;
                    a->read_active = false;
                }
            } else {
                ata_finish_data(a);
            }
        } else {
            ata_finish_data(a);
        }
    }
    return v;
}

uint8_t ata_io_read8(ata_device_t *a, uint16_t port)
{
    if (!a) return 0xFFu;
    if ((!a->disk.attached || !ata_master_selected(a)) && port != 0x1F6u) return 0u;
    switch (port) {
        case 0x1F0: return (uint8_t)(ata_data_read(a) & 0xFFu);
        case 0x1F1: return a->error;
        case 0x1F2: return a->sector_count;
        case 0x1F3: return a->lba_low;
        case 0x1F4: return a->lba_mid;
        case 0x1F5: return a->lba_high;
        case 0x1F6: return a->drive_head;
        case 0x1F7: return a->status;
        case 0x3F6: return a->status;
        default: return 0xFFu;
    }
}

uint16_t ata_io_read16(ata_device_t *a, uint16_t port)
{
    if (!a) return 0xFFFFu;
    if (port == 0x1F0u) return ata_data_read(a);
    return (uint16_t)ata_io_read8(a, port);
}

void ata_io_write8(ata_device_t *a, uint16_t port, uint8_t value)
{
    if (!a) return;
    switch (port) {
        case 0x1F1: a->features = value; break;
        case 0x1F2: a->sector_count = value; break;
        case 0x1F3: a->lba_low = value; break;
        case 0x1F4: a->lba_mid = value; break;
        case 0x1F5: a->lba_high = value; break;
        case 0x1F6:
            a->drive_head = value;
            a->status = (a->disk.attached && ata_master_selected(a)) ? ATA_SR_DRDY : 0u;
            break;
        case 0x1F7:
            a->command = value;
            if (!a->disk.attached || !ata_master_selected(a)) { a->status = 0; break; }
            if (value == 0xECu) {
                ata_prepare_identify(a);
            } else if (value == 0x20u) {
                ata_command_read(a);
            } else {
                a->error = 0x04u;
                a->status = a->disk.attached ? (ATA_SR_DRDY | ATA_SR_ERR) : 0u;
            }
            break;
        case 0x3F6:
            a->control = value;
            if (value & 0x04u) ata_reset(a); /* software reset */
            break;
        default: break;
    }
}

void ata_io_write16(ata_device_t *a, uint16_t port, uint16_t value)
{
    if (port == 0x1F0u) {
        /* WRITE SECTORS is deliberately deferred; ignore data until enabled. */
        (void)a; (void)value;
        return;
    }
    ata_io_write8(a, port, (uint8_t)value);
}
