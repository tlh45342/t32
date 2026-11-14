#include "t32.h"

#include <stdint.h>
#include <stdio.h>
#include <time.h>

static int require_true(int condition, const char *name)
{
    if (!condition) {
        printf("  FAIL %s\n", name);
        return 0;
    }
    printf("  PASS %s\n", name);
    return 1;
}

static void put_u32le(uint8_t bytes[4], uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
}

static uint32_t get_u32le(const uint8_t bytes[4])
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

int main(void)
{
    t32_machine_t *machine;
    uint8_t bytes[4];
    int ok = 1;
    uint32_t rtc_before;
    uint32_t rtc_after;
    time_t host_before;
    time_t host_after;

    printf("Running libt32vm smoke validation...\n");

    machine = t32_create(T32_DEFAULT_MEMORY_SIZE);
    ok &= require_true(machine != NULL, "machine created");
    if (!machine)
        return 1;

    ok &= require_true(t32_read_memory(machine,T32_VIDEO_ATTR_BASE,bytes,1) && bytes[0]==7,
                       "default console attribute is grey on black");
    bytes[0]=0x02;
    ok &= require_true(t32_write_memory(machine,T32_VIDEO_ATTR_BASE+164,bytes,1),
                       "write green foreground attribute");
    bytes[0]=0;
    ok &= require_true(t32_read_memory(machine,T32_VIDEO_ATTR_BASE+164,bytes,1) && bytes[0]==2,
                       "read back green foreground attribute");
    ok &= require_true(t32_video_is_dirty(machine),"attribute write marks video dirty");
    ok &= require_true(t32_keyboard_push(machine, (uint8_t)'A'),
                       "keyboard byte accepted");
    ok &= require_true(t32_keyboard_pending(machine) == 1,
                       "keyboard pending count increments");

    ok &= require_true(t32_read_memory(machine, T32_KEYBOARD_BASE +
                       T32_KEYBOARD_REG_STATUS, bytes, sizeof(bytes)),
                       "keyboard STATUS readable");
    ok &= require_true((bytes[0] & 1u) != 0,
                       "keyboard STATUS reports data ready");

    ok &= require_true(t32_read_memory(machine, T32_KEYBOARD_BASE +
                       T32_KEYBOARD_REG_DATA, bytes, sizeof(bytes)),
                       "keyboard DATA readable");
    ok &= require_true(bytes[0] == (uint8_t)'A',
                       "keyboard DATA returns queued ASCII");
    ok &= require_true(t32_keyboard_pending(machine) == 0,
                       "keyboard DATA consumes queued byte");

    put_u32le(bytes, T32_PLATFORM_CONTROL_POWER_OFF);
    ok &= require_true(t32_write_memory(machine, T32_PLATFORM_BASE +
                       T32_PLATFORM_REG_CONTROL, bytes, sizeof(bytes)),
                       "platform POWER_OFF write accepted");
    ok &= require_true(t32_power_off_requested(machine),
                       "platform POWER_OFF request recorded");

    t32_clear_platform_requests(machine);
    ok &= require_true(!t32_power_off_requested(machine),
                       "platform requests clear");

    put_u32le(bytes, T32_PLATFORM_CONTROL_RESET);
    ok &= require_true(t32_write_memory(machine, T32_PLATFORM_BASE +
                       T32_PLATFORM_REG_CONTROL, bytes, sizeof(bytes)),
                       "platform RESET write accepted");
    ok &= require_true(t32_reset_requested(machine),
                       "platform RESET request recorded");

    ok &= require_true(t32_read_memory(machine, T32_RTC_BASE +
                       T32_RTC_REG_ID, bytes, sizeof(bytes)),
                       "RTC ID readable");
    ok &= require_true(get_u32le(bytes) == T32_RTC_ID,
                       "RTC ID reports T3R1");

    ok &= require_true(t32_read_memory(machine, T32_RTC_BASE +
                       T32_RTC_REG_STATUS, bytes, sizeof(bytes)),
                       "RTC STATUS readable");
    ok &= require_true((get_u32le(bytes) & T32_RTC_STATUS_VALID) != 0,
                       "RTC STATUS reports valid time");

    host_before = time(NULL);
    ok &= require_true(t32_read_memory(machine, T32_RTC_BASE +
                       T32_RTC_REG_EPOCH, bytes, sizeof(bytes)),
                       "RTC EPOCH readable");
    rtc_before = get_u32le(bytes);
    host_after = time(NULL);
    ok &= require_true(host_before >= 0 && host_after >= host_before &&
                       (uint64_t)rtc_before >= (uint64_t)host_before &&
                       (uint64_t)rtc_before <= (uint64_t)host_after,
                       "RTC EPOCH tracks host UTC seconds");

    ok &= require_true(t32_read_memory(machine, T32_RTC_BASE +
                       T32_RTC_REG_EPOCH, bytes, sizeof(bytes)),
                       "RTC EPOCH reread succeeds");
    rtc_after = get_u32le(bytes);
    ok &= require_true(rtc_after >= rtc_before,
                       "RTC EPOCH is monotonic across immediate reads");

    put_u32le(bytes, 0);
    ok &= require_true(!t32_write_memory(machine, T32_RTC_BASE +
                       T32_RTC_REG_EPOCH, bytes, sizeof(bytes)),
                       "RTC registers are read-only");

    ok &= require_true(t32_read_memory(machine, T32_PLATFORM_BASE +
                       T32_PLATFORM_REG_RAM_SIZE, bytes, sizeof(bytes)),
                       "platform RAM_SIZE readable");
    ok &= require_true(((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
                        ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24))
                       == T32_DEFAULT_MEMORY_SIZE,
                       "platform RAM_SIZE reports configured RAM");

    /* Opt-in exception stack: SVC must not touch a nearly exhausted user SP. */
    {
        t32_machine_t *m = t32_create(T32_DEFAULT_MEMORY_SIZE);
        uint8_t insn[4];
        put_u32le(insn, (uint32_t)T32_OPCODE_IRET << 24);
        ok &= require_true(t32_write_memory(m, 0, insn, 4), "split stack vector installed");
        put_u32le(insn, (uint32_t)T32_OPCODE_SVC << 24);
        ok &= require_true(t32_write_memory(m, 0x100, insn, 4), "split stack SVC installed");
        t32_set_pc(m, 0x100);
        t32_set_register(m, 15, 4);
        ok &= require_true(t32_enable_kernel_stack(m, 0x60000), "split kernel stack enabled");
        ok &= require_true(t32_step(m) == T32_STEP_OK && t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 0x60000 - T32_EXCEPTION_FRAME_SIZE,
                           "SVC uses kernel stack before exception frame");
        ok &= require_true(t32_step(m) == T32_STEP_OK && !t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 4 && t32_get_pc(m) == 0x104,
                           "IRET restores original user SP and PC");
        /* Nested SVC while in kernel mode must not restore user SP early. */
        t32_set_pc(m, 0x100);
        t32_set_register(m, 15, 4);
        ok &= require_true(t32_step(m) == T32_STEP_OK, "outer SVC enters kernel");
        t32_set_pc(m, 0x100);
        ok &= require_true(t32_step(m) == T32_STEP_OK && t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 0x60000 - 2*T32_EXCEPTION_FRAME_SIZE,
                           "nested SVC retains kernel stack");
        ok &= require_true(t32_step(m) == T32_STEP_OK && t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 0x60000 - T32_EXCEPTION_FRAME_SIZE,
                           "nested IRET returns to kernel stack");
        t32_set_pc(m, 0);
        ok &= require_true(t32_step(m) == T32_STEP_OK && !t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 4,
                           "outer IRET returns to user stack");
        /* A suspended kernel execution context can be saved and restored. */
        t32_set_pc(m, 0x100);
        ok &= require_true(t32_step(m) == T32_STEP_OK, "context test enters kernel");
        {
            t32_stack_context_t saved;
            t32_stack_context_t other = {0x100, 0x61000, 0x100, false};
            ok &= require_true(t32_get_stack_context(m, &saved), "save kernel stack context");
            ok &= require_true(t32_set_stack_context(m, &other) && !t32_in_kernel_mode(m),
                               "switch to another user context");
            ok &= require_true(t32_set_stack_context(m, &saved) && t32_in_kernel_mode(m) &&
                               t32_get_register(m, 15) == saved.active_sp,
                               "restore suspended kernel stack context");
        }
        /* Timer IRQ uses the kernel stack, even when user SP is exhausted. */
        t32_reset(m);
        put_u32le(insn, (uint32_t)T32_OPCODE_IRET << 24);
        t32_write_memory(m, 0, insn, 4);
        put_u32le(insn, ((uint32_t)T32_OPCODE_MSR << 24) | (1u << 20) | (1u << 16));
        t32_write_memory(m, 0x100, insn, 4);
        put_u32le(insn, (uint32_t)T32_OPCODE_NOP << 24);
        t32_write_memory(m, 0x104, insn, 4);
        t32_set_pc(m, 0x100);
        t32_set_register(m, 15, 4);
        t32_set_register(m, 1, T32_CONTROL_IE);
        ok &= require_true(t32_enable_kernel_stack(m, 0x60000), "IRQ split stack enabled");
        put_u32le(insn, 1);
        t32_write_memory(m, T32_TIMER_BASE + T32_TIMER_REG_INTERVAL, insn, 4);
        t32_write_memory(m, T32_TIMER_BASE + T32_TIMER_REG_CONTROL, insn, 4);
        ok &= require_true(t32_step(m) == T32_STEP_OK, "enable IRQ in guest CONTROL");
        ok &= require_true(t32_step(m) == T32_STEP_OK && !t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 4 && t32_get_pc(m) == 0x104,
                           "timer IRQ enters and IRET exits kernel stack");
        put_u32le(insn, 0);
        t32_write_memory(m, T32_TIMER_BASE + T32_TIMER_REG_CONTROL, insn, 4);
        ok &= require_true(t32_get_register(m, 15) == 4 && !t32_in_kernel_mode(m),
                           "timer IRQ preserves exhausted user stack");
        /* Guest-visible KSP/USP: guest opts in, kernel changes saved user SP. */
        t32_reset(m);
        put_u32le(insn, ((uint32_t)T32_OPCODE_MSR << 24) | (T32_SYSREG_KSP << 20) | (1u << 16));
        t32_write_memory(m, 0x100, insn, 4);
        put_u32le(insn, (uint32_t)T32_OPCODE_SVC << 24);
        t32_write_memory(m, 0x104, insn, 4);
        put_u32le(insn, ((uint32_t)T32_OPCODE_MSR << 24) | (T32_SYSREG_USP << 20) | (2u << 16));
        t32_write_memory(m, 0, insn, 4);
        put_u32le(insn, (uint32_t)T32_OPCODE_IRET << 24);
        t32_write_memory(m, 4, insn, 4);
        t32_set_register(m, 1, 0x60000);
        t32_set_register(m, 2, 0x70000);
        t32_set_register(m, 15, 4);
        t32_set_pc(m, 0x100);
        ok &= require_true(t32_step(m) == T32_STEP_OK &&
                           t32_kernel_stack_pointer(m) == 0x60000,
                           "guest MSR KSP enables split stack");
        ok &= require_true(t32_step(m) == T32_STEP_OK && t32_in_kernel_mode(m),
                           "guest configured KSP used by SVC");
        ok &= require_true(t32_step(m) == T32_STEP_OK && t32_in_kernel_mode(m),
                           "supervisor MSR USP updates saved user stack");
        ok &= require_true(t32_step(m) == T32_STEP_OK && !t32_in_kernel_mode(m) &&
                           t32_get_register(m, 15) == 0x70000 && t32_get_pc(m) == 0x108,
                           "IRET restores guest-selected USP");
        t32_destroy(m);
    }
    t32_destroy(machine);

    if (!ok)
        return 1;

    printf("libt32vm: PASS (23/23 cases)\n");
    return 0;
}

