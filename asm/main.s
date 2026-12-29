@ 命令セット: ARMv7-M Thumb-2（Cortex-M4 / UNO R4 の RA4M1）、GNUアセンブラ文法
@ D5 のボタンを押すたびに D13 の LED の ON/OFF が切り替わる
    .syntax unified
    .cpu cortex-m4
    .thumb

@ ── ベクタテーブル（0x4000 に置く）──
    .word 0x20008000        @ 最初のスタックの位置（RAMの終わり）
    .word 0x4009            @ リセット後に飛ぶ場所

    .global reset           @ リンカに「ここが入口」と教える（-e reset と対）
    .thumb_func
reset:
    @ [cpsid i] 割り込みを禁止する（i = 普通の割り込み）
    cpsid i                 @ 割り込みを止める（ブートローダーの名残り対策）

    @ ピン設定（PFS）の書き込み保護を外す
    @ [ldr rX, =値] 32bitの値をレジスタに入れる（値はアセンブラが近くに置いて、そこから読む）
    ldr  r0, =0x40040D03    @ PWPR
    @ [movs rX, #値] 0〜255の小さい値をレジスタに入れる（s = 結果でフラグも更新）
    movs r1, #0x00
    @ [strb rX, [rY]] rX の下位1バイトを、rY が指す番地に書く
    strb r1, [r0]           @ B0WI = 0
    movs r1, #0x40
    strb r1, [r0]           @ PFSWE = 1

    @ P102（D13）を LED の出力に使うため、ブートローダーが残した PWM から GPIO 出力に戻す
    ldr  r0, =0x40040848    @ P102PFS
    movs r1, #0x00
    @ [str rX, [rY]] rX の4バイトを、rY が指す番地に書く
    str  r1, [r0]           @ まず PMR=0（PWMなどの周辺機能を外す）
    movs r1, #0x04
    str  r1, [r0]           @ それから PDR=1（GPIO出力）

    @ P107（D5・ボタン）を「入力＋プルアップ」にする
    ldr  r0, =0x4004085C    @ P107PFS
    movs r1, #0x00
    str  r1, [r0]           @ まず PMR=0
    movs r1, #0x10
    str  r1, [r0]           @ PCR=1（プルアップ）、PDR=0（入力）

    ldr  r0, =0x40040028    @ PORT1 の PCNTR3（LED の ON/OFF）
    ldr  r2, =0x40040024    @ PORT1 の PCNTR2（ピンの今の状態を読む）
    movs r1, #0x04          @ LED ON 用の値（bit2 = P102）
    @ [lsls rX, rY, #n] rY を左に n ビットずらして rX に入れる
    lsls r4, r1, #16        @ LED OFF 用の値（bit18）
    movs r5, #0             @ LED の今の状態（0 = 消えてる、1 = 点いてる）

wait_press:                 @ ボタンが押されるのを待つ
    @ [ldr rX, [rY]] rY が指す番地から4バイト読んで rX に入れる
    ldr  r3, [r2]
    @ [tst rX, #値] rX と値の AND が0かどうかだけフラグに残す（rX は変わらない）
    tst  r3, #0x80          @ bit7 = P107（押してない=1、押してる=0）
    @ [bne 場所] 直前の結果が0でなければ飛ぶ（ne = not equal）
    bne  wait_press         @ 1（押してない）なら、まだ待つ

    @ 押された → LED の状態を反転
    @ [eor rX, rY, #値] rY と値の XOR を rX に入れる（1 と XOR すると 0 と 1 が入れ替わる）
    eor  r5, r5, #1
    @ [cmp rX, #値] rX − 値 を計算して、結果をフラグにだけ残す
    cmp  r5, #0
    @ [beq 場所] 直前の結果が0なら飛ぶ（eq = equal）
    beq  led_off
    str  r1, [r0]           @ LED ON
    @ [b 場所] 無条件で飛ぶ
    b    toggled
led_off:
    str  r4, [r0]           @ LED OFF
toggled:
    @ [bl 場所] 戻り先を lr に入れてから飛ぶ（関数呼び出し）
    bl   wait               @ 押した瞬間のガタガタ（チャタリング）が収まるのを待つ

wait_release:               @ ボタンが離されるのを待つ
    ldr  r3, [r2]
    tst  r3, #0x80
    beq  wait_release       @ 0（押してる）なら、まだ待つ
    bl   wait               @ 離した瞬間のガタガタが収まるのを待つ
    b    wait_press

wait:                       @ 空ループで時間つぶし（だいたい 0.4秒）
    ldr  r3, =5000000
    @ [subs rX, #n] rX から n を引く（s = 結果が0かどうかをフラグに残す）
1:  subs r3, #1
    bne  1b
    @ [bx lr] lr の番地へ戻る（関数から戻る）
    bx   lr
