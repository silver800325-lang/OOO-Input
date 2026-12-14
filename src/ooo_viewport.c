/* SPDX-License-Identifier: MIT */
#include "ooo_viewport.h"

int ooo_pointer(OooViewport v, double x, double y, int *ui_x, int *ui_y)
{
    if (!ui_x || !ui_y || v.ui_w <= 0 || v.ui_h <= 0 ||
        !(x >= 0 && x < v.window_w && y >= 0 && y < v.window_h))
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
    double left = (v.window_w - width) / 2;
    double top = (v.window_h - height) / 2;
    if (x < left || y < top || x >= left + width || y >= top + height)
        return 0;

    double u = (x - left) * v.ui_w / width;
    double w = (y - top) * v.ui_h / height;
    *ui_x = u < v.ui_w ? (int)u : v.ui_w - 1;
    *ui_y = w < v.ui_h ? (int)w : v.ui_h - 1;
    return 1;
}
