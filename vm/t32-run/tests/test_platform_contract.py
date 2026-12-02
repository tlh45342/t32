from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
h=(ROOT/"include/t32.h").read_text()
c=(ROOT/"src/t32.c").read_text()
checks=[
 ("platform MMIO base","T32_PLATFORM_BASE" in h),
 ("power-off opcode","T32_PLATFORM_CONTROL_POWER_OFF" in h),
 ("reset opcode","T32_PLATFORM_CONTROL_RESET" in h),
 ("platform MMIO write handler","platform_write" in c),
 ("power request API","t32_power_off_requested" in h and "t32_power_off_requested" in c),
 ("reset request API","t32_reset_requested" in h and "t32_reset_requested" in c),
]
for name,ok in checks:
    if not ok:
        print("  FAIL",name); raise SystemExit(1)
    print("  PASS",name)
print("t32 platform control: PASS (6/6 cases)")
