#!/usr/bin/env python3
"""
Static Unreal Engine 5 C++ Project Auditor for Shattered Halls.
Validates .uproject, .Target.cs, .Build.cs, Config/*.ini, .generated.h ordering,
CoreLogic isolation, header include paths, JSON data cross-references, and raw assets.
"""

import json
import os
import re
import sys
import wave
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC_ROOT = os.path.join(ROOT, "Source", "ShatteredHalls")
ERRORS = []


def err(msg):
    ERRORS.append(msg)
    print(f"[FAIL] {msg}")


def ok(msg):
    print(f"[ OK ] {msg}")


def check_uproject_and_build():
    uproj_path = os.path.join(ROOT, "ShatteredHalls.uproject")
    try:
        with open(uproj_path, "r") as f:
            data = json.load(f)
        assert data["FileVersion"] == 3
        assert any(m["Name"] == "ShatteredHalls" for m in data["Modules"])
        ok("ShatteredHalls.uproject is valid JSON with runtime module")
    except Exception as e:
        err(f"ShatteredHalls.uproject invalid: {e}")

    for rel in [
        "Source/ShatteredHalls.Target.cs",
        "Source/ShatteredHallsEditor.Target.cs",
        "Source/ShatteredHalls/ShatteredHalls.Build.cs",
    ]:
        p = os.path.join(ROOT, rel)
        if not os.path.isfile(p):
            err(f"Missing {rel}")
            continue
        text = open(p).read()
        if "Target.cs" in rel:
            if "BuildSettingsVersion.V5" not in text or "CppStandardVersion.Cpp20" not in text:
                err(f"{rel} should use BuildSettingsVersion.V5 and CppStandardVersion.Cpp20")
            else:
                ok(f"{rel} uses UE5 V5 + C++20 settings")
        else:
            for dep in ("EnhancedInput", "AIModule", "NavigationSystem", "Slate", "SlateCore", "AudioMixer"):
                if f'"{dep}"' not in text:
                    err(f"Build.cs missing dependency: {dep}")
            ok(f"{rel} declares all required UE5 modules")

    for ini in ("DefaultEngine.ini", "DefaultGame.ini", "DefaultInput.ini", "DefaultScalability.ini"):
        p = os.path.join(ROOT, "Config", ini)
        if not os.path.isfile(p) or os.path.getsize(p) < 20:
            err(f"Missing or empty Config/{ini}")
        else:
            ok(f"Config/{ini} present ({os.path.getsize(p)} bytes)")


def check_cpp_headers_and_includes():
    uht_regex = re.compile(r"\b(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(")
    inc_regex = re.compile(r'^\s*#include\s+"([^"]+)"', re.MULTILINE)
    all_files = []
    for base, _, files in os.walk(SRC_ROOT):
        for fn in files:
            if fn.endswith((".h", ".cpp")):
                all_files.append(os.path.join(base, fn))

    checked_uht = 0
    checked_includes = 0
    for path in sorted(all_files):
        rel = os.path.relpath(path, SRC_ROOT)
        text = open(path, "r").read()
        includes = inc_regex.findall(text)

        # CoreLogic isolation rule
        if rel.startswith("CoreLogic" + os.sep):
            for inc in includes:
                if "CoreMinimal.h" in inc or inc.endswith(".generated.h"):
                    err(f"UE dependency leak in pure CoreLogic file {rel}: #include \"{inc}\"")

        # Project-relative include resolution
        for inc in includes:
            if "/" in inc and inc.split("/")[0] in ("CoreLogic", "Core", "Player", "World", "AI", "Audio", "UI"):
                target = os.path.join(SRC_ROOT, inc)
                if not os.path.isfile(target):
                    err(f"Unresolved project include in {rel}: #include \"{inc}\"")
                checked_includes += 1

        # UHT .generated.h ordering check
        if path.endswith(".h") and uht_regex.search(text):
            stem = os.path.splitext(os.path.basename(path))[0]
            expected = f"{stem}.generated.h"
            if not includes or includes[-1] != expected:
                err(f"{rel}: UHT header must end its #include list with \"{expected}\" (got: {includes[-1] if includes else 'none'})")
            if "GENERATED_BODY()" not in text:
                if "UENUM(" not in text:
                    err(f"{rel}: UHT header missing GENERATED_BODY()")
            checked_uht += 1

    ok(f"Verified {checked_uht} UHT headers (.generated.h strictly last) and {checked_includes} internal #includes")


