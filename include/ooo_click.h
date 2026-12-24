/* SPDX-License-Identifier: MIT */
#ifndef OOO_CLICK_H
#define OOO_CLICK_H

#include "ooo_viewport.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Half-open UI bounds. List frontmost first. Each widget on the panel
   needs a distinct nonzero ID. Zero blocks clicks without activating. */
typedef struct {
    int left, top, right, bottom;
    uint32_t id;
} OooTarget;

typedef struct {
    const OooTarget *targets;
    size_t count;
    uint32_t revision; /* change when the panel or selected item changes */
} OooPanel;

/* One zero-initialized instance per pointer button. No borrowed pointers
   survive a call. Use the current viewport and panel for each edge. */
typedef struct {
    uint32_t revision, id;
} OooClick;

/* Visible part of a target in client units, clipped to the UI and the
   window. A zero ID still has geometry. On failure out stays untouched. */
int ooo_project_target(OooViewport view, OooTarget target, OooRect *out);

uint32_t ooo_hit(OooPanel panel, OooViewport view, double x, double y);
void ooo_click_begin(OooClick *click, OooPanel panel, OooViewport view,
                     double x, double y);
/* Consume the press. Return zero unless both edges hit the same target
   on the same panel revision. */
uint32_t ooo_click_end(OooClick *click, OooPanel panel, OooViewport view,
                       double x, double y);
/* Call on focus loss or pointer capture loss. */
void ooo_click_cancel(OooClick *click);

#ifdef __cplusplus
}
#endif
#endif
