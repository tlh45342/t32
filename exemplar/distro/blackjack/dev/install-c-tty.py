#!/usr/bin/env python3
"""Replace old assembly ANSI parser with a C TTY call; idempotent."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=root/"src/start.s"
s=p.read_text()
a=s.index("blackjack_svc_write_loop:\n")
b=s.index("blackjack_svc_write_done:\n",a)
replacement="""blackjack_svc_write_loop:
    jz   r10, blackjack_svc_write_done
    ldb  r0, [r9]
    ; C owns ANSI parsing and console policy. Preserve the write loop.
    push r9
    push r10
    push r11
    call tty_write_byte
    pop  r11
    pop  r10
    pop  r9
    addi r9, r9, 1
    subi r10, r10, 1
    jmp  blackjack_svc_write_loop
"""
if "call tty_write_byte" in s[a:b]:
    print("PASS C TTY already installed")
else:
    assert "blackjack_tty_escape:" in s[a:b]
    s=s[:a]+replacement+s[b:]
    p.write_text(s)
    print("PASS removed assembly ANSI state machine")