def check_data_json():
    data_dir = os.path.join(ROOT, "Content", "Data")
    item_ids = set()
    try:
        items_data = json.load(open(os.path.join(data_dir, "items.json")))
        for it in items_data["items"]:
            assert it["id"] not in item_ids, f"Duplicate item id: {it['id']}"
            item_ids.add(it["id"])
        ok(f"items.json valid ({len(item_ids)} unique items)")
    except Exception as e:
        err(f"items.json invalid: {e}")

    try:
        recipes_data = json.load(open(os.path.join(data_dir, "recipes.json")))
        recipes = recipes_data["recipes"]
        assert len(recipes) >= 10, f"Need >=10 recipes, got {len(recipes)}"
        for r in recipes:
            if r["output_item"] not in item_ids:
                err(f"Recipe {r['id']} references unknown output_item {r['output_item']}")
            for ing in r["ingredients"]:
                if ing["item_id"] not in item_ids:
                    err(f"Recipe {r['id']} references unknown ingredient {ing['item_id']}")
        ok(f"recipes.json valid ({len(recipes)} recipes, all item IDs resolved)")
    except Exception as e:
        err(f"recipes.json invalid: {e}")

    for fn, key, min_count in [("documents.json", "documents", 3), ("enemies.json", "enemies", 2), ("biomes.json", "biomes", 6)]:
        try:
            d = json.load(open(os.path.join(data_dir, fn)))
            count = len(d[key])
            assert count >= min_count, f"{fn} has {count} < {min_count}"
            ok(f"{fn} valid ({count} entries)")
        except Exception as e:
            err(f"{fn} invalid: {e}")


def check_raw_assets():
    tex_dir = os.path.join(ROOT, "Content", "Textures", "Raw")
    aud_dir = os.path.join(ROOT, "Content", "Audio", "Raw")
    pngs = [f for f in os.listdir(tex_dir) if f.endswith(".png")] if os.path.isdir(tex_dir) else []
    wavs = [f for f in os.listdir(aud_dir) if f.endswith(".wav")] if os.path.isdir(aud_dir) else []
    if len(pngs) < 7:
        err(f"Expected >=7 PNG textures, found {len(pngs)}")
    for fn in pngs:
        im = Image.open(os.path.join(tex_dir, fn))
        if im.size != (512, 512):
            err(f"Texture {fn} has unexpected size {im.size}")
    ok(f"Validated {len(pngs)} procedural 512x512 Victorian PBR PNG textures")

    if len(wavs) < 10:
        err(f"Expected >=10 WAV files, found {len(wavs)}")
    for fn in wavs:
        with wave.open(os.path.join(aud_dir, fn), "r") as wf:
            if wf.getnchannels() != 1 or wf.getsampwidth() != 2 or wf.getframerate() != 22050 or wf.getnframes() == 0:
                err(f"WAV {fn} invalid format")
    ok(f"Validated {len(wavs)} procedural 22050Hz 16-bit mono WAV audio assets")


def main():
    check_uproject_and_build()
    check_cpp_headers_and_includes()
    check_data_json()
    check_raw_assets()
    if ERRORS:
        print(f"\nAUDIT FAILED with {len(ERRORS)} error(s).")
        sys.exit(1)
    print("\nALL CHECKS PASSED")


if __name__ == "__main__":
    main()
