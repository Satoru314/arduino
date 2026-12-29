// Seeed XIAO RP2040 に依存するものは全部ここ
#include <stdint.h>
#include "../board.h"

// ---- レジスタ（番地） ----
#define RESETS_CLR   (*(volatile uint32_t *)0x4000F000)   // リセットを解除する窓口（1のビットだけ解除）
#define RESETS_DONE  (*(volatile uint32_t *)0x4000C008)   // 解除が終わった部品のビットが1になる
#define GPIO17_CTRL  (*(volatile uint32_t *)0x4001408C)   // GPIO17 のピン設定
#define SIO_OUT_SET  (*(volatile uint32_t *)0xD0000014)   // 1のビットのピンを High に
#define SIO_OUT_CLR  (*(volatile uint32_t *)0xD0000018)   // 1のビットのピンを Low に
#define SIO_OE_SET   (*(volatile uint32_t *)0xD0000024)   // 1のビットのピンを出力に

#define IO_BANK0   (1u << 5)    // ピン設定の部品
#define PADS_BANK0 (1u << 8)    // ピンの電気的な部品
#define LED_BIT    (1u << 17)   // ユーザー LED（赤）= GPIO17

// ---- main から呼ぶ関数 ----
void board_init(void)
{
    // GPIO の部品を起こす（リセット解除）
    RESETS_CLR = IO_BANK0 | PADS_BANK0;
    while ((RESETS_DONE & (IO_BANK0 | PADS_BANK0)) != (IO_BANK0 | PADS_BANK0)) {}

    // GPIO17 を SIO（プログラムから直接動かす係）につなぐ
    GPIO17_CTRL = 5;   // FUNCSEL = 5（SIO）

    // 出力にする。いきなり光らないよう、先に High（消灯）にしておく
    SIO_OUT_SET = LED_BIT;
    SIO_OE_SET  = LED_BIT;
}

// この LED は Low で光る
void led_on(void)  { SIO_OUT_CLR = LED_BIT; }
void led_off(void) { SIO_OUT_SET = LED_BIT; }

// ---- 起動係（フラッシュ先頭の256バイト。RP2040 だけにある） ----
// 電源を入れると、ROM がこの256バイトを RAM にコピーし、最後の4バイト（チェックサム）で
// 中身が正しいか確かめてから実行する。合わなければ USB の書き込み待ちになる。
// やること：フラッシュを「普通のメモリとして読める」状態にして、ベクタテーブルへ飛ぶ。
// 設定の中身は公式 SDK の boot2_generic_03h.S と同じ。
// 機械語をそのまま書いてあるので、中身もチェックサムもこのファイルだけで決まる。
// 中身を1つでも変えたら、チェックサムも計算し直すこと。
__attribute__((section(".boot2"), used))
const uint16_t boot2[128] = {
    0x4B0A,           // ldr  r3, =0x18000000    フラッシュ制御（XIP_SSI）の番地
    0x2100,           // movs r1, #0
    0x6099,           // str  r1, [r3, #0x08]    SSIENR = 0（いったん止める）
    0x2104,           // movs r1, #4
    0x6159,           // str  r1, [r3, #0x14]    BAUDR = 4（クロックを4分の1に）
    0x4909,           // ldr  r1, =0x001F0300
    0x6019,           // str  r1, [r3, #0x00]    CTRLR0：1本線のSPI、32bitずつ読む
    0x4909,           // ldr  r1, =0x03000218
    0x4809,           // ldr  r0, =0x180000F4
    0x6001,           // str  r1, [r0]           SPI_CTRLR0：読み出し命令 03h、24bitアドレス
    0x2100,           // movs r1, #0
    0x6059,           // str  r1, [r3, #0x04]    CTRLR1 = 0
    0x2101,           // movs r1, #1
    0x6099,           // str  r1, [r3, #0x08]    SSIENR = 1（動かす）
                      // ここから 0x10000000〜 がフラッシュとして読める
    0x4807,           // ldr  r0, =0x10000100    ベクタテーブルの場所（起動係のすぐ後ろ）
    0x4908,           // ldr  r1, =0xE000ED08    VTOR（ベクタテーブルの場所を CPU に教える）
    0x6008,           // str  r0, [r1]
    0xC803,           // ldm  r0, {r0, r1}       r0 = SP の初期値、r1 = Reset_Handler
    0xF380, 0x8808,   // msr  msp, r0
    0x4708,           // bx   r1
    0x0000,           // （すき間。下の数字を4バイト境界にそろえる）

    // 上の ldr が読む数字（32bit を下位・上位の順に16bitずつ）
    0x0000, 0x1800,   // 0x18000000
    0x0300, 0x001F,   // 0x001F0300
    0x0218, 0x0300,   // 0x03000218
    0x00F4, 0x1800,   // 0x180000F4
    0x0100, 0x1000,   // 0x10000100
    0xED08, 0xE000,   // 0xE000ED08

    // 残りは 0。最後の4バイトがチェックサム 0x0AACAA58
    // ⭐️rp2040はスタートアップコード的なものにチェックサムがいるらしい、こいつを書き込んでくれるコードを
    // llvmだけでは書けなかった、しょうがなくスタートアップコードはスタートアップコードごとバイナリでソースに書いている。
    [126] = 0xAA58, 0x0AAC,
};


// ---- 起動（main の前に動く） ----
// リンカスクリプトで付けた名前（番地はリンカが埋める）
extern uint32_t _data_start, _data_end, _data_load;
extern uint32_t _bss_start, _bss_end;
extern uint32_t _stack_top;

int main(void);

void Reset_Handler(void)
{
    __asm volatile ("cpsid i");   // 割り込みを止める

    // 初期値ありの変数：FLASH から RAM へコピー
    uint32_t *src = &_data_load;
    for (uint32_t *dst = &_data_start; dst < &_data_end; ) {
        *dst++ = *src++;
    }

    // 初期値なしの変数：0 で埋める
    for (uint32_t *dst = &_bss_start; dst < &_bss_end; ) {
        *dst++ = 0;
    }

    main();
    while (1) {}   // main から戻ってきたらここで止まる
}

// ベクタテーブル：0番目が SP の初期値、1番目がリセット後に飛ぶ先
typedef void (*vector_t)(void);

__attribute__((section(".vectors"), used))
const vector_t vector_table[] = {
    (vector_t)&_stack_top,   // 0x20040000
    Reset_Handler,           // リンカが番地（+1）を埋める
};
