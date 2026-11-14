#!/usr/bin/env python3
import os, pathlib, subprocess, sys, time
HERE=pathlib.Path(__file__).resolve().parent
exe=HERE/('sy-test.exe' if sys.platform.startswith('win') else 'sy-test')
host=os.environ.get('SY_HOST','127.0.0.1')
print(f'libsy live test: Switchyard {host}:9999')
r=subprocess.Popen([str(exe),'listen',host],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
try:
    time.sleep(.5)
    s=subprocess.run([str(exe),'send',host],capture_output=True,text=True,timeout=5)
    ro,_=r.communicate(timeout=5)
    print('--- sender ---');print(s.stdout,end='');print('--- receiver ---');print(ro,end='')
    ok=s.returncode==0 and r.returncode==0 and 'PASS' in s.stdout and 'PASS' in ro
    print('libsy C-to-C through switchyardd:', 'PASS' if ok else 'FAIL')
    raise SystemExit(0 if ok else 1)
except Exception:
    r.terminate()
    raise
