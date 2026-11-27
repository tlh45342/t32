# Cursor-independent scheduler probes

Canonical upstream sources: `O:/local/spinners/src/spin1.c` and `spin2.c`.
This downstream snapshot is compiled into both BLACKJACK/T32 disk images.

The spinners use the dedicated `blackjack_console_cell(int *cell)` syscall (37) with four 32-bit words:
`{row (1..25), column (1..80), printable ASCII, VGA attribute (0..255)}`.
The kernel writes the single character and its attribute directly to the text framebuffer. **It never reads or changes the console cursor, ANSI parser state, or global color.** The ordinary shell therefore keeps its cursor when a spinner updates.

- `spin1 &`: green `| / - \\` at row 2, column 48
- `spin2 &`: cyan `| / - \\` at row 3, column 48
- `spin1 --test &` and `spin2 --test &`: run exactly 32 updates each, emit progress at frames 8, 16, 24, and a PASS at 32, then exit. Intended for scripted `t32-run` testing. In normal mode there is no stdout output.
- `make test-scheduler`: runs both finite probes under `t32-run`, verifies both PASS markers and shell responsiveness.

This demonstrates cooperative scheduling because the probes call `blackjack_yield()`. It does not establish timer preemption. Since the spinner updates a fixed text cell, ordinary shell output at the same position can overwrite it; no cursor relocation occurs.
