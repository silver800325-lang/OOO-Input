/* SPDX-License-Identifier: MIT */
#include "ooo_input.h"
#include <math.h>
#include <string.h>

static void clear_wheel(OooInput *in)
{
    in->pending = 0;
    in->fraction = 0;
    in->gap = 0;
}

static void clear_actions(OooInput *in)
{
    memset(in->binding, 0, sizeof in->binding);
    in->held = in->pressed = in->released = 0;
    clear_wheel(in);
}

void ooo_init(OooInput *in, OooMode mode)
{
    memset(in, 0, sizeof *in);
    in->mode = mode;
    in->focused = in->captured = 1;
}

void ooo_mode(OooInput *in, OooMode mode)
{
    if (in->mode != mode) {
        clear_actions(in);
        in->mode = mode;
    }
}

void ooo_focus(OooInput *in, int focused)
{
    in->focused = !!focused;
    if (!focused) clear_actions(in);
}

void ooo_capture(OooInput *in, int captured)
{
    in->captured = !!captured;
    if (!captured) clear_wheel(in);
}

void ooo_button(OooInput *in, unsigned source, uint32_t mask, int down)
{
    if (!in->focused || source >= OOO_SOURCES) return;
    if (down) {
        if (in->binding[source]) return;
        in->binding[source] = mask;
        in->pressed |= mask & ~in->held;
        in->held |= mask;
    } else if (in->binding[source]) {
        /* A release uses the binding recorded on key-down. Another key
           may still be holding one or more of the same action bits. */
        uint32_t remaining = 0;
        in->binding[source] = 0;
        for (unsigned i = 0; i < OOO_SOURCES; ++i)
            remaining |= in->binding[i];
        in->released |= in->held & ~remaining;
        in->held = remaining;
    }
}

void ooo_wheel(OooInput *in, double dy)
{
    if (!in->focused || !in->captured || in->mode != OOO_BATTLE ||
        !isfinite(dy) || dy == 0) return;

    /* SDL-style positive Y is up. Discard stale momentum on reversal. */
    if ((dy > 0 && (in->fraction < 0 || in->pending < 0)) ||
        (dy < 0 && (in->fraction > 0 || in->pending > 0))) {
        in->fraction = 0;
        in->pending = 0;
    }
    if (dy > OOO_WHEEL_LIMIT) dy = OOO_WHEEL_LIMIT;
    if (dy < -OOO_WHEEL_LIMIT) dy = -OOO_WHEEL_LIMIT;
    double sum = in->fraction + dy;
    /* Accumulated fractional detents can land just below an integer. */
    int whole = (int)(sum + (sum > 0 ? 1e-6 : -1e-6));
    in->fraction = sum - whole;
    if ((sum > 0 && in->fraction < 0) || (sum < 0 && in->fraction > 0))
        in->fraction = 0;
    in->pending += whole;
    if (in->pending > OOO_WHEEL_LIMIT) in->pending = OOO_WHEEL_LIMIT;
    if (in->pending < -OOO_WHEEL_LIMIT) in->pending = -OOO_WHEEL_LIMIT;
}

OooFrame ooo_tick(OooInput *in, int keyboard_slot)
{
    OooFrame result = {in->held, in->pressed, in->released, 0};
    in->pressed = in->released = 0;
    if (!in->focused || in->mode != OOO_BATTLE) return result;
    if (keyboard_slot) {
        clear_wheel(in);
        result.slot = keyboard_slot < 0 ? -1 : 1;
    } else if (in->gap) {
        --in->gap;
    } else if (in->pending) {
        result.slot = in->pending > 0 ? -1 : 1;
        in->pending += result.slot;
        in->gap = 1;
    }
    return result;
}
