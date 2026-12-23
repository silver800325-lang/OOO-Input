/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"
#include <math.h>
#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); return 1; \
} } while (0)

int main(void)
{
    const OooTarget targets[] = {
        {30, 30, 35, 35, 0}, /* disabled control above the first button */
        {20, 20, 50, 60, 1}, {50, 20, 80, 60, 2}
    };
    OooPanel panel = {targets, 3, 7};
    OooViewport v = {100, 120, 100, 100, OOO_FIT};
    OooClick left = {0};
    CHECK(!ooo_hit((OooPanel){0}, v, 24, 42));
    CHECK(!ooo_hit(panel, v, 24, 5));
    CHECK(!ooo_hit(panel, v, NAN, 42));
    CHECK(!ooo_hit(panel, v, 30, 40));
    CHECK(ooo_hit(panel, v, 20, 30) == 1);
    CHECK(ooo_hit(panel, v, 49.9, 69.9) == 1);
    CHECK(ooo_hit(panel, v, 50, 30) == 2);
    CHECK(!ooo_hit(panel, v, 80, 30));
    CHECK(!ooo_hit(panel, v, 50, 70));
    CHECK(!ooo_click_end(&left, panel, v, 24, 42));
    ooo_click_begin(&left, panel, v, 24, 42);
    CHECK(ooo_click_end(&left, panel, v, 45, 34) == 1);
    CHECK(!ooo_click_end(&left, panel, v, 45, 34));
    ooo_click_begin(&left, panel, v, 24, 42);
    CHECK(!ooo_click_end(&left, panel, v, 60, 42));
    CHECK(!ooo_click_end(&left, panel, v, 24, 42));
    ooo_click_begin(&left, panel, v, 24, 5);
    CHECK(!ooo_click_end(&left, panel, v, 24, 42));
    ooo_click_begin(&left, panel, v, 24, 42);
    ooo_click_cancel(&left);
    CHECK(!ooo_click_end(&left, panel, v, 24, 42));
    /* A different selection can reuse the exact same button ID and bounds. */
    ooo_click_begin(&left, panel, v, 24, 42);
    ++panel.revision;
    CHECK(!ooo_click_end(&left, panel, v, 24, 42));
    ooo_click_begin(&left, panel, v, 24, 42);
    v.window_w *= 2;
    v.window_h *= 2;
    CHECK(ooo_click_end(&left, panel, v, 48, 84) == 1);
    return 0;
}
