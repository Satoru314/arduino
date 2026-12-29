// ボードが main に見せる関数の一覧（どのボードでも同じ）
#pragma once

void board_init(void);   // ピンの準備。最初に1回呼ぶ
void led_on(void);
void led_off(void);
