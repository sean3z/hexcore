#!/usr/bin/env python3
"""Copy runtime data, licenses, and the example pack next to an exported game."""

from __future__ import annotations

import argparse
import os
import shutil
import zipfile
from pathlib import Path


LICENSE_FILES = [
    "LICENSE",
    "NOTICE",
    "CHANGELOG.md",
]

ADVENTURERS_ZIP = Path("kaykit") / "KayKit_Adventurers_2.0_EXTRA.zip"
DUNGEON_ZIP = Path("kaykit") / "KayKit_Dungeon_Pack_1.1_EXTRA.zip"
FOREST_ZIP = Path("kaykit") / "KayKit_Forest_Nature_Pack_1.0_EXTRA.zip"
WEAPONS_ZIP = Path("kaykit") / "KayKit_FantasyWeaponsBits_1.0_EXTRA.zip"
MYSTERY5_ZIP = Path("kaykit") / "KayKit_Mystery_Monthly_Series_5_1.1.zip"
MYSTERY6_ZIP = Path("kaykit") / "KayKit_Mystery_Monthly_Series_6_1.1.zip"
EXTRA_BODIES = ("Druid", "Engineer", "Barbarian_Large")
MODEL_SUFFIXES = {".glb", ".gltf", ".bin"}
TEXTURE_SUFFIXES = {".png"}
FOREST_EXTRA_STEMS = {
    "hill_2x2x2_color1",
    "hill_top_e_center_color1",
    "hill_cliff_b_side_color1",
    "tree_2_a_color3",
    "tree_5_a_color1",
    "bush_1_a_color4",
    "rock_4_a_color1",
}
WEAPON_EXTRA_STEMS = {
    "sword_f",
    "sword_g",
    "staff_c",
    "staff_d",
    "wand_b",
    "shield_d",
    "axe_d",
}
MYSTERY_CHARACTER_STEMS = {
    "lorekeeper",
    "orcbrute",
    "cleric",
    "monstrosity",
    "plantwarrior",
    "avianswordsman",
    "marksman",
    "farmer_a",
    "farmer_b",
    "blackknight",
    "vampire",
    "witch",
    "frostgolem",
    "tiefling",
}


def copy_tree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(
        src,
        dst,
        symlinks=False,
        ignore=shutil.ignore_patterns("*.import", "__pycache__"),
    )


def extras_dir_from_env() -> Path | None:
    raw = os.environ.get("HEXCORE_EXTRAS_DIR", "").strip()
    return Path(raw) if raw else None


def _zip_members(archive: zipfile.ZipFile) -> list[str]:
    return [name for name in archive.namelist() if not name.endswith("/")]


def _basename(name: str) -> str:
    return Path(name.replace("\\", "/")).name


def _extract_member(archive: zipfile.ZipFile, member: str, dest: Path) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    with archive.open(member) as src, dest.open("wb") as out:
        shutil.copyfileobj(src, out)


def _shipped_dungeon_stems(repo: Path) -> set[str]:
    stems: set[str] = set()
    dungeon = repo / "assets" / "kaykit" / "dungeon"
    if not dungeon.is_dir():
        return stems
    for path in dungeon.iterdir():
        name = path.name.lower()
        for suffix in (".gltf.glb", ".glb", ".gltf", ".bin", ".png"):
            if name.endswith(suffix):
                stems.add(name[: -len(suffix)])
                break
    return stems


def _wanted_adventurer(name: str) -> bool:
    base = _basename(name)
    lower = base.lower()
    suffix = Path(base).suffix.lower()
    if suffix in MODEL_SUFFIXES:
        stem = Path(base).stem.lower()
        if stem in {body.lower() for body in EXTRA_BODIES}:
            return True
        if "turret" in stem:
            return True
    if suffix in TEXTURE_SUFFIXES and "texture" in lower:
        return True
    return False


def _stem_key(name: str) -> str:
    stem = _basename(name).lower()
    for extra in (".gltf.glb", ".glb", ".gltf", ".bin", ".png"):
        if stem.endswith(extra):
            return stem[: -len(extra)]
    return stem


def _wanted_named_extra(name: str, stems: set[str], texture_token: str) -> bool:
    base = _basename(name)
    suffix = Path(base).suffix.lower()
    if suffix not in MODEL_SUFFIXES | TEXTURE_SUFFIXES:
        return False
    if suffix == ".png":
        return texture_token in base.lower()
    return _stem_key(base) in stems


