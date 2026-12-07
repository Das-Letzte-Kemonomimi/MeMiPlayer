#!/usr/bin/env python3
"""Single-source-of-truth changelog validator and release notes generator for MeMiPlayer."""

from __future__ import annotations

import json
import re
import sys
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHANGELOG_PATH = ROOT / "data" / "changelog.json"
SEMVER_RE = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+(-dev)?$")


def load_entries() -> list[dict]:
    if not CHANGELOG_PATH.exists():
        raise SystemExit(f"Missing {CHANGELOG_PATH}")
    with CHANGELOG_PATH.open("r", encoding="utf-8") as f:
        data = json.load(f)
    if not isinstance(data, list) or not data:
        raise SystemExit("changelog.json must be a non-empty JSON array")
    return data


def save_entries(entries: list[dict]) -> None:
    with CHANGELOG_PATH.open("w", encoding="utf-8") as f:
        json.dump(entries, f, indent=2, ensure_ascii=False)
        f.write("\n")


def validate() -> int:
    entries = load_entries()
    latest_count = 0
    dev_count = 0
    seen_versions: set[str] = set()

    for idx, entry in enumerate(entries):
        ver = entry.get("version", "")
        if not SEMVER_RE.match(ver):
            print(f"❌ Entry {idx}: invalid version '{ver}'", file=sys.stderr)
            return 1
        if ver in seen_versions:
            print(f"❌ Duplicate version '{ver}'", file=sys.stderr)
            return 1
        seen_versions.add(ver)

        if not entry.get("codename"):
            print(f"❌ Entry {ver}: missing codename", file=sys.stderr)
            return 1
        if not re.match(r"^\d{4}-\d{2}-\d{2}$", entry.get("date", "")):
            print(f"❌ Entry {ver}: invalid date '{entry.get('date')}'", file=sys.stderr)
            return 1
        if entry.get("isLatest"):
            latest_count += 1
        if entry.get("isDev"):
            dev_count += 1
            if idx != 0:
                print(f"❌ Entry {ver}: isDev entry must be at index 0", file=sys.stderr)
                return 1

        for section in ("added", "changed", "fixed"):
            items = entry.get(section, [])
            if not isinstance(items, list):
                print(f"❌ Entry {ver}: '{section}' must be a list", file=sys.stderr)
                return 1
            for item in items:
                if not isinstance(item, dict) or not item.get("en") or not item.get("pl"):
                    print(
                        f"❌ Entry {ver}: item in '{section}' must have non-empty 'en' and 'pl'",
                        file=sys.stderr,
                    )
                    return 1

    if latest_count != 1:
        print(f"❌ Expected exactly 1 isLatest=true entry, found {latest_count}", file=sys.stderr)
        return 1
    if dev_count > 1:
        print(f"❌ Expected at most 1 isDev=true entry, found {dev_count}", file=sys.stderr)
        return 1

    print(f"✅ Validated {len(entries)} changelog entry/entries.")
    return 0


def render_notes(entry: dict) -> str:
    lines: list[str] = []
    for section, title in (("added", "Added"), ("changed", "Changed"), ("fixed", "Fixed")):
        items = entry.get(section, [])
        if not items:
            continue
        lines.append(f"### {title}")
        for item in items:
            lines.append(f"- {item['en']}")
        lines.append("")
    return "\n".join(lines).strip()


def cmd_notes(version: str, field: str) -> int:
    entries = load_entries()
    match = next((e for e in entries if e.get("version") == version), None)
    if not match:
        print(f"❌ Version '{version}' not found in changelog.json", file=sys.stderr)
        return 1
    if field == "codename":
        print(match["codename"])
    elif field == "date":
        print(match["date"])
    elif field == "notes":
        print(render_notes(match))
    else:
        print(f"Unknown field: {field}", file=sys.stderr)
        return 2
    return 0


def cmd_dev_notes() -> int:
    entries = load_entries()
    dev_entry = next((e for e in entries if e.get("isDev")), entries[0])
    rendered = render_notes(dev_entry)
    if rendered:
        print(rendered)
    return 0


def cmd_promote(version: str, codename: str) -> int:
    if not re.match(r"^[0-9]+\.[0-9]+\.[0-9]+$", version):
        print("❌ Stable version must be X.Y.Z", file=sys.stderr)
        return 2
    entries = load_entries()
    for e in entries:
        e["isLatest"] = False

    if entries[0].get("isDev"):
        entries[0]["version"] = version
        entries[0]["codename"] = codename
        entries[0]["date"] = date.today().isoformat()
        entries[0]["isLatest"] = True
        entries[0].pop("isDev", None)
    else:
        entries.insert(
            0,
            {
                "version": version,
                "codename": codename,
                "date": date.today().isoformat(),
                "author": "Das Letzte Kemonomimi",
                "isLatest": True,
                "added": [],
                "changed": [],
                "fixed": [],
            },
        )
    save_entries(entries)
    return validate()


def cmd_start_dev(version: str) -> int:
    if not version.endswith("-dev") or not SEMVER_RE.match(version):
        print("❌ Dev version must be X.Y.Z-dev", file=sys.stderr)
        return 2
    entries = load_entries()
    if entries[0].get("isDev"):
        entries[0]["version"] = version
        entries[0]["date"] = date.today().isoformat()
    else:
        entries.insert(
            0,
            {
                "version": version,
                "codename": "Development Channel",
                "date": date.today().isoformat(),
                "author": "Das Letzte Kemonomimi",
                "isDev": True,
                "isLatest": False,
                "added": [],
                "changed": [],
                "fixed": [],
            },
        )
    save_entries(entries)
    return validate()


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("Usage: changelog.py <validate|notes|dev-notes|promote|start-dev> ...", file=sys.stderr)
        return 2

    cmd = argv[1]
    if cmd == "validate":
        return validate()
    if cmd == "notes" and len(argv) == 4:
        return cmd_notes(argv[2], argv[3])
    if cmd == "dev-notes":
        return cmd_dev_notes()
    if cmd == "promote" and len(argv) == 4:
        return cmd_promote(argv[2], argv[3])
    if cmd == "start-dev" and len(argv) == 3:
        return cmd_start_dev(argv[2])

    print("Invalid arguments", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
