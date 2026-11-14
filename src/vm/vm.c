// src/vm/vm.c

/*
 * Copyright 2025-2026 Thomas L Hamilton
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "vm/vm.h"
#include "util/log.h"
#include "cpu/exec_ctx.h"
#include "cpu/x86_cpu.h"
#include "cpu/execute.h"
#include "cpu/trace.h"
#include "disasm/x86_disasm.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

/* ----- helpers ----- */

static inline uint32_t lin16(uint16_t seg, uint16_t off) {
    return ((uint32_t)seg << 4) + (uint32_t)off;
}

static void fmt_bytes(char *dst, size_t dstsz,
                      const uint8_t *mem, size_t memsz,
                      uint32_t lin, size_t n)
{
    if (!dst || dstsz == 0) return;
    dst[0] = '\0';

    if (!mem || lin >= memsz) {
        snprintf(dst, dstsz, "<oob>");
        return;
    }

    /* clamp */
    size_t avail = memsz - (size_t)lin;
    if (n > avail) n = avail;

    /* format: "B8 EF BE" */
    size_t pos = 0;
    for (size_t i = 0; i < n; i++) {
        int wrote = snprintf(dst + pos, (pos < dstsz) ? (dstsz - pos) : 0,
                             (i == 0) ? "%02X" : " %02X",
                             (unsigned)mem[lin + (uint32_t)i]);
        if (wrote <= 0) break;
        pos += (size_t)wrote;
        if (pos >= dstsz) { dst[dstsz - 1] = '\0'; break; }
    }
}

static void vm_trace_exec_line(VM *vm)
{
    if (!vm || !vm->log) return;
    if (!(vm->trace.flags & TRACE_EXEC)) return;

    const uint16_t cs = vm->cpu.cs;
    const uint16_t ip = vm->cpu.ip;
    const uint32_t lin = lin16(cs, ip);

    x86_disasm_t d;
    if (lin < vm->mem_size)
        d = x86_disasm_at(vm->mem + lin, vm->mem_size - (size_t)lin, ip);
    else
        d = x86_disasm_one_16(vm->mem, vm->mem_size, lin);

    if (vm->trace.fmt == TRACE_FMT_BASIC) {
        log_printf(vm->log, LOG_INFO, "exec",
                   "%04X:%04X  %s\n", cs, ip, d.text);
        return;
    }

    /* EXTENDED */
    size_t n = d.len;
    if (n < 1) n = 1;
    if (vm->trace.byte_max > 0 && n > (size_t)vm->trace.byte_max) {
        n = (size_t)vm->trace.byte_max;
    }

    /* enough for up to 16 bytes "AA BB ..." (and we cap by byte_max anyway) */
    char bytes[3 * 16 + 1];
    fmt_bytes(bytes, sizeof(bytes), vm->mem, vm->mem_size, lin, n);

    /* %-24s keeps columns aligned for typical <=8 bytes */
    log_printf(vm->log, LOG_INFO, "exec",
               "%04X:%04X  %-24s %s\n", cs, ip, bytes, d.text);
}

/* ----- main API ----- */

void vmman_init(VMManager *m) {
    memset(m, 0, sizeof(*m));
    m->current = -1;

    for (int i = 0; i < VM_MAX; i++) {
        VM *v = &m->vms[i];
        v->id = i;
        v->in_use = false;

        v->trace.enabled  = false;
        v->trace.flags    = 0;
        v->trace.fmt      = TRACE_FMT_BASIC;
        v->trace.byte_max = 8;

        v->log = NULL;
    }
}

static int find_free_slot(VMManager *m) {
    for (int i = 0; i < VM_MAX; i++) {
        if (!m->vms[i].in_use) return i;
    }
    return -1;
}

