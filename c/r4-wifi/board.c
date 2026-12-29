// UNO R4 WiFi（RA4M1）に依存するものは全部ここ
#include <stdint.h>
#include "../board.h"

// ---- レジスタ（番地） ----
#define PWPR         (*(volatile uint8_t  *)0x40040D03)   // 鍵
#define P102PFS      (*(volatile uint32_t *)0x40040848)   // P102（D13）のピン設定
#define PORT1_PCNTR3 (*(volatile uint32_t *)0x40040028)   // PORT1 の出力の窓口

#define SYST_CSR     (*(volatile uint32_t *)0xE000E010)   // SysTick（CPU 内蔵のタイマー）の操作
#define SYST_RVR     (*(volatile uint32_t *)0xE000E014)   // 何クロックで1周するか
#define SYST_CVR     (*(volatile uint32_t *)0xE000E018)   // 今の値

#define LED_BIT (1u << 2)   // D13 = P102 は bit2
#define CPU_HZ  48000000    // ブートローダーが 48MHz にしてある前提（自分では設定してない）

// ---- main から呼ぶ関数 ----
void board_init(void)
{
    // SysTick を 1ms で1周するようにして動かす
    SYST_RVR = CPU_HZ / 1000 - 1;
    SYST_CVR = 0;
    SYST_CSR = 5;   // ENABLE = 1、CLKSOURCE = 1（CPU のクロックで数える）

    // 鍵を開ける
    PWPR = 0x00;   // B0WI = 0（外側）
    PWPR = 0x40;   // PFSWE = 1（内側）

    // D13 を PWM から ただの出力に戻す
    P102PFS = 0x00;   // まず PMR = 0
    P102PFS = 0x04;   // それから PDR = 1（出力）

    // 鍵を閉める（開けたのと逆の順番）
    PWPR = 0x00;   // PFSWE = 0
    PWPR = 0x80;   // B0WI = 1
}

void led_on(void)  { PORT1_PCNTR3 = LED_BIT; }         // 下16bit（POSR）
void led_off(void) { PORT1_PCNTR3 = LED_BIT << 16; }   // 上16bit（PORR）

void wait_ms(uint32_t ms)
{
    while (ms--) {
        while (!(SYST_CSR & (1u << 16))) {}   // 1周すると COUNTFLAG が1になる（読むと0に戻る）
    }
}

// ---- 起動（main の前に動く） ----
// リンカスクリプトで付けた名前（番地はリンカが埋める）
extern uint32_t _data_start, _data_end, _data_load;
extern uint32_t _bss_start, _bss_end;
extern uint32_t _stack_top;

int main(void);

void Reset_Handler(void)
{
    __asm volatile ("cpsid i");   // 割り込みを止める（ブートローダーの名残り対策）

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
    (vector_t)&_stack_top,   // 0x20008000
    Reset_Handler,           // リンカが番地（+1）を埋める
};
