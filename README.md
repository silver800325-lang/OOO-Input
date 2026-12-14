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

## Reporting issues

Please share a minimal sequence of API calls, the expected and actual frames, and the compiler used. Synthetic inputs are enough. Keep private logs, game assets and save files out of reports.
