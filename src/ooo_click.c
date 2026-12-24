/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"

static double project_edge(int edge, int extent, double start, double size,
                           int window)
{
    if (edge < 0) edge = 0;
    if (edge > extent) edge = extent;
    double point = start + size * edge / extent;
    return point < 0 ? 0 : point > window ? window : point;
}

int ooo_project_target(OooViewport v, OooTarget t, OooRect *out)
{
    OooRect c;
    if (!out || !ooo_canvas(v, &c)) return 0;
    double l = project_edge(t.left, v.ui_w, c.left, c.width, v.window_w);
    double r = project_edge(t.right, v.ui_w, c.left, c.width, v.window_w);
    double top = project_edge(t.top, v.ui_h, c.top, c.height, v.window_h);
    double bottom = project_edge(t.bottom, v.ui_h, c.top, c.height, v.window_h);
    if (r <= l || bottom <= top) return 0;
    *out = (OooRect){l, top, r - l, bottom - top};
    return 1;
}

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
