# 08 — Interrupt Convention

## 1. Purpose

The interrupt ABI builds on the same hardware exception frame introduced for
SVC.

## 2. Hardware frame

The current common exception frame is 12 bytes on the active `r15` stack:

```text
SP+0   saved CONTROL
SP+4   saved STATUS
SP+8   saved return PC
```

`IRET` restores those three fields and restores `r15`.

## 3. General registers

Hardware does not automatically save `r0-r14`. A transparent interrupt entry
stub must preserve every general register it modifies and must restore the
interrupted program's observable state before `IRET`.

## 4. Interrupt enable

`CONTROL.IE` is the architected interrupt-enable bit. Common exception entry
clears the live IE bit after saving CONTROL. `IRET` restores the saved value.
Nested interrupts are not required by ABI v0.1.

## 5. Vectoring

`VBR` now exists and SVC uses `VBR + 0x00`. IRQ vector offsets and external IRQ
delivery are intentionally left for the timer/IRQ milestone rather than being
invented in advance.

## 6. C handlers

A future C interrupt-handler attribute may generate the software save/restore
stub automatically. Ordinary C functions are not interrupt handlers unless
wrapped by a conforming entry stub.
