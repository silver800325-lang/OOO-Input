/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"
#include "ooo_input.h"
#include <stdio.h>

/* Synthetic layouts. The host decides what each action does. */
enum { BACK = 1, RESUME, TITLE, QUIT, REVIEW, REMOVE, CANCEL };
static const OooTarget pause_buttons[] = {
    {300, 160, 660, 220, RESUME},
    {300, 232, 660, 292, TITLE},
    {300, 304, 660, 364, QUIT}
};
static const OooTarget review_buttons[] = {
    {440, 352, 536, 400, REVIEW}, {540, 352, 636, 400, CANCEL}
};
static const OooTarget confirm_buttons[] = {
    {374, 352, 468, 400, REMOVE}, {540, 352, 636, 400, CANCEL}
};

int main(void)
{
    OooInput input;
    OooClick left = {0};
    OooViewport view = {1920, 1088, 960, 544, OOO_FIT};
    OooPanel panel = {pause_buttons, 3, 1};
    ooo_init(&input, OOO_STORY);
    /* A short Escape tap opens pause. Do not reuse it to close pause. */
    ooo_button(&input, 0, BACK, 1);
    ooo_button(&input, 0, 0, 0);
    if (ooo_tick(&input, 0).pressed & BACK) ooo_mode(&input, OOO_PAUSE);
    if (input.mode != OOO_PAUSE || ooo_tick(&input, 0).pressed) return 1;
    ooo_click_begin(&left, panel, view, 960, 380);
    if (ooo_click_end(&left, panel, view, 960, 380) != RESUME) return 1;
    ooo_mode(&input, OOO_STORY);
    puts("story -> pause -> resume");

    /* Later, a loadout review opens. Press on OK, then advance the
       dialog with the keyboard before releasing the mouse over Yes. */
    ooo_mode(&input, OOO_MENU);
    panel = (OooPanel){review_buttons, 2, 2};
    ooo_click_begin(&left, panel, view, 980, 752);
    if (left.id != REVIEW) return 1;
    panel = (OooPanel){confirm_buttons, 2, 3};
    if (ooo_click_end(&left, panel, view, 844, 752)) return 1;
    puts("stale release ignored");

    /* Only a new click on Yes produces a removal request. */
    ooo_click_begin(&left, panel, view, 844, 752);
    if (ooo_click_end(&left, panel, view, 844, 752) != REMOVE) return 1;
    puts("fresh click -> removal requested");
    return 0;
}
