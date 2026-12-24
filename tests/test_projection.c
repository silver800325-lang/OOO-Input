/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"
#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); \
    return 1; \
} } while (0)

int main(void)
{
    OooViewport v = {200, 100, 100, 100, OOO_FIT};
    OooRect r;
    CHECK(ooo_canvas(v, &r));
    CHECK(r.left == 50 && r.top == 0 && r.width == 100 && r.height == 100);
    OooTarget clipped = {-10, 10, 60, 40, 0};
    CHECK(ooo_project_target(v, clipped, &r));
    CHECK(r.left == 50 && r.top == 10 && r.width == 60 && r.height == 30);
    v.scale = OOO_FILL;
    CHECK(ooo_canvas(v, &r) && r.top == -50 && r.height == 200);
    CHECK(ooo_project_target(v, clipped, &r));
    CHECK(r.left == 0 && r.top == 0 && r.width == 120 && r.height == 30);
    CHECK(!ooo_project_target(v, (OooTarget){0, 0, 40, 25, 1}, &r));
    CHECK(!ooo_project_target(v, (OooTarget){0, 40, 0, 80, 1}, &r));
    CHECK(!ooo_project_target(v, (OooTarget){50, 40, 25, 80, 1}, &r));
    CHECK(!ooo_project_target(v, clipped, NULL));
    v.window_w = 0;
    CHECK(!ooo_canvas(v, &r) && !ooo_project_target(v, clipped, &r));
    CHECK(r.left == 0 && r.top == 0 && r.width == 120 && r.height == 30);

    /* Compare the painted pixels with the input path for fractional scales,
       portrait and landscape windows, including partially cropped buttons. */
    const OooTarget button = {17, 11, 76, 53, 7};
    OooPanel panel = {&button, 1, 1};
    for (int mode = OOO_FIT; mode <= OOO_STRETCH; ++mode) {
        for (int w = 93; w <= 251; w += 79) {
            v = (OooViewport){w, 127, 96, 64, (OooScale)mode};
            CHECK(ooo_project_target(v, button, &r));
            for (int y = 0; y < v.window_h; ++y) {
                for (int x = 0; x < w; ++x) {
                    double px = x + 0.5, py = y + 0.5;
                    int inside = px >= r.left && px < r.left + r.width &&
                                 py >= r.top && py < r.top + r.height;
                    CHECK(ooo_hit(panel, v, px, py) == (inside ? 7u : 0u));
                }
            }
        }
    }
    puts("Projection and picking agree.");
    return 0;
}
