/* SPDX-License-Identifier: MIT */
#include "ooo_click.h"
#include <stdio.h>

enum { RENAME = 1, SET_DEFAULT, REVIEW_DELETE, DETAILS };
enum { KEY_DELETE = 127 };

/* The host builds one list for drawing, picking and shortcut lookup. */
static const OooTarget editor[] = {
    {280, 300, 400, 340, RENAME},
    {420, 300, 540, 340, SET_DEFAULT},
    {560, 300, 680, 340, REVIEW_DELETE}
};
static const OooTarget versus[] = {{420, 300, 540, 340, DETAILS}};
static const struct { int key; const char *label; } commands[] = {
    {0, ""}, {'Z', "Rename"}, {'Q', "Set default"},
    {KEY_DELETE, "Review deletion"}, {'Q', "Details"}
};

static uint32_t shortcut(OooPanel panel, int key)
{
    for (size_t i = 0; i < panel.count; ++i) {
        uint32_t id = panel.targets[i].id;
        if (commands[id].key == key) return id;
    }
    return 0;
}

int main(void)
{
    OooViewport view = {2560, 1600, 960, 544, OOO_FIT};
    OooPanel panel = {editor, 3, 1};
    OooClick left = {0};
    for (size_t i = 0; i < panel.count; ++i) {
        OooTarget target = panel.targets[i];
        OooRect r;
        if (!ooo_project_target(view, target, &r)) return 1;
        printf("%s at %.1f, %.1f\n", commands[target.id].label, r.left, r.top);
        double x = r.left + r.width / 2, y = r.top + r.height / 2;
        ooo_click_begin(&left, panel, view, x, y);
        if (ooo_click_end(&left, panel, view, x, y) != target.id ||
            shortcut(panel, commands[target.id].key) != target.id) return 1;
    }

    /* Switch panels with a press still held over the middle button. */
    ooo_click_begin(&left, panel, view, 1280, 928);
    if (left.id != SET_DEFAULT) return 1;
    panel = (OooPanel){versus, 1, panel.revision + 1};
    if (ooo_click_end(&left, panel, view, 1280, 928)) return 1;
    if (ooo_hit(panel, view, 1280, 928) != DETAILS ||
        shortcut(panel, 'Q') != DETAILS || shortcut(panel, KEY_DELETE) ||
        ooo_hit(panel, view, 1653, 928)) return 1;
    puts("Versus: Q opens details, deletion unavailable.");
    return 0;
}
