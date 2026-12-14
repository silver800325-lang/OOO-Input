/* SPDX-License-Identifier: MIT */
#include "ooo_input.h"
#include <stdio.h>

enum { RUN = 1, CAST = 2 };
int main(void)
{
    OooInput input;
    ooo_init(&input, OOO_BATTLE);
    ooo_button(&input, 0, RUN, 1);
    ooo_wheel(&input, -0.5);
    ooo_wheel(&input, -1.5);
    int slot = 0;
    for (int tick = 0; tick < 5; ++tick) {
        if (tick == 1) {
            ooo_button(&input, 1, CAST, 1);
            ooo_button(&input, 1, CAST, 0);
        }
        if (tick == 3) ooo_button(&input, 0, RUN, 0);
        if (tick == 4) ooo_wheel(&input, 1);
        OooFrame frame = ooo_tick(&input, 0);
        slot = (slot + frame.slot + 3) % 3;
        printf("tick %d | slot %d | run %d | cast %d\n", tick, slot + 1,
               !!(frame.held & RUN), !!(frame.pressed & CAST));
    }
    return 0;
}