def _wanted_dungeon(name: str, shipped: set[str]) -> bool:
    base = _basename(name)
    lower = base.lower()
    suffix = Path(base).suffix.lower()
    if suffix not in MODEL_SUFFIXES | TEXTURE_SUFFIXES:
        return False
    stem = lower
    for extra in (".gltf.glb", ".glb", ".gltf", ".bin", ".png"):
        if stem.endswith(extra):
            stem = stem[: -len(extra)]
            break
    if suffix == ".png":
        return True
    return stem not in shipped


def stage_extras(repo: Path, dest: Path, extras_dir: Path) -> None:
    extras_dir = extras_dir.expanduser().resolve()
    adventurers_zip = extras_dir / ADVENTURERS_ZIP
    dungeon_zip = extras_dir / DUNGEON_ZIP
    missing = [str(path) for path in (adventurers_zip, dungeon_zip) if not path.is_file()]
    if missing:
        raise SystemExit("extras folder is missing: " + ", ".join(missing))

    adventurers_dest = dest / "assets" / "kaykit" / "extras" / "adventurers"
    dungeon_dest = dest / "assets" / "kaykit" / "extras" / "dungeon"
    adventurers_dest.mkdir(parents=True, exist_ok=True)
    dungeon_dest.mkdir(parents=True, exist_ok=True)

    with zipfile.ZipFile(adventurers_zip) as archive:
        for member in _zip_members(archive):
            if _wanted_adventurer(member):
                _extract_member(archive, member, adventurers_dest / _basename(member))

    shipped = _shipped_dungeon_stems(repo)
    extracted_dungeon: list[Path] = []
    with zipfile.ZipFile(dungeon_zip) as archive:
        for member in _zip_members(archive):
            if _wanted_dungeon(member, shipped):
                target = dungeon_dest / _basename(member)
                _extract_member(archive, member, target)
                extracted_dungeon.append(target)

    _alias_dungeon_prop(extracted_dungeon, dungeon_dest, "stool", "stool.gltf")
    _alias_dungeon_prop(extracted_dungeon, dungeon_dest, "bar", "bar_straight_A.gltf")

    forest_zip = extras_dir / FOREST_ZIP
    weapons_zip = extras_dir / WEAPONS_ZIP
    if forest_zip.is_file():
        forest_dest = dest / "assets" / "kaykit" / "extras" / "forest"
        forest_dest.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(forest_zip) as archive:
            for member in _zip_members(archive):
                if _wanted_named_extra(member, FOREST_EXTRA_STEMS, "forest_texture"):
                    _extract_member(archive, member, forest_dest / _basename(member))
    if weapons_zip.is_file():
        weapons_dest = dest / "assets" / "kaykit" / "extras" / "weapons"
        weapons_dest.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(weapons_zip) as archive:
            for member in _zip_members(archive):
                if _wanted_named_extra(member, WEAPON_EXTRA_STEMS, "weapons_bits_texture"):
                    _extract_member(archive, member, weapons_dest / _basename(member))

    mystery_dest = dest / "assets" / "kaykit" / "extras" / "characters"
    for zip_path in (extras_dir / MYSTERY5_ZIP, extras_dir / MYSTERY6_ZIP):
        if not zip_path.is_file():
            continue
        mystery_dest.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(zip_path) as archive:
            for member in _zip_members(archive):
                base = _basename(member)
                if Path(base).suffix.lower() != ".glb":
                    continue
                if _stem_key(base) in MYSTERY_CHARACTER_STEMS:
                    _extract_member(archive, member, mystery_dest / base)


def _alias_dungeon_prop(files: list[Path], dest: Path, needle: str, alias: str) -> None:
    alias_path = dest / alias
    if alias_path.exists():
        return
    matches = [
        path
        for path in files
        if needle in path.name.lower() and path.suffix.lower() in {".gltf", ".glb"}
    ]
    if not matches:
        return
    source = sorted(matches, key=lambda path: path.name.lower())[0]
    shutil.copy2(source, alias_path)
    bin_src = source.with_suffix(".bin")
    if source.suffix.lower() == ".gltf" and bin_src.exists():
        shutil.copy2(bin_src, alias_path.with_suffix(".bin"))


