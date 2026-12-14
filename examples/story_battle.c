/* SPDX-License-Identifier: MIT
 * Replay a scripted wheel test recorded in a four-participant story battle.
 * Only relative ticks and directions are needed. No game files are read.
 */
#include "ooo_input.h"
#include <stdio.h>

/* Input in vertical detents. Positive means scroll up. */
static const struct { int tick; double dy; } events[] = {
    {110, -1}, {175, -1}, {245, 1}, {300, 1}
};

/* Observed outputs normalized to previous (-1) and next (+1). */
static const struct { int tick, direction; } observed[] = {
    {110, 1}, {111, 1}, {175, 1}, {176, 1},
    {245, -1}, {246, -1}, {300, -1}, {301, -1}
};

int main(void)
{
    OooInput in;
    ooo_init(&in, OOO_BATTLE);
    int slot = 1, previous = 0, changes = 0;
    unsigned next = 0, sample = 0;
    for (int tick = 1; tick <= 305; ++tick) {
        if (next < sizeof events / sizeof events[0] && events[next].tick == tick)
            ooo_wheel(&in, events[next++].dy);

        /* The local host samples a held direction for two ticks. The
           library emits one edge. Extend it here for this comparison. */
        int edge = ooo_tick(&in, 0).slot;
        int direction = edge ? edge : previous;
        previous = edge;
        int expected = 0;
        if (sample < sizeof observed / sizeof observed[0] && observed[sample].tick == tick)
            expected = observed[sample++].direction;
        if (direction != expected) {
            fprintf(stderr, "tick %d expected %d, got %d\n", tick, expected, direction);
            return 1;
        }
        if (edge) {
            slot += edge;
            ++changes;
            printf("tick %d | slot %d\n", tick, slot);
        }
    }
    return changes == 4 && slot == 1 && sample == sizeof observed / sizeof observed[0] ? 0 : 1;
}