int vm_create_default(VMManager *m, size_t ram_bytes, const char *name) {
    int id = find_free_slot(m);
    if (id < 0) return -1;

    VM *v = &m->vms[id];
    memset(v, 0, sizeof(*v));
    v->id = id;
    v->in_use = true;

    if (name && *name) {
        strncpy(v->name, name, sizeof(v->name) - 1);
        v->name[sizeof(v->name) - 1] = '\0';
    } else {
        snprintf(v->name, sizeof(v->name), "vm%d", id);
    }

    /* trace/log defaults */
    v->trace.enabled  = false;
    v->trace.flags    = 0;
	v->trace.fmt      = TRACE_FMT_EXTENDED;
    v->trace.byte_max = 8;
    v->log            = NULL;

    v->state       = VM_READY;
    v->stop_reason = STOP_NONE;
    v->last_status = (int)X86_OK;

    v->instr_max   = 0;
    v->instr_exec  = 0;

    v->mem = (uint8_t*)calloc(1, ram_bytes);
    if (!v->mem) {
        v->in_use = false;
        return -1;
    }
    v->mem_size = ram_bytes;

    x86_init(&v->cpu, v->mem, v->mem_size);
    v->cpu_inited = true;
    ata_init(&v->ide0);

    /* default start (you can change later) */
    v->cpu.cs = 0x0000;
    v->cpu.ip = 0x1000;

    /* auto-select created VM */
    m->current = id;
    return id;
}

bool vm_destroy(VMManager *m, int id) {
    VM *v = vm_get(m, id);
    if (!v) return false;

    free(v->mem);
    v->mem = NULL;
    v->mem_size = 0;
    v->cpu_inited = false;
    v->in_use = false;
    v->name[0] = '\0';

    if (m->current == id) m->current = -1;
    return true;
}

bool vm_use(VMManager *m, int id) {
    VM *v = vm_get(m, id);
    if (!v) return false;
    m->current = id;
    return true;
}

VM *vm_get(VMManager *m, int id) {
    if (!m) return NULL;
    if (id < 0 || id >= VM_MAX) return NULL;
    if (!m->vms[id].in_use) return NULL;
    return &m->vms[id];
}

VM *vm_current(VMManager *m) {
    return vm_get(m, m->current);
}

void vm_list(VMManager *m) {
    printf("VMs:\n");
    for (int i = 0; i < VM_MAX; i++) {
        VM *v = &m->vms[i];
        if (!v->in_use) continue;
        printf("  %c id=%d name=%s ram=%zu\n",
               (m->current == i) ? '*' : ' ',
               i, v->name, v->mem_size);
    }
}


/* ----- temporary PC floppy / firmware bridge ----- */

bool vm_floppy_attach(VM *vm, const char *path)
{
    FILE *fp;

    if (!vm || !path || !*path) return false;

    fp = fopen(path, "rb");
    if (!fp) return false;
    fclose(fp);

    snprintf(vm->floppy_path, sizeof(vm->floppy_path), "%s", path);
    vm->floppy_attached = true;
    return true;
}

void vm_floppy_detach(VM *vm)
{
    if (!vm) return;
    vm->floppy_attached = false;
    vm->floppy_path[0] = '\0';
}

bool vm_floppy_read_sector(VM *vm, uint32_t lba, uint8_t out[512])
{
    FILE *fp;
    long offset;

    if (!vm || !out || !vm->floppy_attached || !vm->floppy_path[0])
        return false;

    if (lba > (uint32_t)(LONG_MAX / 512L))
        return false;
    offset = (long)lba * 512L;

    fp = fopen(vm->floppy_path, "rb");
    if (!fp) return false;
    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return false;
    }
    if (fread(out, 1, 512, fp) != 512) {
        fclose(fp);
        return false;
    }
    fclose(fp);
    return true;
}


bool vm_ide0_attach(VM *vm, const char *path)
{
    if (!vm) return false;
    return ata_attach(&vm->ide0, path);
}

void vm_ide0_detach(VM *vm)
{
    if (!vm) return;
    ata_detach(&vm->ide0);
}

bool vm_ide0_attached(const VM *vm)
{
    return vm && vm->ide0.disk.attached;
}

