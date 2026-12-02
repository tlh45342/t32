from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
h=(ROOT/"include/t32.h").read_text()
c=(ROOT/"src/t32.c").read_text()
checks=[
 ("keyboard MMIO base","T32_KEYBOARD_BASE" in h),
 ("keyboard STATUS contract","T32_KEYBOARD_STATUS_DATA_READY" in h),
 ("keyboard host push API","t32_keyboard_push" in h and "t32_keyboard_push" in c),
 ("keyboard FIFO","keyboard_queue" in c and "keyboard_count" in c),
 ("keyboard MMIO dispatch","keyboard_range_valid(address, length, NULL)" in c),
 ("DATA read consumes FIFO","machine->keyboard_count--" in c),
]
for name,ok in checks:
    if not ok:
        print("  FAIL",name); raise SystemExit(1)
    print("  PASS",name)
print("t32 keyboard contract: PASS (6/6 cases)")
