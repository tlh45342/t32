# T32 C Stage 3 0.0.12

Stage3 is now the first usable interactive T32 monitor.

## Input editing milestone

The command line now supports printable ASCII echo, Enter to submit a line,
blank Enter to reprompt, Backspace/DEL to remove the previous character from
both the input buffer and visible console, and a fixed 63-character command
limit.

The parser keeps a single line length/cursor index so Left/Right/Home/End can
be added later without replacing the command dispatcher.

Current commands:

```text
help
version
bootinfo
mem
halt
```

The full path remains:

```text
BIOS -> BOOT.BIN -> NEXT.BIN / Stage3 -> C monitor -> libt32 console
```

This release also extends `libt32 putchar` with destructive Backspace behavior,
keeping terminal mechanics in the runtime instead of hard-coding framebuffer
editing into Stage3.

## Primitive application loader (0.0.15)

Stage3 now reserves `0x00040000` as the first flat-application slot. The first
command is intentionally exact and static:

    run hello.bin

Stage3 scans the T32D directory, loads `HELLO.BIN` at `0x00040000`, and CALLs
the fixed entry address. The application is linked for the same address and
returns with RET, restoring the Stage3 monitor. There is intentionally no
relocation, executable header, argument vector, or dynamic placement yet.


## Monitor 0.0.15

Stage3 now provides `ls` for the T32D boot directory and accepts a generic
`run FILE` command. Filenames typed after `run` are normalized to uppercase
ASCII before lookup. Applications still load into the fixed slot at
`0x00040000`; relocation and executable headers remain intentionally deferred.