uint64_t vm_ide0_sector_count(const VM *vm)
{
    return vm ? vm->ide0.disk.sector_count : 0u;
}

uint8_t vm_io_read8(VM *vm, uint16_t port)
{
    if (!vm) return 0xFFu;
    if ((port >= 0x1F0u && port <= 0x1F7u) || port == 0x3F6u)
        return ata_io_read8(&vm->ide0, port);
    return 0xFFu;
}

uint16_t vm_io_read16(VM *vm, uint16_t port)
{
    if (!vm) return 0xFFFFu;
    if ((port >= 0x1F0u && port <= 0x1F7u) || port == 0x3F6u)
        return ata_io_read16(&vm->ide0, port);
    return 0xFFFFu;
}

void vm_io_write8(VM *vm, uint16_t port, uint8_t value)
{
    if (!vm) return;
    if ((port >= 0x1F0u && port <= 0x1F7u) || port == 0x3F6u)
        ata_io_write8(&vm->ide0, port, value);
}

void vm_io_write16(VM *vm, uint16_t port, uint16_t value)
{
    if (!vm) return;
    if ((port >= 0x1F0u && port <= 0x1F7u) || port == 0x3F6u)
        ata_io_write16(&vm->ide0, port, value);
}


static uint8_t keyboard_scan_for_ascii(uint8_t ch)
{
    if (ch >= 'a' && ch <= 'z') ch = (uint8_t)(ch - 'a' + 'A');
    switch (ch) {
        case 'A': return 0x1E; case 'B': return 0x30; case 'C': return 0x2E;
        case 'D': return 0x20; case 'E': return 0x12; case 'F': return 0x21;
        case 'G': return 0x22; case 'H': return 0x23; case 'I': return 0x17;
        case 'J': return 0x24; case 'K': return 0x25; case 'L': return 0x26;
        case 'M': return 0x32; case 'N': return 0x31; case 'O': return 0x18;
        case 'P': return 0x19; case 'Q': return 0x10; case 'R': return 0x13;
        case 'S': return 0x1F; case 'T': return 0x14; case 'U': return 0x16;
        case 'V': return 0x2F; case 'W': return 0x11; case 'X': return 0x2D;
        case 'Y': return 0x15; case 'Z': return 0x2C;
        case ' ': return 0x39; case '\r': return 0x1C; case '\n': return 0x1C;
        case '\b': return 0x0E;
        default: return 0;
    }
}

bool vm_keyboard_push(VM *vm, uint8_t ascii, uint8_t scan)
{
    if (!vm || vm->kbd_count >= 32u) return false;
    vm->kbd_fifo[vm->kbd_tail].ascii = ascii;
    vm->kbd_fifo[vm->kbd_tail].scan = scan;
    vm->kbd_tail = (uint8_t)((vm->kbd_tail + 1u) % 32u);
    vm->kbd_count++;
    return true;
}

bool vm_keyboard_push_ascii(VM *vm, uint8_t ascii)
{
    if (ascii == '\n') ascii = '\r';
    return vm_keyboard_push(vm, ascii, keyboard_scan_for_ascii(ascii));
}

bool vm_keyboard_available(const VM *vm) { return vm && vm->kbd_count != 0u; }

bool vm_keyboard_pop(VM *vm, uint8_t *ascii, uint8_t *scan)
{
    if (!vm || !ascii || !scan || vm->kbd_count == 0u) return false;
    *ascii = vm->kbd_fifo[vm->kbd_head].ascii;
    *scan = vm->kbd_fifo[vm->kbd_head].scan;
    vm->kbd_head = (uint8_t)((vm->kbd_head + 1u) % 32u);
    vm->kbd_count--;
    return true;
}

