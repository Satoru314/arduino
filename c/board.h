// ヘッダファイル、関数のシグネチャのみ記載する。契約である。
// ボードが main に見せる関数の一覧（どのボードでも同じ）
#pragma once
#include <stdint.h>

void board_init(void);       // ピンやクロックの準備。最初に1回呼ぶ
void led_on(void);
void led_off(void);
void wait_ms(uint32_t ms);   // ms ミリ秒待つ
