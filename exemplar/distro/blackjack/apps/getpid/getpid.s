.section .text
.global blackjack_getpid
blackjack_getpid:
    movi r0, 28
    svc
    ret
