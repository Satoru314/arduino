    .syntax unified
    .cpu cortex-m4
    .thumb

    .word 0x20008000
    .word 0x4009

    .global reset
    .thumb_func
reset:
    cpsid i

    ldr  r0, =0x40040D03
    movs r1, #0x00
    strb r1, [r0]
    movs r1, #0x40
    strb r1, [r0]

    ldr  r0, =0x40040848
    movs r1, #0x00
    str  r1, [r0]
    movs r1, #0x04
    str  r1, [r0]

    ldr  r0, =0x4004085C
    movs r1, #0x00
    str  r1, [r0]
    movs r1, #0x10
    str  r1, [r0]

    ldr  r0, =0x40040028
    ldr  r2, =0x40040024
    movs r1, #0x04
    lsls r4, r1, #16
    movs r5, #0

wait_press:
    ldr  r3, [r2]
    tst  r3, #0x80
    bne  wait_press

    eor  r5, r5, #1
    cmp  r5, #0
    beq  led_off
    str  r1, [r0]
    b    toggled
led_off:
    str  r4, [r0]
toggled:
    bl   wait

wait_release:
    ldr  r3, [r2]
    tst  r3, #0x80
    beq  wait_release
    bl   wait
    b    wait_press

wait:
    ldr  r3, =5000000
1:  subs r3, #1
    bne  1b
    bx   lr
