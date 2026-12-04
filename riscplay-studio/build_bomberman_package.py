#!/usr/bin/env python3
"""Build the Bomberman loader package with character and map sprites."""

from __future__ import annotations

import json
import io
import struct
import sys
import uuid
from pathlib import Path

from PIL import Image

from asset_manager import convert


ASSET_BASE = 0x100000
ASSET_ROOT = Path(__file__).resolve().parent.parent / "assets"
ASSET_FOLDERS = (
    "walk/left",
    "walk/right",
    "walk/down",
    "walk/up",
    "dead",
)
TILE_FILES = (
    "brick.png",
    "floor_grass.png",
    "floor_stone.png",
    "wall.png",
)
BOMB_FILES = (
    "bomb_1.png",
    "bomb_2.png",
    "bomb_3.png",
    "bomb_4.png",
)
EXPLOSION_FILES = (
    "explosion_1.png",
    "explosion_2.png",
    "explosion_3.png",
    "explosion_4.png",
    "explosion_5.png",
    "explosion_6.png",
    "explosion_7.png",
)
ENEMY_FILES = (
    "purple_1.png",
)

def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit(
            "usage: build_bomberman_package.py FIRMWARE.bin OUTPUT.json.prog"
        )

    firmware_path = Path(sys.argv[1])
    output_path = Path(sys.argv[2])

    specs = []
    for folder in ASSET_FOLDERS:
        files = sorted(
            (ASSET_ROOT / folder).glob("*.png"),
            key=lambda path: int(path.stem),
        )
        for png_path in files:
            specs.append({
                "name": f"{folder.replace('/', '_')}_{int(png_path.stem) - 1}.png",
                "data": png_path.read_bytes(),
            })

    for filename in TILE_FILES:
        png_path = ASSET_ROOT / "tiles" / filename
        specs.append({
            "name": filename,
            "data": png_path.read_bytes(),
        })

    for filename in BOMB_FILES:
        png_path = ASSET_ROOT / "items" / "bomb" / filename
        specs.append({
            "name": filename,
            "data": png_path.read_bytes(),
        })

    for filename in EXPLOSION_FILES:
        png_path = ASSET_ROOT / "items" / "explosion" / filename
        specs.append({
            "name": filename,
            "data": png_path.read_bytes(),
        })

    for filename in ENEMY_FILES:
            png_path = ASSET_ROOT / "enemies" / filename
            if not png_path.exists():
                png_path = (
                    ASSET_ROOT
                    / "bomberman_sprites_individuais"
                    / "enemies"
                    / filename
                )
            enemy_image = Image.open(png_path).convert("RGBA")
            enemy_image = enemy_image.resize((16, 24), Image.Resampling.NEAREST)
            enemy_buffer = io.BytesIO()
            enemy_image.save(enemy_buffer, format="PNG")
            specs.append({
                "name": filename,
                "data": enemy_buffer.getvalue(),
            })

    asset_binary, _header, entries = convert(specs, base=ASSET_BASE)
    writes = list(struct.iter_unpack("<II", asset_binary))

    values: list[int] = []
    for index, (address, value) in enumerate(writes):
        expected = ASSET_BASE + index
        if address != expected:
            raise ValueError(
                f"non-contiguous asset block: expected 0x{expected:X}, got 0x{address:X}"
            )
        values.append(value)

    firmware_block = {
        "comp_uuid": str(
            uuid.uuid5(uuid.NAMESPACE_URL, "riscplay-studio/bomberman/firmware")
        ),
        "type": 0,
        "addr": "20000000",
        "addr_mem": "20000000",
        "value": firmware_path.read_bytes().hex(),
    }

    asset_address = f"{ASSET_BASE:X}"
    asset_block = {
        "comp_uuid": str(
            uuid.uuid5(uuid.NAMESPACE_URL, "riscplay-studio/bomberman/assets")
        ),
        "type": 1,
        "addr": asset_address,
        "addr_mem": asset_address,
        "value": json.dumps(values, separators=(",", ":")),
        "transparent_palette_index": 255,
    }

    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(
        json.dumps([firmware_block, asset_block], separators=(",", ":")) + "\n",
        encoding="utf-8",
    )

    print(f"Bomberman assets: {len(entries)} sprites, {len(values)} SDRAM words")


if __name__ == "__main__":
    main()
