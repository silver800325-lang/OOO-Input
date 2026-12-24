# OOO-Input

[中文说明](#中文说明) · [API](include/ooo_input.h) · [Runnable example](examples/replay.c) · [MIT](LICENSE)

A small C99 library that turns keyboard and mouse events into snapshots for a fixed-tick game loop. For example, a player can tap a button in 12 ms while a game polls every 33 ms. Reading only the final button state loses that tap. OOO-Input reports both edges on the next tick.

This standalone implementation grew out of keyboard and mouse work for *Out of Order*. It includes no game files, game-specific hooks, reverse-engineered code or assets. The host supplies events, selects the context and applies the actions. No window, driver or game installation is required to run the example.

## Try it

Compile directly with a C99 compiler from the repository root.

```sh
cc -std=c99 -Iinclude src/ooo_input.c examples/replay.c -o replay
./replay
cc -std=c99 -Iinclude src/ooo_input.c tests/test_input.c -o input_tests
./input_tests
```

Or use CMake 3.16+ and CTest.

```sh
cmake -S . -B build
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
```

The replay starts in slot 1. Two downward detents arrive together, a cast starts and ends between ticks, then an upward detent selects the previous slot.

```text
tick 0 | slot 2 | run 1 | cast 0
tick 1 | slot 2 | run 1 | cast 1
tick 2 | slot 3 | run 1 | cast 0
tick 3 | slot 3 | run 0 | cast 0
tick 4 | slot 2 | run 0 | cast 0
```

## Pointer coordinates

When a menu is drawn on a fixed canvas, map the mouse before hit testing.
[ooo_pointer](include/ooo_viewport.h) handles centered letterboxing (`OOO_FIT`),
center cropping (`OOO_FILL`) and independent axis scaling (`OOO_STRETCH`).
Use client coordinates and window dimensions in the same units, including on high-DPI displays.

```c
#include "ooo_viewport.h"
/* Inside the event handler */
OooViewport view = {2560, 1600, 960, 544, OOO_FIT};
int x, y;
if (ooo_pointer(view, 1280, 800, &x, &y)) {
    /* Test UI widgets at (480, 272). A click in a black bar returns 0. */
}
```

## Draw and click the same buttons

Define each button once in UI coordinates. Use `ooo_canvas` for the full
canvas placement and `ooo_project_target` for the visible part of a button
in window coordinates. Keep fractional values until drawing. A fully
cropped target returns zero and leaves the output unchanged.

```c
#include "ooo_click.h"
OooViewport view = {2560, 1600, 960, 544, OOO_FIT};
OooTarget button = {420, 300, 540, 340, 1};
OooPanel panel = {&button, 1, 1};
OooRect rect;
if (ooo_project_target(view, button, &rect)) {
    /* Draw inside rect. Test the original panel with client coordinates. */
    uint32_t id = ooo_hit(panel, view, 1280, 928); /* 1 */
}
```

Run the [contextual command example](examples/commands.c) with the CMake
target `ooo_commands`. It uses the active panel for both shortcuts and
clicks. In the editor, Q makes a loadout the default and Delete requests
a review. On the versus screen, Q opens details and Delete does nothing.
The host decides which commands belong on each panel. Clipping only
affects geometry, so remove unavailable commands from the active list.

## Clicks across dialog transitions

If a keyboard shortcut advances a dialog while the mouse is down, releasing
over the new confirmation button must do nothing. [ooo_click](include/ooo_click.h)
matches both the widget ID and the panel revision on press and release.

```c
/* Keep one click state per pointer button across events. */
OooClick left = {0};
OooTarget buttons[] = {{20, 20, 90, 50, 1}, {100, 20, 170, 50, 2}};
OooPanel panel = {buttons, 2, 1};
OooViewport view = {960, 544, 960, 544, OOO_FIT};
ooo_click_begin(&left, panel, view, 40, 30);
++panel.revision;  /* the selected loadout changed */
uint32_t action = ooo_click_end(&left, panel, view, 40, 30); /* 0 */
```

Keep the revision stable across redraws. Increment it whenever the dialog
or the item being edited changes, even if the buttons stay in place.
On focus or capture loss, call `ooo_click_cancel` for each button.
Pass the current viewport at each edge. Use `ooo_hit` for hover feedback.

Run the [pause and two-step removal example](examples/dialogs.c) with
the CMake target `ooo_dialogs`, or compile it directly.

```sh
cc -std=c99 -Iinclude src/ooo_input.c src/ooo_viewport.c src/ooo_click.c examples/dialogs.c -o dialogs
./dialogs
```

The example uses synthetic input and emits action IDs. The host handles
rendering, saving and removal.

## Companion tools

The [localization tools](tools/README.md) check translated event files, break
CJK lines at pauses and place fixed-size glyphs in an atlas. They use the
Python standard library and are optional. The C library has no Python dependency.

## Field test · four-player story battle

[Replay the measured sequence](examples/story_battle.c) with the `ooo_story_battle` target. This test grew out of a missing skill panel report in *The Irregular at Magic High School: Out of Order*. In an isolated local build, a diagnostic script injected wheel events during a story battle with Tatsuya and Miyuki. We recorded the direction output in simulation ticks. No physical mouse timing was measured.

| Relative tick | Scripted input | Observed active ticks | Selected row |
| ---: | --- | --- | ---: |
| 110 | Down | 110–111 | 2 |
| 175 | Down | 175–176 | 3 |
| 245 | Up | 245–246 | 2 |
| 300 | Up | 300–301 | 1 |

The local build has its own input implementation. OOO-Input emits a single step. The example holds each step for two ticks to compare with the local build, then checks every tick through 305, including the quiet intervals. This trace covers isolated detents only. It cannot establish timing for rapid scrolling or explain the intermittent missing panel.

The local test used [Project Nativ SP](https://github.com/Luufen/nativ-SP) v0.1.5-lf17. The public replay only needs this repository and a C compiler. It contains no third-party runtime, game binaries, saves or raw logs.

## Connect an event loop

Compile [src/ooo_input.c](src/ooo_input.c) with your application and add `include` to its include path. Keep one `OooInput` per player. Send events and poll from one thread.

```c
OooInput input;
ooo_init(&input, OOO_BATTLE);       /* initially focused and captured */
ooo_button(&input, 5, 1u << 2, 1);  /* source 5 presses action bit 2 */
ooo_button(&input, 5, 0, 0);        /* key up uses the recorded binding */
ooo_wheel(&input, -1.0);           /* one detent down */
OooFrame f = ooo_tick(&input, 0);  /* pressed = released = 4, held = 0, slot = +1 */
```

| Input | Contract |
| --- | --- |
| Buttons | Map physical inputs to distinct IDs 0–63 and actions to bits 0–31. Two inputs may hold the same action. Only releasing the last one clears it. Filter OS auto-repeat. |
| Polling | Call `ooo_tick` once per simulation tick. Use `held` for continuous actions and `pressed` or `released` for edges. Multiple taps of the same action within one tick coalesce. |
| Wheel | Normalize vertical movement to detents, positive up. In battle, up yields −1 and down yields +1. Fractional events accumulate. Reversing drops stale steps. At most four whole steps wait, with one neutral tick between wheel steps. The host handles wrapping and empty slots. |
| Keyboard selection | Pass −1 or +1 on a selection edge and 0 otherwise. This overrides the wheel queue, even when the pointer is free. |
| Focus and mode | Call `ooo_focus` on focus changes and `ooo_mode` for menu, story, battle or pause. Losing focus or changing modes discards all buffered and held input without synthetic releases. Re-send held state if your game should resume it. |
| Pointer capture | `ooo_capture(&input, 0)` clears and disables wheel selection. The host routes mouse button events and releases active mouse bindings on capture loss. Keyboard actions remain available. |

## 中文说明

OOO-Input 把键鼠事件整理成每个游戏逻辑帧可以读取的状态。即使玩家在两帧之间完成一次短按，下一帧仍能读到按下和松开。它独立实现了《Out of Order》键鼠适配中用到的部分思路，不含游戏本体、贴图、逆向代码或存档。

按上方命令编译即可运行示例和测试。Windows 下可用 CMake 构建，随后在构建目录运行 CTest。示例从第 1 槽开始，向下滚两格再向上滚一格，最终停在第 2 槽。第 1 帧的 `cast 1` 表示成功捕捉到短按。

- 游戏负责传入物理按键编号、动作掩码和当前场景。每个逻辑帧调用一次 `ooo_tick`，按住看 `held`，单次触发看 `pressed`。
- 战斗中上滚选上一槽，下滚选下一槽。键盘选槽优先，具体槽位数量和跳空规则由游戏决定。
- 失焦或切换场景会清空输入状态。释放鼠标捕获只会清空滚轮，鼠标按键的松开事件由接入方处理。

### 鼠标坐标与界面汉化

菜单点击前可调用 `ooo_pointer`，把窗口内的鼠标位置映射到界面坐标。等比显示时点击黑边会返回 0。项目还提供[译稿校验、中文断行与字形排列工具](tools/README.md)，可以独立运行。

### 按钮绘制与快捷键

按钮只需定义一次。用 `ooo_canvas` 获取画布位置，用 `ooo_project_target` 获取按钮在窗口内的可见范围。完全被裁掉时函数返回 0，输出保持原值。点击时仍把原始按钮列表和窗口坐标交给 `ooo_hit`。

[场景切换示例](examples/commands.c)让鼠标和快捷键共用当前页面的按钮列表。自定义页按 Q 设为默认，按 Delete 请求删除确认。切到对战页后，Q 改为查看资料，Delete 和原删除按钮的位置都失效。裁切只改变显示范围，禁用某项操作时要从当前列表中移除它。

### 剧情暂停与 CAD 删除确认

[弹窗示例](examples/dialogs.c)演示了两个场景。剧情中轻按 Esc 打开暂停菜单，点击继续后恢复剧情。删除自建 CAD 时，如果鼠标还没松开就用键盘切到了下一层确认框，松开鼠标不会触发删除。

每个鼠标键各用一个清零的 `OooClick`。按下时调用 `ooo_click_begin`，松开时调用 `ooo_click_end`。换弹窗或切换选中的 CAD 时递增 `panel.revision`，普通重绘时保持不变。窗口失焦或丢失鼠标捕获时调用 `ooo_click_cancel`。示例只返回操作编号，不读写游戏存档。

### 四人剧情战实测回放

在达也与深雪搭档的四人剧情战中，测试脚本向本地游戏注入两次下滚和两次上滚，槽位依次经过 1 → 2 → 3 → 2 → 1。运行 `ooo_story_battle` 可在没有游戏的情况下重放这四次输入，逐帧对照当时记录的方向信号。游戏内的实现会连续两帧输出方向，开源库每次输出一个切换指令，示例负责把它延长至两帧。测试没有复现偶发的技能栏空白，也没有测量鼠标硬件延迟。

## Reporting issues

Please share a minimal sequence of API calls, the expected and actual frames, and the compiler used. Synthetic inputs are enough. Keep private logs, game assets and save files out of reports.
