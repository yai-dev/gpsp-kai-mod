#!/usr/bin/env python3
"""Build a gpSP FBM bitmap font from a Unicode BDF bitmap font."""

from __future__ import annotations

import argparse
import struct
from pathlib import Path


DEFAULT_RANGES = (
    (0x2000, 0x206F),
    (0x2190, 0x21FF),
    (0x2500, 0x257F),
    (0x3000, 0x303F),
    (0x3040, 0x30FF),
    (0x3400, 0x4DBF),
    (0x4E00, 0x9FFF),
    (0xF900, 0xFAFF),
    (0xFF00, 0xFFEF),
)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("bdf", help="Input BDF font")
    parser.add_argument("output", help="Output FBM file")
    parser.add_argument("--width", type=int, default=12)
    parser.add_argument("--height", type=int, default=12)
    return parser.parse_args()


def parse_bdf(path: Path) -> dict[int, dict[str, object]]:
    glyphs: dict[int, dict[str, object]] = {}
    current: dict[str, object] | None = None
    bitmap_rows: list[str] = []
    in_bitmap = False

    for raw_line in path.read_text(encoding="ascii", errors="ignore").splitlines():
        if raw_line.startswith("STARTCHAR "):
            current = {"encoding": -1, "dwidth": 0, "bbx": (0, 0, 0, 0)}
            bitmap_rows = []
            in_bitmap = False
        elif current is not None and raw_line.startswith("ENCODING "):
            current["encoding"] = int(raw_line.split()[1])
        elif current is not None and raw_line.startswith("DWIDTH "):
            current["dwidth"] = int(raw_line.split()[1])
        elif current is not None and raw_line.startswith("BBX "):
            _, width, height, xoff, yoff = raw_line.split()
            current["bbx"] = (int(width), int(height), int(xoff), int(yoff))
        elif current is not None and raw_line == "BITMAP":
            in_bitmap = True
        elif current is not None and raw_line == "ENDCHAR":
            codepoint = int(current["encoding"])
            if codepoint >= 0:
                current["bitmap"] = bitmap_rows
                glyphs[codepoint] = current
            current = None
            in_bitmap = False
        elif current is not None and in_bitmap:
            bitmap_rows.append(raw_line.strip())

    return glyphs


def in_ranges(codepoint: int) -> bool:
    return any(start <= codepoint <= end for start, end in DEFAULT_RANGES)


def build_maps(codepoints: list[int]) -> list[tuple[int, int, int]]:
    maps: list[tuple[int, int, int]] = []
    if not codepoints:
        return maps

    range_start = codepoints[0]
    previous = codepoints[0]
    range_index = 0

    for index, codepoint in enumerate(codepoints[1:], start=1):
        if codepoint != previous + 1:
            maps.append((range_start, previous, range_start - range_index))
            range_start = codepoint
            range_index = index
        previous = codepoint

    maps.append((range_start, previous, range_start - range_index))
    return maps


def unpack_bitmap(rows: list[str], width: int) -> list[list[int]]:
    bitmap: list[list[int]] = []
    for row in rows:
        bits = bin(int(row or "0", 16))[2:].zfill(len(row) * 4)
        bitmap.append([1 if bit == "1" else 0 for bit in bits[:width]])
    return bitmap


def render_glyph(glyph: dict[str, object], cell_width: int, cell_height: int) -> tuple[int, bytes]:
    bbx_width, bbx_height, xoff, _yoff = glyph["bbx"]  # type: ignore[index]
    dwidth = int(glyph["dwidth"])
    source = unpack_bitmap(glyph["bitmap"], bbx_width)  # type: ignore[arg-type]
    target = [[0 for _ in range(cell_width)] for _ in range(cell_height)]

    x_start = max(0, min(cell_width - 1, xoff))
    y_start = 0

    for y in range(min(bbx_height, cell_height - y_start)):
      for x in range(min(bbx_width, cell_width - x_start)):
        target[y + y_start][x + x_start] = source[y][x]

    bytes_per_line = (cell_width + 7) // 8
    packed = bytearray()
    for row in target:
        for byte_index in range(bytes_per_line):
            value = 0
            for bit in range(8):
                x = byte_index * 8 + bit
                value <<= 1
                if x < cell_width and row[x]:
                    value |= 1
            packed.append(value)

    width = max(1, min(cell_width, dwidth or bbx_width or cell_width))
    return width, bytes(packed)


def main() -> int:
    args = parse_args()
    glyphs = parse_bdf(Path(args.bdf))
    codepoints = sorted(codepoint for codepoint in glyphs if in_ranges(codepoint))
    maps = build_maps(codepoints)
    byte_per_char = ((args.width + 7) // 8) * args.height

    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)

    with output.open("wb") as handle:
        handle.write(struct.pack("<HHHBBB", len(codepoints), len(maps), 0, args.width, args.height, byte_per_char))
        for start, end, distance in maps:
            handle.write(struct.pack("<HHH", start, end, distance))

        for codepoint in codepoints:
            width, bitmap = render_glyph(glyphs[codepoint], args.width, args.height)
            handle.write(bytes([width]))
            handle.write(bitmap)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