/*
 * Private shim-firmware bridge, invoked by INT F1h.
 *
 * AH=02h  read sectors
 *   AL = count (phase 4: exactly 1)
 *   CX = LBA (16-bit)
 *   DL = drive (00h only)
 *   ES:BX = destination
 *
 * AH=0Eh  teletype output
 *   AL = character
 *   Writes to the VGA 80x25 text buffer using attribute 07h and advances
 *   the VM-owned BIOS cursor.  CR/LF are handled.  This is the temporary
 *   hardware boundary beneath the guest-facing BIOS INT 10h service.
 *
 * INT F1h is deliberately private.  Guest software should use INT 10h and
 * INT 13h; the shim BIOS translates those calls to this bridge until the PC
 * devices themselves are emulated.
 */
static x86_status_t vm_firmware_tty(VM *vm, uint8_t ch)
{
    enum { VGA_BASE = 0xB8000u, VGA_COLS = 80u, VGA_ROWS = 25u };
    uint16_t cell;
    uint16_t row;
    uint16_t col;
    uint32_t addr;

    if (!vm || !vm->mem) return X86_FAULT;

    cell = vm->bios_text_cursor;
    if (cell >= (uint16_t)(VGA_COLS * VGA_ROWS))
        cell = (uint16_t)(VGA_COLS * (VGA_ROWS - 1u));

    row = (uint16_t)(cell / VGA_COLS);
    col = (uint16_t)(cell % VGA_COLS);

    if (ch == '\r') {
        col = 0;
    } else if (ch == '\n') {
        row++;
    } else if (ch == '\b') {
        if (col > 0) col--;
    } else {
        addr = VGA_BASE + ((uint32_t)row * VGA_COLS + col) * 2u;
        if (addr + 1u >= vm->mem_size) return X86_FAULT;
        vm->mem[addr] = ch;
        vm->mem[addr + 1u] = 0x07u;

        col++;
        if (col >= VGA_COLS) {
            col = 0;
            row++;
        }
    }

    if (row >= VGA_ROWS) {
        uint32_t first = VGA_BASE;
        uint32_t row_bytes = VGA_COLS * 2u;
        uint32_t move_bytes = (VGA_ROWS - 1u) * row_bytes;
        uint32_t last = VGA_BASE + (VGA_ROWS - 1u) * row_bytes;
        uint32_t i;

        if (last + row_bytes > vm->mem_size) return X86_FAULT;
        memmove(vm->mem + first, vm->mem + first + row_bytes, move_bytes);
        for (i = 0; i < VGA_COLS; ++i) {
            vm->mem[last + i * 2u] = ' ';
            vm->mem[last + i * 2u + 1u] = 0x07u;
        }
        row = VGA_ROWS - 1u;
    }

    vm->bios_text_cursor = (uint16_t)(row * VGA_COLS + col);
    return X86_OK;
}

static bool vm_bios_set_disk_result(VM *vm, uint8_t status, uint8_t transferred)
{
    x86_cpu_t *c;
    uint32_t flags_addr;
    uint16_t saved_flags;

    if (!vm) return false;
    c = &vm->cpu;

    /*
     * INT F1h is private and does not create an interrupt frame.  When it is
     * called from the BIOS INT 13h handler, SS:SP therefore still points at
     * the normal INT 13h return frame:
     *
     *   [SP+0] return IP
     *   [SP+2] return CS
     *   [SP+4] caller FLAGS
     *
     * Patch that saved FLAGS word so the handler's IRET exposes CF exactly as
     * a real BIOS service would.
     */
    flags_addr = x86_linear_addr(c->ss, (uint16_t)(c->sp + 4u));
    if (!vm_read16(vm, flags_addr, &saved_flags))
        return false;

    if (status == 0u) {
        saved_flags &= (uint16_t)~X86_FL_CF;
        c->flags &= (uint16_t)~X86_FL_CF;
    } else {
        saved_flags |= (uint16_t)X86_FL_CF;
        c->flags |= X86_FL_CF;
    }

    if (!vm_write16(vm, flags_addr, saved_flags))
        return false;

    c->ax = (uint16_t)(((uint16_t)status << 8) | transferred);
    return true;
}

