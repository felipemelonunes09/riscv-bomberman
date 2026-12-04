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
UI_FADE_LEVELS = 16
UI_FADE_TILE_SIZE = 120
LOGO_SIZE = (120, 40)
PRESS_START_SIZE = (120, 16)

PIXEL_FONT = {
    " ": ("00000",) * 7,
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "G": ("01111", "10000", "10000", "10111", "10001", "10001", "01110"),
    "M": ("10001", "11011", "10101", "10101", "10001", "10001", "10001"),
    "N": ("10001", "11001", "11001", "10101", "10011", "10011", "10001"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    "R": ("11110", "10001", "10001", "11110", "10100", "10010", "10001"),
    "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
    "T": ("11111", "00100", "00100", "00100", "00100", "00100", "00100"),
    "U": ("10001", "10001", "10001", "10001", "10001", "10001", "01110"),
    "V": ("10001", "10001", "10001", "10001", "10001", "01010", "00100"),
    "Y": ("10001", "10001", "01010", "00100", "00100", "00100", "00100"),
}


def build_text_sprite(
    text: str,
    size: tuple[int, int],
    scale: int,
    glyphs: dict[str, tuple[str, ...]],
) -> bytes:
    image = Image.new("RGBA", size, (0, 0, 0, 0))
    text_width = (len(text) * 5 + len(text) - 1) * scale
    x_start = (image.width - text_width) // 2
    y_start = (image.height - 7 * scale) // 2

    for char_index, char in enumerate(text):
        for row, pattern in enumerate(glyphs[char]):
            for column, pixel in enumerate(pattern):
                if pixel != "1":
                    continue
                x = x_start + char_index * 6 * scale + column * scale
                y = y_start + row * scale
                for dy in range(scale):
                    for dx in range(scale):
                        image.putpixel((x + dx, y + dy), (255, 255, 255, 255))

    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()


def tint_image(
    image: Image.Image,
    dark_color: tuple[int, int, int],
    light_color: tuple[int, int, int],
) -> Image.Image:
    image = image.convert("RGBA")
    pixels = image.load()

    for y in range(image.height):
        for x in range(image.width):
            red, green, blue, alpha = pixels[x, y]
            if alpha == 0:
                continue

            brightness = (red * 77 + green * 150 + blue * 29) >> 8
            pixels[x, y] = (
                dark_color[0] +
                (light_color[0] - dark_color[0]) * brightness // 255,
                dark_color[1] +
                (light_color[1] - dark_color[1]) * brightness // 255,
                dark_color[2] +
                (light_color[2] - dark_color[2]) * brightness // 255,
                alpha,
            )

    return image


def encode_png(image: Image.Image) -> bytes:
    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()


def build_stage_title(stage: int = 1) -> bytes:
    glyphs = {
        "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
        "t": ("00100", "00100", "11111", "00100", "00100", "00101", "00010"),
        "a": ("00000", "01110", "00001", "01111", "10001", "10011", "01101"),
        "g": ("00000", "01111", "10001", "10001", "01111", "00001", "01110"),
        "e": ("00000", "01110", "10001", "11111", "10000", "01110", "00000"),
        " ": ("00000",) * 7,
        "1": ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
        "2": ("01110", "10001", "00001", "00010", "00100", "01000", "11111"),
    }
    image = Image.new("RGBA", (96, 24), (0, 0, 0, 0))
    scale = 2
    text = f"Stage {stage}"
    x_start = (image.width - (len(text) * 5 + (len(text) - 1)) * scale) // 2
    y_start = (image.height - 7 * scale) // 2

    for char_index, char in enumerate(text):
        for row, pattern in enumerate(glyphs[char]):
            for column, pixel in enumerate(pattern):
                if pixel != "1":
                    continue
                x = x_start + char_index * 6 * scale + column * scale
                y = y_start + row * scale
                for dy in range(scale):
                    for dx in range(scale):
                        image.putpixel((x + dx, y + dy), (255, 255, 255, 255))

    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()

def build_win_title() -> bytes:
    glyphs = {
        "W": ("10001", "10001", "10001", "10101", "10101", "10101", "01010"),
        "I": ("11111", "00100", "00100", "00100", "00100", "00100", "11111"),
        "N": ("10001", "11001", "11001", "10101", "10011", "10011", "10001"),
    }
    image = Image.new("RGBA", (96, 24), (0, 0, 0, 0))
    scale = 2
    text = "WIN"
    x_start = (image.width - (len(text) * 5 + (len(text) - 1)) * scale) // 2
    y_start = (image.height - 7 * scale) // 2

    for char_index, char in enumerate(text):
        for row, pattern in enumerate(glyphs[char]):
            for column, pixel in enumerate(pattern):
                if pixel != "1":
                    continue
                x = x_start + char_index * 6 * scale + column * scale
                y = y_start + row * scale
                for dy in range(scale):
                    for dx in range(scale):
                        image.putpixel((x + dx, y + dy), (255, 255, 255, 255))

    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()

def build_exit_door() -> bytes:
    image = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    pixels = image.load()

    for y in range(3, 15):
        for x in range(3, 13):
            if x in (3, 12) or y == 3:
                pixels[x, y] = (96, 54, 24, 255)
            elif x == 4 or x == 11:
                pixels[x, y] = (232, 174, 76, 255)
            else:
                pixels[x, y] = (148, 88, 38, 255)
    for y in range(6, 14):
        for x in range(5, 11):
            pixels[x, y] = (48, 34, 32, 255)
    pixels[9, 10] = (255, 224, 120, 255)

    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()


def build_logo() -> bytes:
    logo_path = ASSET_ROOT / "logo" / "logo.png"
    if not logo_path.exists():
        return build_text_sprite("BOMBERMAN", LOGO_SIZE, 2, PIXEL_FONT)

    with Image.open(logo_path) as image:
        if image.format != "PNG":
            raise ValueError(f"{logo_path} must be a PNG file")
        if image.size != LOGO_SIZE:
            raise ValueError(
                f"{logo_path} must be {LOGO_SIZE[0]}x{LOGO_SIZE[1]} pixels"
            )

    return logo_path.read_bytes()


def build_press_start() -> bytes:
    return build_text_sprite(
        "PRESS BUTTON",
        PRESS_START_SIZE,
        1,
        PIXEL_FONT,
    )


def build_stage_2_enemy() -> bytes:
    enemy_path = ASSET_ROOT / "enemies" / ENEMY_FILES[0]
    if not enemy_path.exists():
        enemy_path = (
            ASSET_ROOT
            / "bomberman_sprites_individuais"
            / "enemies"
            / ENEMY_FILES[0]
        )

    image = Image.open(enemy_path).convert("RGBA")
    image = image.resize((16, 24), Image.Resampling.NEAREST)
    image = tint_image(image, (65, 24, 12), (255, 166, 52))
    return encode_png(image)


def build_stage_2_tile(
    filename: str,
    dark_color: tuple[int, int, int],
    light_color: tuple[int, int, int],
) -> bytes:
    tile_path = ASSET_ROOT / "tiles" / filename
    image = Image.open(tile_path).convert("RGBA")
    image = tint_image(image, dark_color, light_color)
    return encode_png(image)


def build_fade_overlay(level: int) -> bytes:
    bayer = (
        (0, 8, 2, 10),
        (12, 4, 14, 6),
        (3, 11, 1, 9),
        (15, 7, 13, 5),
    )
    image = Image.new(
        "RGBA",
        (UI_FADE_TILE_SIZE, UI_FADE_TILE_SIZE),
        (0, 0, 0, 0),
    )
    pixels = image.load()

    for y in range(UI_FADE_TILE_SIZE):
        for x in range(UI_FADE_TILE_SIZE):
            if bayer[y % 4][x % 4] < level:
                pixels[x, y] = (0, 0, 0, 255)

    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()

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

    specs.append({
        "name": "ui_stage_1.png",
        "data": build_stage_title(),
    })
    for level in range(1, UI_FADE_LEVELS + 1):
        specs.append({
            "name": f"ui_fade_{level:02d}.png",
            "data": build_fade_overlay(level),
        })
    specs.append({
        "name": "ui_win.png",
        "data": build_win_title(),
    })
    specs.append({
        "name": "ui_exit_door.png",
        "data": build_exit_door(),
    })
    for filename, source, dark_color, light_color in (
        ("tile_brick_stage_2.png", "brick.png", (36, 22, 62), (147, 92, 181)),
        ("tile_grass_stage_2.png", "floor_grass.png", (8, 37, 54), (38, 128, 134)),
        ("tile_stone_stage_2.png", "floor_stone.png", (24, 43, 69), (98, 135, 174)),
        ("tile_wall_stage_2.png", "wall.png", (9, 19, 45), (42, 72, 115)),
    ):
        specs.append({
            "name": filename,
            "data": build_stage_2_tile(source, dark_color, light_color),
        })
    specs.append({
        "name": "enemy_onil.png",
        "data": build_stage_2_enemy(),
    })
    specs.append({
        "name": "ui_logo.png",
        "data": build_logo(),
    })
    specs.append({
        "name": "ui_press_start.png",
        "data": build_press_start(),
    })
    specs.append({
        "name": "ui_stage_2.png",
        "data": build_stage_title(2),
    })
    specs.append({
        "name": "ui_game_over.png",
        "data": build_text_sprite(
            "GAME OVER",
            (120, 32),
            2,
            PIXEL_FONT,
        ),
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
