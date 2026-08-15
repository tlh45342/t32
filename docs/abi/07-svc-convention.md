# 07 — SVC Convention

## 1. Status

T32 SVC ABI v0.1 is now tied to the architected `SVC` instruction and exception
frame.

## 2. Call registers

```text
r0 = service number
r1 = argument 1
r2 = argument 2
r3 = argument 3
```

Return:

```text
r0 = result
r1 = optional secondary result or status
```

A conventional signed return model is recommended: nonnegative values indicate
success and negative values indicate an error.

## 3. Instruction-level entry

A caller executes:

```asm
svc
```

The CPU pushes a 12-byte hardware frame on the current `r15` stack and transfers
control to `VBR + 0x00`.

At handler entry:

```text
SP+0   saved CONTROL
SP+4   saved STATUS
SP+8   saved return PC
```

The live `CONTROL.IE` bit is cleared on entry. `IRET` restores the saved CONTROL,
STATUS, and return PC and restores the stack pointer.

## 4. General-register preservation

Hardware does not save `r0-r14`. From the application's perspective an SVC is
function-call-like:

```text
r0-r7   caller-saved / may change
r8-r14  must be preserved by the service entry path
r15     restored by IRET
```

The handler or its entry stub is responsible for any required general-register
saving.

## 5. Relationship to BIOS

BIOS calls and operating-system SVC calls may share register conventions while
remaining distinct interfaces. The ABI does not require them to use the same
dispatch implementation.
