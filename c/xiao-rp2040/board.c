// Seeed XIAO RP2040 に依存するものは全部ここ
#include <stdint.h>
#include "../board.h"

// ---- レジスタ（番地） ----
#define RESETS_CLR   (*(volatile uint32_t *)0x4000F000)   // リセットを解除する窓口（1のビットだけ解除）
#define RESETS_DONE  (*(volatile uint32_t *)0x4000C008)   // 解除が終わった部品のビットが1になる
#define GPIO11_CTRL  (*(volatile uint32_t *)0x4001405C)   // GPIO11 のピン設定（GPIO12 の LED の電源）
#define GPIO12_CTRL  (*(volatile uint32_t *)0x40014064)   // GPIO12 のピン設定（色を指定できる LED）
#define GPIO17_CTRL  (*(volatile uint32_t *)0x4001408C)   // GPIO17 のピン設定（ユーザー LED の赤）
#define SIO_OUT_SET  (*(volatile uint32_t *)0xD0000014)   // 1のビットのピンを High に
#define SIO_OE_SET   (*(volatile uint32_t *)0xD0000024)   // 1のビットのピンを出力に
#define PIO0_CTRL          (*(volatile uint32_t *)0x50200000)   // PIO0 の係（SM）を動かす・止める
#define PIO0_FSTAT         (*(volatile uint32_t *)0x50200004)   // 送り待ちの箱がいっぱいか
#define PIO0_TXF0          (*(volatile uint32_t *)0x50200010)   // SM0 に渡すデータの箱
#define PIO0_INSTR_MEM     ((volatile uint32_t *)0x50200048)    // PIO のプログラムを置く場所（32命令分）
#define PIO0_SM0_CLKDIV    (*(volatile uint32_t *)0x502000C8)   // SM0 の速さ（クロックを何分の1にするか）
#define PIO0_SM0_EXECCTRL  (*(volatile uint32_t *)0x502000CC)   // SM0 のプログラムの折り返し位置
#define PIO0_SM0_SHIFTCTRL (*(volatile uint32_t *)0x502000D0)   // SM0 がデータを取り出す向きと量
#define PIO0_SM0_INSTR     (*(volatile uint32_t *)0x502000D8)   // ここに書いた命令を SM0 がすぐ実行する
#define PIO0_SM0_PINCTRL   (*(volatile uint32_t *)0x502000DC)   // SM0 がどのピンを動かすか
#define XOSC_CTRL    (*(volatile uint32_t *)0x40024000)   // 水晶発振器の操作
#define XOSC_STATUS  (*(volatile uint32_t *)0x40024004)   // 水晶発振器の状態
#define XOSC_STARTUP (*(volatile uint32_t *)0x4002400C)   // 水晶が安定するまでの待ち時間
#define CLK_REF_CTRL (*(volatile uint32_t *)0x40008030)   // clk_ref（基準クロック）の元を選ぶ
#define CLK_REF_SEL  (*(volatile uint32_t *)0x40008038)   // 今どれが選ばれてるか
#define SYST_CSR     (*(volatile uint32_t *)0xE000E010)   // SysTick（CPU 内蔵のタイマー）の操作
#define SYST_RVR     (*(volatile uint32_t *)0xE000E014)   // 何クロックで1周するか
#define SYST_CVR     (*(volatile uint32_t *)0xE000E018)   // 今の値

#define IO_BANK0   (1u << 5)    // ピン設定の部品
#define PADS_BANK0 (1u << 8)    // ピンの電気的な部品
#define PIO0       (1u << 10)   // PIO0 の部品
#define NEO_PWR    (1u << 11)   // GPIO12 の LED の電源 = GPIO11
#define USER_LED   (1u << 17)   // ユーザー LED（赤）= GPIO17。今回は使わず消しておく
#define CPU_HZ     12000000     // 水晶 12MHz に切り替えたあとの速さ

// GPIO12 の LED（WS2812）に色データを送る PIO のプログラム（公式の例 ws2812.pio と同じ）
// 1ビットを10クロックで送る。0なら High 2クロック → Low 8クロック、1なら High 7クロック → Low 3クロック
static const uint16_t ws2812[4] = {
    0x6221,   // 0: out x, 1     side 0 [2]   データを1ビット取り出して x へ。ピンは Low
    0x1123,   // 1: jmp !x, 3    side 1 [1]   ピンを High に。x が0なら 3 へ
    0x1400,   // 2: jmp 0        side 1 [4]   1のとき：High を続けて 0 へ
    0xA442,   // 3: nop          side 0 [4]   0のとき：Low にして 0 へ（折り返し）
};

