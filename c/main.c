// D13（基板の LED）をチカチカさせる。ボードには依存しない
#include <stdint.h>
#include "board.h"

static void wait(uint32_t n)
{
    for (volatile uint32_t i = 0; i < n; i++) {}
}

int main(void)
{
    board_init();

    while (1) {
        led_on();
        wait(1000000);
        led_off();
        wait(1000000);
        wait(1000000);
    }
}
