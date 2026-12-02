# t32-run Smoke Tests

The smoke suite validates the public `t32-run` executable without depending on
`t32-as` or another T32 tool.

It generates a four-byte T32 image containing one `HALT` instruction and checks:

- the runner executable exists;
- monitor mode starts and reports version 0.0.5;
- direct binary mode loads the image at `0x1000`;
- execution reaches the halted state;
- the program counter advances to `0x1004`;
- register state and halt reason are reported;
- a missing binary is rejected cleanly.

Run from the `t32-run` directory:

```text
make test
```