// ---- main から呼ぶ関数 ----
void board_init(void)
{
    // クロックを水晶（12MHz）に切り替える。起動直後の内蔵発振器は速さがばらつくため
    XOSC_CTRL    = 0xAA0;                    // FREQ_RANGE：1〜15MHz の水晶
    XOSC_STARTUP = 47 * 64;                  // 安定待ち（約64ms）
    XOSC_CTRL    = 0xAA0 | (0xFAB << 12);    // ENABLE = 0xFAB（動かす）
    while (!(XOSC_STATUS & (1u << 31))) {}   // STABLE になるまで待つ
    CLK_REF_CTRL = 2;                        // clk_ref の元を水晶に。CPU のクロックは clk_ref から来てる
    while (!(CLK_REF_SEL & (1u << 2))) {}    // 切り替わるまで待つ

    // SysTick を 1ms で1周するようにして動かす
    SYST_RVR = CPU_HZ / 1000 - 1;
    SYST_CVR = 0;
    SYST_CSR = 5;   // ENABLE = 1、CLKSOURCE = 1（CPU のクロックで数える）

    // GPIO と PIO0 の部品を起こす（リセット解除）
    RESETS_CLR = IO_BANK0 | PADS_BANK0 | PIO0;
    while ((RESETS_DONE & (IO_BANK0 | PADS_BANK0 | PIO0)) != (IO_BANK0 | PADS_BANK0 | PIO0)) {}

    // ユーザー LED（GPIO17）は使わないので、High の出力にして消しておく（Low で光る LED のため）
    GPIO17_CTRL = 5;   // FUNCSEL = 5（SIO）
    SIO_OUT_SET = USER_LED;
    SIO_OE_SET  = USER_LED;

    // GPIO12 の LED の電源を入れる（GPIO11 を High の出力に）
    GPIO11_CTRL = 5;   // FUNCSEL = 5（SIO）
    SIO_OUT_SET = NEO_PWR;
    SIO_OE_SET  = NEO_PWR;

    // PIO にプログラムを置いて、SM0（PIO の中の係の1つ）が GPIO12 を動かすように設定する
    for (int i = 0; i < 4; i++) {
        PIO0_INSTR_MEM[i] = ws2812[i];
    }
    PIO0_SM0_PINCTRL   = (1u << 29)     // SIDESET_COUNT = 1（命令の横でピンを1本動かす）
                       | (1u << 26)     // SET_COUNT = 1
                       | (12u << 10)    // SIDESET_BASE = 12（動かすピンは GPIO12）
                       | (12u << 5);    // SET_BASE = 12
    PIO0_SM0_EXECCTRL  = (3u << 12);    // WRAP_TOP = 3（3番の次は 0番に戻る）
    PIO0_SM0_SHIFTCTRL = (1u << 30)     // FJOIN_TX（受け取り用の箱も送り用に回す）
                       | (24u << 25)    // PULL_THRESH = 24（1回のデータは24ビット）
                       | (1u << 17);    // AUTOPULL（使い切ったら次のデータを自動で取る）。上のビットから送る
    PIO0_SM0_CLKDIV    = (1u << 16) | (128u << 8);   // 12MHz を 1.5 で割って 8MHz → 1ビット10クロックで 800kHz
    PIO0_SM0_INSTR     = 0xE081;        // set pindirs, 1：GPIO12 を出力にする
    PIO0_SM0_INSTR     = 0x0000;        // jmp 0：プログラムの先頭へ
    GPIO12_CTRL        = 6;             // FUNCSEL = 6（PIO0 につなぐ）
    PIO0_CTRL          = 1;             // SM0 を動かす
}

// GPIO12 の LED に色を送る。この LED は 緑・赤・青 の順に8ビットずつ受け取る
static void neopixel(uint8_t r, uint8_t g, uint8_t b)
{
    while (PIO0_FSTAT & (1u << 16)) {}   // SM0 の箱がいっぱいなら空くまで待つ
    PIO0_TXF0 = ((uint32_t)g << 24) | ((uint32_t)r << 16) | ((uint32_t)b << 8);   // 上の24ビットに入れる
}

void led_on(void)  { neopixel(32, 0, 0); }   // 赤だけ（最大255。まぶしいので32）
void led_off(void) { neopixel(0, 0, 0); }

void wait_ms(uint32_t ms)
{
    while (ms--) {
        while (!(SYST_CSR & (1u << 16))) {}   // 1周すると COUNTFLAG が1になる（読むと0に戻る）
    }
}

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
    // llvmだけでは書けなかった、しょうがなくスタートアップコードはチェックサムごとまるごとバイナリでソースに書いている。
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
