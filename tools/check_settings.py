#!/usr/bin/env python3
"""Cross-checks the Geode mod.json settings against src/geode/Settings.cpp.

Checks, for every setting declared in Settings.cpp:
  * the key exists in mod.json with the same type
  * the display name is "<Category>: <Label>"
  * the description is identical
  * the default value matches
  * sliders have the same min / max in mod.json
  * choices have the same option list (order included) in mod.json
Also reports keys that exist in mod.json but not in Settings.cpp and vice versa.

Exit code 0 when everything matches, 1 otherwise.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SETTINGS_CPP = ROOT / "src" / "geode" / "Settings.cpp"
MOD_JSON = ROOT / "mod.json"

CATEGORY_VARS = {"G": "General", "A": "Appearance", "AN": "Animations", "GP": "Gameplay", "OV": "Overlay",
                 "ST": "Statistics", "NO": "Notifications", "PF": "Performance", "AD": "Advanced"}


def unescape_cpp(text: str) -> str:
    return text.replace('\\"', '"').replace("\\\\", "\\")


def parse_cpp():
    src = SETTINGS_CPP.read_text(encoding="utf-8")
    # strip // comments
    src = re.sub(r"//[^\n]*", "", src)
    defs = []
    pattern = re.compile(r'\b(t|sl|ch)\(\s*"([a-z0-9-]+)"\s*,\s*(\w+)\s*,\s*"((?:[^"\\]|\\.)*)"\s*,\s*"((?:[^"\\]|\\.)*)"\s*,(.*?)\);', re.S)
    for m in pattern.finditer(src):
        kind, key, cat, label, desc, rest = m.groups()
        if cat not in CATEGORY_VARS:
            raise SystemExit(f"unknown category variable {cat} for {key}")
        entry = {"key": key, "kind": kind, "category": CATEGORY_VARS[cat], "label": unescape_cpp(label),
                 "desc": unescape_cpp(desc)}
        if kind == "t":
            rest = rest.strip()
            entry["default"] = rest == "true"
        elif kind == "sl":
            nums = [int(x.strip()) for x in rest.split(",")]
            if len(nums) != 4:
                raise SystemExit(f"slider {key}: expected default,min,max,step")
            entry["default"], entry["min"], entry["max"], entry["step"] = nums
        elif kind == "ch":
            # "default", {"a", "b"}
            m2 = re.match(r'\s*"([^"]+)"\s*,\s*\{(.*)\}\s*$', rest, re.S)
            if not m2:
                raise SystemExit(f"choice {key}: could not parse default/options")
            entry["default"] = m2.group(1)
            entry["options"] = re.findall(r'"([^"]+)"', m2.group(2))
        defs.append(entry)
    return defs


def main() -> int:
    defs = parse_cpp()
    mod = json.loads(MOD_JSON.read_text(encoding="utf-8"))
    settings = mod.get("settings", {})
    errors = []
    seen = set()

    if not defs:
        print("No settings parsed from Settings.cpp")
        return 1

    for d in defs:
        key = d["key"]
        seen.add(key)
        s = settings.get(key)
        if s is None:
            errors.append(f"{key}: missing from mod.json")
            continue
        expected_type = {"t": "bool", "sl": "int", "ch": "string"}[d["kind"]]
        if s.get("type") != expected_type:
            errors.append(f"{key}: type {s.get('type')!r} != {expected_type!r}")
        full_name = f"{d['category']}: {d['label']}"
        if s.get("name") != full_name:
            errors.append(f"{key}: name {s.get('name')!r} != {full_name!r}")
        if s.get("description") != d["desc"]:
            errors.append(f"{key}: description differs")
        if s.get("default") != d["default"]:
            errors.append(f"{key}: default {s.get('default')!r} != {d['default']!r}")
        if d["kind"] == "sl":
            if s.get("min") != d["min"] or s.get("max") != d["max"]:
                errors.append(f"{key}: range ({s.get('min')}, {s.get('max')}) != ({d['min']}, {d['max']})")
            if not (d["min"] <= d["default"] <= d["max"]):
                errors.append(f"{key}: default outside range")
            if d["step"] <= 0 or (d["max"] - d["min"]) % d["step"] != 0:
                errors.append(f"{key}: step {d['step']} does not divide the range")
        if d["kind"] == "ch":
            if s.get("one-of") != d["options"]:
                errors.append(f"{key}: one-of {s.get('one-of')!r} != {d['options']!r}")
            if d["default"] not in d["options"]:
                errors.append(f"{key}: default {d['default']!r} not in options")

    for key in settings:
        if key not in seen:
            errors.append(f"{key}: in mod.json but not in Settings.cpp")

    categories = {}
    for d in defs:
        categories.setdefault(d["category"], 0)
        categories[d["category"]] += 1

    if errors:
        print(f"FAIL: {len(errors)} problem(s)")
        for e in errors:
            print("  - " + e)
        return 1
    print(f"PASS: {len(defs)} settings match between Settings.cpp and mod.json")
    print("Categories: " + ", ".join(f"{k} ({v})" for k, v in categories.items()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
