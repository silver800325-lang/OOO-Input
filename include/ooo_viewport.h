/* SPDX-License-Identifier: MIT */
#ifndef OOO_VIEWPORT_H
#define OOO_VIEWPORT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { OOO_FIT, OOO_FILL, OOO_STRETCH } OooScale;
typedef struct {
    int window_w, window_h, ui_w, ui_h;
    OooScale scale;
} OooViewport;

typedef struct {
    double left, top, width, height;
} OooRect;

/* Full UI canvas in client units, before clipping. FILL may produce
 * negative offsets. Returns zero without changing out on invalid input. */
int ooo_canvas(OooViewport view, OooRect *out);

/* Use window client coordinates and dimensions in the same units.
 * Return zero for black bars, out-of-window clicks and invalid dimensions.
 * On failure, both outputs are left untouched. */
int ooo_pointer(OooViewport view, double x, double y, int *ui_x, int *ui_y);

#ifdef __cplusplus
}
#endif
#endif