static x86_status_t vm_firmware_disk(VM *vm)
{
    enum {
        FLOPPY_SECTORS_PER_TRACK = 18u,
        FLOPPY_HEADS = 2u
    };

    x86_cpu_t *c = &vm->cpu;
    uint8_t ah = (uint8_t)(c->ax >> 8);
    uint8_t count = (uint8_t)(c->ax & 0xFFu);
    uint8_t cl = (uint8_t)(c->cx & 0xFFu);
    uint8_t ch = (uint8_t)(c->cx >> 8);
    uint8_t dh = (uint8_t)(c->dx >> 8);
    uint8_t dl = (uint8_t)(c->dx & 0xFFu);
    uint16_t cylinder;
    uint8_t sector;
    uint32_t lba;
    uint32_t dest;
    uint8_t buf[512];

    /* AH=00h: reset disk system.  There is no controller state yet. */
    if (ah == 0x00u) {
        if (!vm_bios_set_disk_result(vm, 0x00u, 0u))
            return X86_FAULT;
        return X86_OK;
    }

    if (ah != 0x02u) {
        if (!vm_bios_set_disk_result(vm, 0x01u, count))
            return X86_FAULT;
        return X86_OK;
    }

    if (dl != 0u || count == 0u) {
        if (!vm_bios_set_disk_result(vm, 0x01u, 0u))
            return X86_FAULT;
        return X86_OK;
    }

    cylinder = (uint16_t)ch | (uint16_t)((cl & 0xC0u) << 2);
    sector = (uint8_t)(cl & 0x3Fu);

    if (sector == 0u || sector > FLOPPY_SECTORS_PER_TRACK ||
        dh >= FLOPPY_HEADS) {
        if (!vm_bios_set_disk_result(vm, 0x04u, 0u))
            return X86_FAULT;
        return X86_OK;
    }

    lba = (((uint32_t)cylinder * FLOPPY_HEADS) + (uint32_t)dh) *
          FLOPPY_SECTORS_PER_TRACK + ((uint32_t)sector - 1u);

    dest = x86_linear_addr(c->es, c->bx);
    if ((uint64_t)dest + (uint64_t)count * 512u > (uint64_t)vm->mem_size) {
        if (!vm_bios_set_disk_result(vm, 0x09u, 0u))
            return X86_FAULT;
        return X86_OK;
    }

    if (vm->log) {
        log_printf(vm->log, LOG_INFO, "disk",
                   "INT13 read C=%u H=%u S=%u count=%u -> LBA=%u ES:BX=%04X:%04X\n",
                   (unsigned)cylinder, (unsigned)dh, (unsigned)sector,
                   (unsigned)count, (unsigned)lba,
                   (unsigned)c->es, (unsigned)c->bx);
    }

    for (uint8_t i = 0; i < count; ++i) {
        if (!vm_floppy_read_sector(vm, lba + (uint32_t)i, buf)) {
            if (!vm_bios_set_disk_result(vm, 0x04u, i))
                return X86_FAULT;
            return X86_OK;
        }
        memcpy(vm->mem + dest + (uint32_t)i * 512u, buf, 512u);
    }

    if (!vm_bios_set_disk_result(vm, 0x00u, count))
        return X86_FAULT;
    return X86_OK;
}

x86_status_t vm_firmware_bridge(VM *vm)
{
    x86_cpu_t *c;
    uint8_t ah, al;

    if (!vm) return X86_FAULT;
    c = &vm->cpu;
    ah = (uint8_t)(c->ax >> 8);
    al = (uint8_t)(c->ax & 0xFFu);

    if (ah == 0x0Eu)
        return vm_firmware_tty(vm, al);

    /* AH=16h, AL=00h: private keyboard read beneath BIOS INT 16h. */
    if (ah == 0x16u && al == 0x00u) {
        uint8_t ascii = 0, scan = 0;
        if (!vm_keyboard_pop(vm, &ascii, &scan)) {
            /* Retry the private INT F1 instruction when input arrives. */
            c->ip = (uint16_t)(c->ip - 2u);
            return X86_WAIT;
        }
        c->ax = (uint16_t)(((uint16_t)scan << 8) | ascii);
        return X86_OK;
    }

    /*
     * Remaining private bridge calls belong to BIOS INT 13h.  The BIOS keeps
     * the public CHS register contract intact; this bridge converts it to the
     * VM's generic LBA-backed floppy attachment.
     */
    return vm_firmware_disk(vm);
}

