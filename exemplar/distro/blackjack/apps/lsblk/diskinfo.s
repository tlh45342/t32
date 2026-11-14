; Query native T3D1 block controller, capacity in 512-byte sectors.
.section .text
.global blackjack_disk_sectors
blackjack_disk_sectors:
    movi r1, 0x9000101c
    stw r0, [r1]
    movi r2, 0x90001018
    ldw r0, [r2]
    movi r2, 0
    stw r2, [r1]
    ret
