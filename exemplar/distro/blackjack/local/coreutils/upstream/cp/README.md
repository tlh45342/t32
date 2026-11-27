# cp

Minimal Blackjack/x86 `cp` utility.

Current interface:

    cp SOURCE DEST

The implementation uses the normal C/POSIX-shaped `open`, `read`, `write`, `close`, and `creat` interfaces.  `creat()` is backed by Blackjack syscall 18 when the destination does not already exist.

Build with:

    make

Current filesystem limitation: Blackjack's writable regular-file path is still the first 512-byte sector.  The utility is intentionally simple while that kernel path is expanded.
