/* SPDX-License-Identifier: MIT */
#ifndef OOO_INPUT_H
#define OOO_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Give each physical key or mouse button a distinct source ID, 0..63.
   The host maps sources to actions. Multiple sources may share an action. */
enum { OOO_SOURCES = 64, OOO_WHEEL_LIMIT = 4 };
typedef enum {
    OOO_MENU, OOO_STORY, OOO_BATTLE, OOO_PAUSE
} OooMode;

typedef struct {
    uint32_t held;       /* logical actions still down at the tick boundary */
    uint32_t pressed;    /* includes taps that ended between ticks */
    uint32_t released;   /* a short tap can appear in both edge masks */
    int slot;            /* -1 previous, +1 next, 0 no change */
} OooFrame;

typedef struct {
    uint32_t binding[OOO_SOURCES];
    uint32_t held, pressed, released;
    OooMode mode;
    int focused, captured;
    double fraction;
    int pending;
    unsigned gap;
} OooInput;

/* Initialize once. Call all functions for an instance on the same thread. */
void ooo_init(OooInput *in, OooMode mode);
void ooo_mode(OooInput *in, OooMode mode);
void ooo_focus(OooInput *in, int focused);
void ooo_capture(OooInput *in, int captured);
void ooo_button(OooInput *in, unsigned source, uint32_t mask, int down);
void ooo_wheel(OooInput *in, double vertical_detents);

/* One call per simulation tick. Pass -1/+1 on a keyboard slot edge or
   zero otherwise. A nonzero value cancels pending wheel steps. */
OooFrame ooo_tick(OooInput *in, int keyboard_slot);

#ifdef __cplusplus
}
#endif
#endif