def _pack_tool(repo: Path) -> Path | None:
    candidates = [
        repo / "build" / "hexcore-pack",
        repo / "build-linux" / "hexcore-pack",
        repo / "build" / "hexcore-pack.exe",
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def build_player_packs(repo: Path, dest: Path) -> None:
    tool = _pack_tool(repo)
    if tool is None:
        raise SystemExit("hexcore-pack is required to stage player packs")
    lint = tool.with_name("hexcore-lint")
    if not lint.is_file():
        lint = tool.with_name("hexcore-lint.exe")
    subprocess_build = __import__("subprocess")
    for source in (
        repo / "data" / "srd51",
        repo / "examples" / "briarwatch_manor",
        repo / "examples" / "goblin_den",
        repo / "examples" / "mothwick_vale",
    ):
        lint_env = os.environ.copy()
        asset_root = repo / "sample"
        if asset_root.is_dir() and not lint_env.get("HEXCORE_ASSET_ROOT"):
            lint_env["HEXCORE_ASSET_ROOT"] = str(asset_root)
        checked = subprocess_build.run([str(lint), str(source)], check=False, env=lint_env)
        if checked.returncode != 0:
            raise SystemExit(f"lint failed for {source}")
    packs = dest / "packs"
    packs.mkdir(parents=True, exist_ok=True)
    # The pack id comes from the source folder name, so stage into a folder named srd51.
    stage_root = dest / ".pack-stage"
    if stage_root.exists():
        shutil.rmtree(stage_root)
    stage_root.mkdir(parents=True)
    srd_stage = stage_root / "srd51"
    copy_tree(repo / "data" / "srd51", srd_stage)
    shutil.copy2(repo / "examples" / "rules.yaml", srd_stage / "rules.yaml")
    sources = {
        "srd51": srd_stage,
        "briarwatch_manor": repo / "examples" / "briarwatch_manor",
        "goblin_den": repo / "examples" / "goblin_den",
        "mothwick_vale": repo / "examples" / "mothwick_vale",
    }
    key = os.environ.get("HEXCORE_SIGNING_KEY", "").strip()
    for pack_id, source in sources.items():
        output = packs / f"{pack_id}.hxpak"
        env = os.environ.copy()
        env["HEXCORE_PACK_SKIP_LINT"] = "1"
        built = subprocess_build.run([str(tool), "build", str(source), "-o", str(output)], check=False, env=env)
        if built.returncode != 0:
            raise SystemExit(f"hexcore-pack build failed for {pack_id}")
        if key:
            signed = subprocess_build.run([str(tool), "sign", str(output), "--key", key], check=False)
            if signed.returncode != 0:
                raise SystemExit(f"hexcore-pack sign failed for {pack_id}")
        else:
            print(f"WARNING: {output.name} is unsigned; set HEXCORE_SIGNING_KEY to sign release packs")
    shutil.rmtree(stage_root)


def stage(repo: Path, dest: Path, extras_dir: Path | None = None) -> None:
    dest.mkdir(parents=True, exist_ok=True)
    copy_tree(repo / "schemas", dest / "schemas")
    build_player_packs(repo, dest)
    copy_tree(repo / "assets", dest / "assets")
    leftover_extras = dest / "assets" / "kaykit" / "extras"
    if leftover_extras.exists() and extras_dir is None:
        shutil.rmtree(leftover_extras)
    copy_tree(repo / "sample" / "maps", dest / "maps")
    copy_tree(repo / "docs", dest / "docs")
    credits = dest / "assets"
    for name in LICENSE_FILES:
        src = repo / name
        if src.exists():
            shutil.copy2(src, dest / name)
    for name in ("CREDITS.md", "LICENSES.md"):
        src = repo / "assets" / name
        if src.exists():
            shutil.copy2(src, dest / name)
            shutil.copy2(src, credits / name)
    if extras_dir is not None:
        stage_extras(repo, dest, extras_dir)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", required=True)
    parser.add_argument("--dest", required=True)
    parser.add_argument("--extras", default="")
    args = parser.parse_args()
    extras = Path(args.extras) if args.extras else extras_dir_from_env()
    stage(Path(args.repo), Path(args.dest), extras)


if __name__ == "__main__":
    main()
