# Localization tools · 汉化工具

These are portable adaptations of the translation handoff, UI layout and glyph
packing tools from the local project. Use Python 3.9+ from the repository root.
No game installation, fonts or third-party Python packages are required for tests.

```sh
python -m unittest discover -s tests -p "test_*.py"
```

## Check an event handoff · 校验译稿

```sh
python tools/check_translation.py original translated
```

Use two separate directories of UTF-8 JSON files with matching names. Each file
contains one event. This invented example shows the translated side. Keep the
same document in the baseline without the three translation fields
`speaker_cn`, `text_cn` and `translation_status`.

```json
{
  "schema_version": 1,
  "event_id": "demo",
  "event_title": "Demo",
  "block_count": 1,
  "rows": [
    {
      "id": "demo-001",
      "speaker_jp": "客",
      "text_jp": "こんにちは。",
      "voice_id": "001",
      "speaker_cn": "客人",
      "text_cn": "你好。",
      "translation_status": "reviewed"
    }
  ]
}
```

IDs must be globally unique. Metadata, original strings, voice references and
row order are checked against the baseline. A source encoding flag requires a
nonblank review note. The command reads both directories without changing them.
Exit codes are 0 for a clean report, 1 for data issues and 2 for CLI usage errors.

报告只列统计和前 20 处问题的位置。事件序号按基准目录中的文件名排序，事件和行号都从 1 开始，0 表示不适用。校验会检查原文字段、语音编号和复审状态，不验证音频能否播放，也无法判断翻译质量。

## Fit a dialogue box · 中文断行

```python
from tools.layout import wrap

# One unit per character for this illustration.
print(wrap("下雨了，去拿伞吧。", len, max_width=6, max_lines=2, terms=["拿伞"]))
# 下雨了，
# 去拿伞吧。
```

For real text, pass a per-character advance function such as
`widths.__getitem__` using measurements from the target font. Widths are
additive. Shaping and kerning across characters are outside this model.

一次传入一条译文。工具会合并已有软换行，优先在标点后断行，保护给定的人名与术语。遇到不能容纳的文本会抛出 `ValueError`，不会截断。原文和有意保留的硬换行应由调用方单独保存。

## Pack an atlas · 排列字形

```python
from tools.layout import pack

positions = pack({"A": (8, 12), "中": (12, 12)}, width=24, height=16)
print(positions)  # {'中': (0, 0), 'A': (13, 0)}
```

Pass a mapping from string IDs to positive integer bitmap dimensions. The two
skyline passes choose a compact arrangement without resizing or rotating.
Each rectangle reserves one pixel on its right and bottom. A failure means
neither heuristic found room, even if some other packing might work.

只需要提供字形宽高。返回的坐标是位图左上角，实际绘制由调用方负责。

## Local validation · 本地对照

- The original 77-event handoff passed the structural checks for 78,789 records.
- We compared the first 30 rows per event where available, using the original UI advance measurements and no protected terms. All 2,281 sampled results matched the local wrapper.
- For 254 nonempty glyphs on a 2048 × 2048 atlas, all coordinates matched the local packing tool.

These counts describe local checks. The public tests use original fixtures only.
Do not include private dialogue dumps, fonts, logs or save files in issues.
