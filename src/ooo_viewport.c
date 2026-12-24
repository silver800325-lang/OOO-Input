/* SPDX-License-Identifier: MIT */
#include "ooo_viewport.h"

int ooo_canvas(OooViewport v, OooRect *out)
{
    if (!out || v.ui_w <= 0 || v.ui_h <= 0 || v.window_w <= 0 || v.window_h <= 0)
        return 0;

    double width = v.window_w, height = v.window_h;
    if (v.scale != OOO_STRETCH) {
        if (v.scale != OOO_FIT && v.scale != OOO_FILL) return 0;
        int wider = width * v.ui_h > height * v.ui_w;
        if (wider == (v.scale == OOO_FIT))
            width = height * v.ui_w / v.ui_h;
        else
            height = width * v.ui_h / v.ui_w;
    }
    *out = (OooRect){(v.window_w - width) / 2, (v.window_h - height) / 2,
                     width, height};
    return 1;
}

int ooo_pointer(OooViewport v, double x, double y, int *ui_x, int *ui_y)
{
    OooRect canvas;
    if (!ui_x || !ui_y || !ooo_canvas(v, &canvas) ||
        !(x >= 0 && x < v.window_w && y >= 0 && y < v.window_h) ||
        x < canvas.left || y < canvas.top ||
        x >= canvas.left + canvas.width || y >= canvas.top + canvas.height)
        return 0;

    double u = (x - canvas.left) * v.ui_w / canvas.width;
    double w = (y - canvas.top) * v.ui_h / canvas.height;
    *ui_x = u < v.ui_w ? (int)u : v.ui_w - 1;
    *ui_y = w < v.ui_h ? (int)w : v.ui_h - 1;
    return 1;
}
