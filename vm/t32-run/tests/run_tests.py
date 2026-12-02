from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BUILD = Path(__file__).resolve().parent / "build"


def passed(message: str) -> None:
    print(f"  PASS {message}")


def failed(message: str, output: str = "") -> None:
    print(f"  FAIL {message}")
    if output:
        print("\n--- t32-run output ---")
        print(output.rstrip())
        print("--- end output ---")
    raise SystemExit(1)


def run_process(
    executable: Path,
    arguments: list[str],
    *,
    input_text: str | None = None,
) -> subprocess.CompletedProcess[str]:
    try:
        return subprocess.run(
            [str(executable), *arguments],
            input=input_text,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            cwd=ROOT,
            check=False,
        )
    except FileNotFoundError:
        failed(f"runner not found: {executable}")


def require(condition: bool, message: str, output: str = "") -> None:
    if not condition:
        failed(message, output)
    passed(message)


def main() -> int:
    executable = (
        Path(sys.argv[1]).resolve()
        if len(sys.argv) > 1
        else ROOT / "bin" / ("t32-run.exe" if sys.platform == "win32" else "t32-run")
    )

    print("Running t32-run smoke validation...")

    require(executable.is_file(), "runner exists")

    BUILD.mkdir(parents=True, exist_ok=True)
    halt_image = BUILD / "halt.bin"

    # T32 instructions are one 32-bit word. Opcode 0x00 is HALT, so an
    # all-zero little-endian word is the smallest valid executable image.
    halt_image.write_bytes(b"\x00\x00\x00\x00")
    require(halt_image.stat().st_size == 4, "HALT image created")

    monitor = run_process(executable, [], input_text="version\nquit\n")
    require(monitor.returncode == 0, "monitor mode exits successfully", monitor.stdout)
    require(
        re.search(r"\bt32-run version 0\.0\.6\b", monitor.stdout) is not None,
        "monitor reports version 0.0.6",
        monitor.stdout,
    )

    direct = run_process(executable, [str(halt_image), "0x1000"])
    require(direct.returncode == 0, "direct mode exits successfully", direct.stdout)
    require(
        re.search(r"\bstate=halted\b", direct.stdout) is not None,
        "HALT image reaches halted state",
        direct.stdout,
    )
    require(
        re.search(r"\bpc=0x00001004\b", direct.stdout) is not None,
        "program counter advances one instruction",
        direct.stdout,
    )
    require(
        re.search(r"\br0=0x00000000\b", direct.stdout) is not None,
        "register state is reported",
        direct.stdout,
    )
    require(
        re.search(r"\breason=HALT instruction\b", direct.stdout) is not None,
        "HALT reason is reported",
        direct.stdout,
    )

    missing = run_process(executable, [str(BUILD / "missing.bin"), "0x1000"])
    require(missing.returncode != 0, "missing binary is rejected", missing.stdout)
    require(
        "could not load" in missing.stdout.lower(),
        "missing binary diagnostic is reported",
        missing.stdout,
    )

    # 0.0.6: synchronous MMIO virtual disk.
    disk_image = BUILD / "disk.img"
    disk_image.write_bytes(b"DISK" + bytes(512 - 4) + bytes(512))
    require(disk_image.stat().st_size == 1024, "two-sector disk image created")

    disk_info = run_process(
        executable,
        [],
        input_text=f"disk attach {disk_image}\ndisk info\nquit\n",
    )
    require(disk_info.returncode == 0, "disk attach/info exits successfully", disk_info.stdout)
    require("disk attached:" in disk_info.stdout, "disk image attaches", disk_info.stdout)
    require("sectors=2" in disk_info.stdout, "disk reports sector count", disk_info.stdout)
    require("sector_size=512" in disk_info.stdout, "disk reports sector size", disk_info.stdout)
    require("mmio=0x90001000" in disk_info.stdout, "disk reports MMIO base", disk_info.stdout)

    def word(value: int) -> bytes:
        return int(value & 0xFFFFFFFF).to_bytes(4, "little")

    def ins(op: int, rd: int = 0, ra: int = 0, rb: int = 0) -> bytes:
        return word((op << 24) | (rd << 20) | (ra << 16) | (rb << 12))

    def movi(rd: int, value: int) -> bytes:
        return ins(0x09, rd=rd) + word(value)

    # Guest READ: select LBA 0, command READ, load first data word into r0.
    read_program = b"".join([
        movi(1, 0x9000100C),
        movi(2, 0),
        ins(0x15, ra=1, rb=2),
        movi(1, 0x90001008),
        movi(2, 1),
        ins(0x15, ra=1, rb=2),
        movi(1, 0x90001100),
        ins(0x12, rd=0, ra=1),
        ins(0x00),
    ])
    read_image = BUILD / "disk_read.bin"
    read_image.write_bytes(read_program)
    read_run = run_process(
        executable,
        [],
        input_text=(
            f"disk attach {disk_image}\n"
            f"load {read_image} 0x1000\n"
            "set pc 0x1000\n"
            "run\nregs\nstatus\nquit\n"
        ),
    )
    require(read_run.returncode == 0, "guest disk READ monitor run succeeds", read_run.stdout)
    require("r0 =0x4b534944" in read_run.stdout, "guest reads DISK word from sector buffer", read_run.stdout)
    require("state=halted" in read_run.stdout, "guest disk READ halts cleanly", read_run.stdout)

    # Guest WRITE: place a word in the data window, select LBA 1, command WRITE.
    write_program = b"".join([
        movi(1, 0x9000100C),
        movi(2, 1),
        ins(0x15, ra=1, rb=2),
        movi(1, 0x90001100),
        movi(2, 0x12345678),
        ins(0x15, ra=1, rb=2),
        movi(1, 0x90001008),
        movi(2, 2),
        ins(0x15, ra=1, rb=2),
        ins(0x00),
    ])
    write_image = BUILD / "disk_write.bin"
    write_image.write_bytes(write_program)
    write_run = run_process(
        executable,
        [],
        input_text=(
            f"disk attach {disk_image}\n"
            f"load {write_image} 0x1000\n"
            "set pc 0x1000\n"
            "run\nstatus\nquit\n"
        ),
    )
    require(write_run.returncode == 0, "guest disk WRITE monitor run succeeds", write_run.stdout)
    require("state=halted" in write_run.stdout, "guest disk WRITE halts cleanly", write_run.stdout)
    require(disk_image.read_bytes()[512:516] == b"\x78\x56\x34\x12",
            "guest WRITE changes selected host-file sector")

    created_image = BUILD / "created.img"
    create_run = run_process(
        executable,
        [],
        input_text=f"disk create {created_image} 4\ndisk attach {created_image}\ndisk info\nquit\n",
    )
    require(create_run.returncode == 0, "disk create command succeeds", create_run.stdout)
    require(created_image.stat().st_size == 2048, "disk create uses 512-byte sectors")
    require("sectors=4" in create_run.stdout, "created disk attaches with expected geometry", create_run.stdout)

    print("t32-run: PASS (27/27 cases)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
