# SPDX-License-Identifier: MIT
"""Read-only validation of a translated event directory. No text in reports."""
import argparse
from collections import Counter
import json
from pathlib import Path

HEADERS = ("schema_version", "event_id", "event_title", "block_count")
REQUIRED = ("id", "text_jp", "speaker_jp")
LOCKED = REQUIRED + (
    "local_id", "voice_id", "source_sha256", "used_in_blocks",
    "duplicate_group", "source_encoding_issue",
)


def load_event(path):
    doc = json.loads(path.read_text(encoding="utf-8-sig"))
    if not isinstance(doc, dict) or not isinstance(doc.get("rows"), list):
        raise ValueError("Expected an object containing rows")
    for row in doc["rows"]:
        if (not isinstance(row, dict) or not isinstance(row.get("id"), str)
                or not row["id"].strip()):
            raise ValueError("Each row needs a non-empty string ID")
    return doc


def filled(value):
    return isinstance(value, str) and bool(value.strip())


def audit(source, translated):
    """Report counts and positions. File names and dialogue stay private."""
    baseline = {p.name: p for p in source.glob("*.json") if p.is_file()}
    returned = {p.name: p for p in translated.glob("*.json") if p.is_file()}
    errors = Counter()
    examples = []
    seen = set()
    total = reviewed = 0

    def fail(reason, event=0, row=0):
        errors[reason] += 1
        if len(examples) < 20:
            examples.append(dict(event=event, row=row, issue=reason))

    if not baseline:
        fail("empty_baseline")
    for _ in returned.keys() - baseline.keys():
        fail("unexpected_file")
    for event, name in enumerate(sorted(baseline), 1):
        try:
            src = load_event(baseline[name])
        except (OSError, ValueError):
            fail("invalid_baseline", event)
            continue
        total += len(src["rows"])
        if not src["rows"]:
            fail("empty_event", event)
        if name not in returned:
            fail("missing_file", event)
            continue
        try:
            dst = load_event(returned[name])
        except (OSError, ValueError):
            fail("invalid_return", event)
            continue
        for key in HEADERS:
            if key not in src or src[key] != dst.get(key) or key not in dst:
                fail("header." + key, event)
        ids = [r["id"] for r in src["rows"]]
        if len(set(ids)) != len(ids) or not seen.isdisjoint(ids):
            fail("duplicate_source_id", event)
        seen.update(ids)
        actual = {r["id"]: r for r in dst["rows"]}
        if len(actual) != len(dst["rows"]):
            fail("duplicate_return_id", event)
        if ids != [r["id"] for r in dst["rows"]]:
            fail("row_order_or_set_changed", event)
        for index, before in enumerate(src["rows"], 1):
            after = actual.get(before["id"])
            if after is None:
                fail("missing_row", event, index)
                continue
            for key in LOCKED:
                if ((key in before) != (key in after)
                        or before.get(key) != after.get(key)):
                    fail("changed." + key, event, index)
            if not all(isinstance(before.get(k), str) for k in REQUIRED):
                fail("invalid_source_fields", event, index)
            if not isinstance(after.get("text_cn"), str) or (
                    filled(before.get("text_jp")) and not filled(after["text_cn"])):
                fail("translation_missing", event, index)
            if filled(before.get("speaker_jp")) and not filled(after.get("speaker_cn")):
                fail("speaker_missing", event, index)
            if before.get("source_encoding_issue") and not filled(after.get("review_note")):
                fail("review_note_missing", event, index)
            if after.get("translation_status") == "reviewed":
                reviewed += 1
            else:
                fail("not_reviewed", event, index)
    return dict(ok=not errors, events=len(baseline), rows=total, reviewed=reviewed,
                issues=dict(errors), examples=examples)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("translated", type=Path)
    args = parser.parse_args()
    if not args.source.is_dir() or not args.translated.is_dir():
        parser.error("Both arguments must be directories")
    if args.source.samefile(args.translated):
        parser.error("Use a separate baseline and translation directory")
    report = audit(args.source, args.translated)
    print(json.dumps(report, indent=2))
    raise SystemExit(0 if report["ok"] else 1)
