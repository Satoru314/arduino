@ 命令セット: ARMv7-M Thumb-2（Cortex-M4 / UNO R4 の RA4M1）、GNUアセンブラ文法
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

    @ P102 を「PWM」から「ただのGPIO出力」に戻す
    ldr  r0, =0x40040848    @ P102PFS
    movs r1, #0x00
    @ [str rX, [rY]] rX の4バイトを、rY が指す番地に書く
    str  r1, [r0]           @ まず PMR=0（PWMなどの周辺機能を外す）
    movs r1, #0x04
    str  r1, [r0]           @ それから PDR=1（GPIO出力）

    ldr  r0, =0x40040028    @ PORT1 の PCNTR3（下位16bit=セット、上位16bit=リセット）
    movs r1, #0x04          @ bit2 = P102
loop:
    str  r1, [r0]           @ LED ON
    @ [bl 場所] 戻り先を lr に入れてから飛ぶ（関数呼び出し）
    bl   wait
    @ [lsls rX, rY, #n] rY を左に n ビットずらして rX に入れる
    lsls r2, r1, #16
    str  r2, [r0]           @ LED OFF
    bl   wait
    @ [b 場所] 無条件で飛ぶ
    b    loop

wait:                       @ 空ループで時間つぶし
    ldr  r3, =4000000
    @ [subs rX, #n] rX から n を引く（s = 結果が0かどうかをフラグに残す）
1:  subs r3, #1
    @ [bne 場所] 直前の結果が0でなければ飛ぶ（ne = not equal）
    bne  1b
    @ [bx lr] lr の番地へ戻る（関数から戻る）
    bx   lr