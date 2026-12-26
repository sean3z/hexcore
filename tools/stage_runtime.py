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
        Path(os.environ["HEXCORE_BUILD_DIR"]) / "hexcore-pack" if os.environ.get("HEXCORE_BUILD_DIR") else repo / "build" / "hexcore-pack",
        repo / "build" / "hexcore-pack",
        repo / "build-linux" / "hexcore-pack",
        repo / "build" / "hexcore-pack.exe",
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def build_player_packs(repo: Path, dest: Path, campaign_root: Path | None = None) -> None:
    tool = _pack_tool(repo)
    if tool is None:
        raise SystemExit("hexcore-pack is required to stage player packs")
    lint = tool.with_name("hexcore-lint")
    if not lint.is_file():
        lint = tool.with_name("hexcore-lint.exe")
    subprocess_build = __import__("subprocess")
    sources_to_lint = [
        repo / "data" / "srd51",
        repo / "tests" / "fixtures" / "briarwatch_manor",
        repo / "tests" / "fixtures" / "goblin_den",
    ]
    if campaign_root is not None and (campaign_root / "mothwick_vale").is_dir():
        sources_to_lint.append(campaign_root / "mothwick_vale")
    elif campaign_root is not None and (campaign_root / "pack.yaml").is_file():
        sources_to_lint.append(campaign_root)
    for source in sources_to_lint:
        lint_env = os.environ.copy()
        lint_env.setdefault("HEXCORE_SCHEMA_ROOT", str(repo / "schemas" / "v1"))
        lint_env.setdefault("HEXCORE_DATA_ROOT", str(repo / "data"))
        checked = subprocess_build.run(
            [str(lint), "--schema-root", lint_env["HEXCORE_SCHEMA_ROOT"], "--data-root", lint_env["HEXCORE_DATA_ROOT"], str(source)],
            check=False,
            env=lint_env,
        )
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
    }
    if campaign_root is not None:
        pack_dir = campaign_root / "mothwick_vale" if (campaign_root / "mothwick_vale" / "pack.yaml").is_file() else campaign_root
        if (pack_dir / "pack.yaml").is_file():
            sources[pack_dir.name] = pack_dir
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


def stage(repo: Path, dest: Path, extras_dir: Path | None = None, game_root: Path | None = None,
          campaign_root: Path | None = None, asset_root: Path | None = None) -> None:
    dest.mkdir(parents=True, exist_ok=True)
    copy_tree(repo / "schemas", dest / "schemas")
    build_player_packs(repo, dest, campaign_root)
    assets = asset_root if asset_root is not None else (game_root / "assets" if game_root is not None else None)
    if assets is not None and assets.is_dir():
        copy_tree(assets, dest / "assets")
    leftover_extras = dest / "assets" / "kaykit" / "extras"
    if leftover_extras.exists() and extras_dir is None:
        shutil.rmtree(leftover_extras)
    maps = None
    if game_root is not None and (game_root / "maps").is_dir():
        maps = game_root / "maps"
    elif asset_root is not None and (asset_root / "maps").is_dir():
        maps = asset_root / "maps"
    if maps is not None:
        copy_tree(maps, dest / "maps")
    copy_tree(repo / "docs", dest / "docs")
    credits = dest / "assets"
    credits.mkdir(parents=True, exist_ok=True)
    for name in LICENSE_FILES:
        src = repo / name
        if src.exists():
            shutil.copy2(src, dest / name)
    for name in ("CREDITS.md", "LICENSES.md"):
        src = None
        if asset_root is not None:
            candidate = Path(asset_root) / name
            if candidate.exists():
                src = candidate
        if src is None and game_root is not None:
            candidate = Path(game_root) / "assets" / name
            if candidate.exists():
                src = candidate
        if src is not None:
            shutil.copy2(src, dest / name)
            shutil.copy2(src, credits / name)
    if extras_dir is not None:
        stage_extras(repo, dest, extras_dir)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", default=os.environ.get("HEXCORE_ROOT", ""))
    parser.add_argument("--hexcore-root", default="")
    parser.add_argument("--game-root", default=os.environ.get("HEXCORE_GAME_ROOT", ""))
    parser.add_argument("--campaign-root", default=os.environ.get("HEXCORE_CAMPAIGN_ROOT", ""))
    parser.add_argument("--asset-root", default=os.environ.get("HEXCORE_ASSET_ROOT", ""))
    parser.add_argument("--dest", required=True)
    parser.add_argument("--extras", default="")
    args = parser.parse_args()
    repo = Path(args.hexcore_root or args.repo)
    if not repo:
        raise SystemExit("pass --hexcore-root or set HEXCORE_ROOT")
    extras = Path(args.extras) if args.extras else extras_dir_from_env()
    game_root = Path(args.game_root) if args.game_root else None
    campaign_root = Path(args.campaign_root) if args.campaign_root else None
    asset_root = Path(args.asset_root) if args.asset_root else None
    stage(repo, Path(args.dest), extras, game_root, campaign_root, asset_root)


if __name__ == "__main__":
    main()
