// 基板の LED をチカチカさせる。ボードには依存しない
#include "board.h"

int main(void)
{
    board_init();

    while (1) {
        led_on();
        wait_ms(500);
        led_off();
        wait_ms(500);
    }
}
