/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"

uint32_t ooo_hit(OooPanel panel, OooViewport view, double x, double y)
{
    int u, v;
    if (!ooo_pointer(view, x, y, &u, &v)) return 0;
    for (size_t i = 0; i < panel.count; ++i) {
        const OooTarget *t = &panel.targets[i];
        if (u >= t->left && u < t->right && v >= t->top && v < t->bottom)
            return t->id;
    }
    return 0;
}

void ooo_click_begin(OooClick *click, OooPanel panel, OooViewport view,
                     double x, double y)
{
    click->revision = panel.revision;
    click->id = ooo_hit(panel, view, x, y);
}

void ooo_click_cancel(OooClick *click)
{
    click->id = 0;
}

uint32_t ooo_click_end(OooClick *click, OooPanel panel, OooViewport view,
                       double x, double y)
{
    uint32_t id = click->id;
    ooo_click_cancel(click);
    if (!id || click->revision != panel.revision) return 0;
    return ooo_hit(panel, view, x, y) == id ? id : 0;
}
