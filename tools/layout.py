# SPDX-License-Identifier: MIT
"""CJK line breaking and fixed-size font atlas packing. Standard library only."""
from functools import lru_cache
import math
import re

OPEN = "（([「『【《〈“‘"
CLOSE = "，。！？、；：）)]」』】》〉”’…～〜,.!?;:"


def pause_cost(char):
    if char in "。！？!?":
        return 0
    if char in "，、；：,;:":
        return 0.6
    if char in "…～〜":
        return 0.7
    if char in "）】」』”":
        return 1.5
    return 15


def wrap(text, advance, max_width=528, max_lines=3, terms=(), separator="\r\n"):
    """Reflow one translated cue using a per-character advance function."""
    if not math.isfinite(max_width) or max_width <= 0 or max_lines < 1:
        raise ValueError("Invalid line budget")
    text = re.sub(r"(?:\r\n|\r|\n)[ \t\u3000]*", "", text)
    if not text:
        return ""
    blocked = set()
    for term in terms:
        if term:
            # Overlapping dictionary entries must protect every occurrence.
            start = text.find(term)
            while start >= 0:
                blocked.update(range(start + 1, start + len(term)))
                start = text.find(term, start + 1)
    widths = [0.0]
    for char in text:
        value = advance(char)
        if not math.isfinite(value) or value < 0:
            raise ValueError("Invalid glyph advance")
        widths.append(widths[-1] + value)
    end = len(text)

    @lru_cache(None)
    def solve(i, lines):
        if i == end:
            return 0.0, ()
        if lines == 0:
            return math.inf, ()
        best = math.inf, ()
        for j in range(i + 1, end + 1):
            width = widths[j] - widths[i]
            if width > max_width + 0.01:
                break
            if j == end:
                return 1.0, (end,)
            if j in blocked or text[j] in CLOSE or text[j - 1] in OPEN:
                continue
            tail, cuts = solve(j, lines - 1)
            cost = 1 + pause_cost(text[j - 1]) + 1.8 * (1 - width / max_width) ** 2
            if cost + tail < best[0]:
                best = cost + tail, (j,) + cuts
        return best

    _, cuts = solve(0, max_lines)
    if not cuts:
        raise ValueError("Cannot fit cue without splitting a term or changing text")
    return separator.join(text[i:j] for i, j in zip((0,) + cuts, cuts))


def pack(glyphs, width, height):
    """Map each string ID to (x, y), preserving one pixel at right and bottom.

    glyphs maps IDs to (bitmap width, bitmap height). No bitmap data is needed.
    """
    if not all(type(v) is int and v > 0 for v in (width, height)):
        raise ValueError("Invalid atlas dimensions")
    items = []
    for key, (w, h) in glyphs.items():
        if not all(type(v) is int and v > 0 for v in (w, h)):
            raise ValueError("Invalid glyph dimensions")
        if w >= width or h >= height:
            raise ValueError("Glyph plus padding exceeds atlas")
        items.append((key, w + 1, h + 1))
    items.sort(key=lambda item: (-item[2], -item[1], item[0]))

    def trial(prefer_less_waste):
        # (start, end, top) partitions the atlas into flat skyline segments.
        skyline = [(0, width, 0)]
        positions = {}
        for key, w, h in items:
            candidates = {0, width - w}
            for a, _, _ in skyline:
                if a + w <= width:
                    candidates.add(a)
                if a >= w:
                    candidates.add(a - w)
            best = None
            for x in candidates:
                spans = [(min(b, x + w) - max(a, x), top)
                         for a, b, top in skyline if a < x + w and b > x]
                y = max(top for _, top in spans)
                waste = sum(span * (y - top) for span, top in spans) if prefer_less_waste else 0
                score = (y, waste, x)
                if best is None or score < best:
                    best = score
            y, _, x = best
            if y + h > height:
                return None
            positions[key] = (x, y)
            pieces = [(a, min(b, x), z) for a, b, z in skyline if a < x]
            pieces.append((x, x + w, y + h))
            pieces.extend((max(a, x + w), b, z) for a, b, z in skyline if b > x + w)
            skyline = []
            for a, b, z in pieces:
                if skyline and skyline[-1][2] == z:
                    skyline[-1] = (skyline[-1][0], b, z)
                else:
                    skyline.append((a, b, z))
        return max(z for _, _, z in skyline), positions

    trials = [t for t in (trial(False), trial(True)) if t is not None]
    if not trials:
        raise ValueError("Neither skyline pass could fit all glyphs")
    return min(trials, key=lambda t: t[0])[1]
