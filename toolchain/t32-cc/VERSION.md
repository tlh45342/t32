# t32-cc 0.26.0

Normal T32 application-driver milestone.

- Normal link mode now targets the flat application slot at `0x00040000`.
- Links installed `crt0.o` first, then the user object, then `libt32.a`.
- Adds `-nostartfiles`, `-nodefaultlibs`, and `-nostdlib` escape hatches.
- Preserves `-S` and `-c` compile-only modes.
- Normal applications can now be built with `t32-cc source.c -o program.bin`.
- Adds Stage3-style application-return regression coverage.

Previous 0.25.2 behavior and compiler-language regressions remain covered.