x86_status_t vm_step(VM *vm)
{
    if (!vm) return X86_HALT;

    if (vm->state == VM_HALTED || vm->state == VM_FAULTED || vm->state == VM_FROZEN) {
        return (x86_status_t)vm->last_status;
    }

    x86_cpu_t *c = &vm->cpu;

    /* ---- EXECUTE (with optional receipt) ---- */
    exec_ctx_t e = (exec_ctx_t){ .cpu = &vm->cpu, .vm = vm };

    exec_trace_t tr;
    exec_trace_t *trp = (vm->trace.enabled && vm->log) ? &tr : NULL;

    /* ---- PRE-EXEC TRACE (disasm / bytes) ---- */
    vm_trace_exec_line(vm);

    x86_status_t st = x86_step(&e, trp);
    vm->last_status = (int)st;

    /* ---- LATCH STOP CONDITIONS ---- */
    if (st == X86_HALT) {
        vm->state = VM_HALTED;
        vm->stop_reason = STOP_HLT;
        vm->cpu.halted = true;
    } else if (st == X86_WAIT) {
        /* Device wait is not a fault; frontends may resume later. */
    } else if (st != X86_OK) {
        vm->state = VM_FAULTED;
        vm->stop_reason = STOP_FAULT;
    }

    /* ---- OPTIONAL POST TRACE (keep if you like it) ---- */
    if (vm->trace.enabled && vm->log) {
        log_printf(vm->log, LOG_TRACE, "cpu",
                   "AX=%04X BX=%04X CX=%04X DX=%04X "
                   "CS:IP=%04X:%04X FLAGS=%04X st=%d state=%d reason=%d\n",
                   c->ax, c->bx, c->cx, c->dx,
                   c->cs, c->ip, c->flags,
                   (int)st, (int)vm->state, (int)vm->stop_reason);
    }

    return st;
}

bool vm_read8(VM *vm, uint32_t a, uint8_t *out)
{
    if (!vm || !out) return false;
    if (a >= (uint32_t)vm->mem_size) return false;
    *out = vm->mem[a];
    return true;
}

bool vm_read16(VM *vm, uint32_t a, uint16_t *out)
{
    if (!vm || !out) return false;
    if (a + 1u >= (uint32_t)vm->mem_size) return false;
    *out = (uint16_t)(vm->mem[a] | (vm->mem[a + 1u] << 8));
    return true;
}

bool vm_write8(VM *vm, uint32_t a, uint8_t v)
{
    if (!vm) return false;
    if (a >= (uint32_t)vm->mem_size) return false;
    vm->mem[a] = v;
    return true;
}

bool vm_write16(VM *vm, uint32_t a, uint16_t v)
{
    if (!vm) return false;
    if (a + 1u >= (uint32_t)vm->mem_size) return false;
    vm->mem[a]     = (uint8_t)(v & 0xFF);
    vm->mem[a + 1] = (uint8_t)((v >> 8) & 0xFF);
    return true;
}

void vm_reset(VM *vm)
{
    if (!vm) return;

    /* host/run-control */
    vm->state       = VM_READY;
    vm->stop_reason = STOP_NONE;
    vm->last_status = (int)X86_OK;

    /* budgets */
    vm->instr_exec = 0;

    /* guest/machine state */
    x86_cpu_reset(&vm->cpu);

    /* BIOS banner is direct-VGA on row 0; guest INT 10h starts on row 1. */
    vm->bios_text_cursor = 80u;
    vm->kbd_head = vm->kbd_tail = vm->kbd_count = 0u;
    ata_reset(&vm->ide0);
}