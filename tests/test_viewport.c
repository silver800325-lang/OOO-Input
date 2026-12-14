/* SPDX-License-Identifier: MIT */
#include "ooo_viewport.h"
#include <math.h>
#include <stdio.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); \
        return 1; \
    } \
} while (0)

int main(void)
{
    int x = -1, y = -1;
    OooViewport v = {2560, 1600, 960, 544, OOO_FIT};
    CHECK(!ooo_pointer(v, 1280, 74, &x, &y));
    CHECK(!ooo_pointer(v, 1280, 1526, &x, &y));
    CHECK(!ooo_pointer(v, NAN, 800, &x, &y));
    CHECK(x == -1 && y == -1);
    CHECK(ooo_pointer(v, 1280, 800, &x, &y) && x == 480 && y == 272);
    CHECK(ooo_pointer(v, 2559, 1525, &x, &y) && x == 959 && y == 543);
    v.scale = OOO_FILL;
    CHECK(ooo_pointer(v, 0, 0, &x, &y) && x == 44 && y == 0);
    v.scale = OOO_STRETCH;
    CHECK(ooo_pointer(v, 0, 0, &x, &y) && x == 0 && y == 0);
    CHECK(!ooo_pointer(v, 2560, 0, &x, &y));
    v = (OooViewport){2560, 1088, 960, 544, OOO_FIT};
    CHECK(!ooo_pointer(v, 319, 0, &x, &y));
    CHECK(!ooo_pointer(v, 2240, 0, &x, &y));
    CHECK(ooo_pointer(v, 320, 0, &x, &y) && x == 0 && y == 0);
    v.window_h = 0;
    CHECK(!ooo_pointer(v, 320, 0, &x, &y));
    puts("Pointer mapping checks passed.");
    return 0;
}
