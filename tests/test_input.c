/* SPDX-License-Identifier: MIT */
#include "ooo_input.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "%s:%d failed: %s\n", __FILE__, __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

enum { RUN = 1, CAST = 2 };

static void buttons(void)
{
    OooInput in;
    ooo_init(&in, OOO_STORY);
    ooo_button(&in, OOO_SOURCES, RUN, 1);
    ooo_button(&in, 63, CAST, 1);
    ooo_button(&in, 63, 0, 0);
    OooFrame f = ooo_tick(&in, 0);
    CHECK(!f.held && f.pressed == CAST && f.released == CAST);
    f = ooo_tick(&in, 0);
    CHECK(!f.held && !f.pressed && !f.released);

    ooo_button(&in, 0, RUN, 1);
    CHECK(ooo_tick(&in, 0).pressed == RUN);
    ooo_button(&in, 0, CAST, 1); /* repeated down cannot rebind */
    CHECK(!ooo_tick(&in, 0).pressed);
    ooo_button(&in, 1, RUN | CAST, 1);
    CHECK(ooo_tick(&in, 0).pressed == CAST);
    ooo_button(&in, 1, 0, 0);
    f = ooo_tick(&in, 0);
    CHECK(f.held == RUN && f.released == CAST);
    ooo_button(&in, 0, 0, 0);
    CHECK(ooo_tick(&in, 0).released == RUN);
}

static void wheel(void)
{
    OooInput in;
    ooo_init(&in, OOO_BATTLE);
    for (int i = 0; i < 10; ++i) {
        ooo_wheel(&in, 0.1);
        CHECK(ooo_tick(&in, 0).slot == (i == 9 ? -1 : 0));
    }
    ooo_wheel(&in, 3.5);
    ooo_wheel(&in, -1);
    CHECK(ooo_tick(&in, 0).slot == 0);
    CHECK(ooo_tick(&in, 0).slot == 1);
    CHECK(ooo_tick(&in, 0).slot == 0);
    ooo_wheel(&in, -DBL_MAX);
    ooo_wheel(&in, -DBL_MAX);
    for (int i = 0; i < OOO_WHEEL_LIMIT; ++i) {
        CHECK(ooo_tick(&in, 0).slot == 1);
        CHECK(ooo_tick(&in, 0).slot == 0);
    }
    ooo_wheel(&in, NAN);
    ooo_wheel(&in, INFINITY);
    CHECK(ooo_tick(&in, 0).slot == 0);
    ooo_wheel(&in, -3.75);
    CHECK(ooo_tick(&in, -1).slot == -1);
    ooo_wheel(&in, -0.25);
    CHECK(ooo_tick(&in, 0).slot == 0);
}

static void context(void)
{
    OooInput in;
    ooo_init(&in, OOO_MENU);
    ooo_wheel(&in, 1);
    CHECK(!ooo_tick(&in, 1).slot);
    ooo_mode(&in, OOO_BATTLE);
    ooo_button(&in, 2, RUN, 1);
    ooo_wheel(&in, 2);
    ooo_mode(&in, OOO_BATTLE);
    CHECK(ooo_tick(&in, 0).slot == -1);
    ooo_capture(&in, 0);
    ooo_wheel(&in, 1);
    CHECK(ooo_tick(&in, 1).slot == 1);
    ooo_capture(&in, 1);
    OooFrame f = ooo_tick(&in, 0);
    CHECK(f.held == RUN && !f.slot);
    ooo_wheel(&in, 3);
    ooo_mode(&in, OOO_PAUSE);
    ooo_wheel(&in, -1);
    CHECK(!ooo_tick(&in, -1).slot);
    ooo_mode(&in, OOO_BATTLE);
    f = ooo_tick(&in, 0);
    CHECK(!f.held && !f.slot && !f.pressed && !f.released);
    ooo_button(&in, 2, RUN, 1);
    ooo_wheel(&in, 3);
    ooo_focus(&in, 0);
    ooo_button(&in, 1, CAST, 1);
    ooo_wheel(&in, 1);
    CHECK(!ooo_tick(&in, 1).slot);
    ooo_focus(&in, 1);
    f = ooo_tick(&in, 0);
    CHECK(!f.held && !f.slot && !f.pressed && !f.released);
}

int main(void)
{
    buttons();
    wheel();
    context();
    puts("Button, wheel and context checks passed.");
    return 0;
}
