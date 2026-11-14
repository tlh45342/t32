#!/usr/bin/env python3
"""Sprint 5E: validate the PCB split-stack ABI against the native C layout."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = r"""
#include <stddef.h>
#include "process.h"
#define CHECK(x) _Static_assert((x), #x)
CHECK(sizeof(process_t) == PROCESS_PCB_SIZE);
CHECK(offsetof(process_t, pid) == PROCESS_OFF_PID);
CHECK(offsetof(process_t, ppid) == PROCESS_OFF_PPID);
CHECK(offsetof(process_t, state) == PROCESS_OFF_STATE);
CHECK(offsetof(process_t, sp) == PROCESS_OFF_SP);
CHECK(offsetof(process_t, cwd_inode) == PROCESS_OFF_CWD);
CHECK(offsetof(process_t, wait_pid) == PROCESS_OFF_WAIT_PID);
CHECK(offsetof(process_t, wait_status_ptr) == PROCESS_OFF_WAIT_STATUS_PTR);
CHECK(offsetof(process_t, kernel_sp) == PROCESS_OFF_KERNEL_SP);
CHECK(offsetof(process_t, user_sp) == PROCESS_OFF_USER_SP);
CHECK(offsetof(process_t, stack_flags) == PROCESS_OFF_STACK_FLAGS);
int main(void) { return 0; }
"""
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / "abi.c"
    exe = Path(tmp) / "abi.exe"
    c.write_text(source)
    subprocess.run(["gcc", "-std=c11", "-Wall", "-Werror", "-I", str(root / "include"), str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("PASS process_t size and stack context field offsets")
