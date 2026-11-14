#!/usr/bin/env python3
"""Build independent T32 interpreter A/B variants without editing production sources."""
from pathlib import Path
import argparse, os, shutil, subprocess, sys
ROOT=Path(__file__).resolve().parents[3]
HERE=Path(__file__).resolve().parent
SRC=ROOT/"vm/libt32vm/src/t32.c"
INCLUDE=ROOT/"vm/libt32vm/include"
LIB=Path.home()/".local/lib"
OLD='''    if (!value || !t32_read_memory(machine, address, bytes, sizeof(bytes)))
        return false;
    *value = ((uint32_t)bytes[0]) |'''
NEW='''    if (!value) return false;
#ifdef T32_EXPERIMENT_FAST_FETCH
    /* Preserve banked-process semantics; never bypass MMIO or invalid ranges. */
    if (address < T32_VIDEO_BASE &&
        ram_range_valid(machine, address, sizeof(bytes)) &&
        (machine->process_bank == 0 ||
         !process_window_valid(address, sizeof(bytes), NULL))) {
        const uint8_t *p = machine->memory + address;
        *value = ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) |
                 ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        return true;
    }
#endif
    if (!t32_read_memory(machine, address, bytes, sizeof(bytes)))
        return false;
    *value = ((uint32_t)bytes[0]) |'''
def run(args):
    print("+", " ".join(map(str,args)),flush=True)
    subprocess.run(list(map(str,args)),check=True,cwd=HERE)
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--run",action="store_true")
    a=ap.parse_args()
    out=HERE/"build"
    out.mkdir(exist_ok=True)
    source=SRC.read_text()
    assert source.count(OLD)==1, "T32 source changed; inspect fast-fetch replacement"
    patched=source.replace(OLD,NEW)
    (out/"t32_fast_fetch.c").write_text(patched)
    cc=shutil.which("gcc") or "gcc"
    libs=[LIB/"libvdisk.a",LIB/"libsy.a"]
    for name,sourcefile,defines in [
        ("baseline",SRC,[]),
        ("fast-fetch",out/"t32_fast_fetch.c",["-DT32_EXPERIMENT_FAST_FETCH"])]:
        exe=out/(name+".exe" if os.name=="nt" else name)
        run([cc,"-O2","-std=c11","-I"+str(INCLUDE),"-I"+str(Path.home()/".local/include"),*defines,
             str(HERE/"microbench.c"),str(sourcefile),*libs,"-lws2_32", "-o",exe])
        if a.run:
            print("RESULT",name,flush=True)
            run([exe])
if __name__=="__main__":
    main()
