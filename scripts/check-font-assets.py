#!/usr/bin/env python3
"""Validate packaged SFNT fonts and required Russian glyph coverage.

Uses only the Python standard library so the check also runs in the pinned
Nintendo Switch build container.
"""
from __future__ import annotations

import pathlib
import struct
import sys

REQUIRED_CODEPOINTS = tuple(range(0x0410, 0x0450)) + (0x0401, 0x0451)  # А-я, Ёё
MAX_FONT_BYTES = 16 * 1024 * 1024


def u16(data: bytes, offset: int) -> int:
    if offset < 0 or offset + 2 > len(data):
        raise ValueError("truncated uint16")
    return struct.unpack_from(">H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    if offset < 0 or offset + 4 > len(data):
        raise ValueError("truncated uint32")
    return struct.unpack_from(">I", data, offset)[0]


def has_glyph_format4(data: bytes, offset: int, codepoint: int) -> bool:
    length = u16(data, offset + 2)
    end = offset + length
    if length < 16 or end > len(data):
        raise ValueError("invalid cmap format 4 length")
    seg_count = u16(data, offset + 6) // 2
    if seg_count == 0:
        return False
    end_codes = offset + 14
    start_codes = end_codes + seg_count * 2 + 2
    deltas = start_codes + seg_count * 2
    ranges = deltas + seg_count * 2
    if ranges + seg_count * 2 > end:
        raise ValueError("truncated cmap format 4 arrays")
    if codepoint > 0xFFFF:
        return False
    for index in range(seg_count):
        start = u16(data, start_codes + index * 2)
        finish = u16(data, end_codes + index * 2)
        if not start <= codepoint <= finish:
            continue
        delta = struct.unpack_from(">h", data, deltas + index * 2)[0]
        range_offset = u16(data, ranges + index * 2)
        if range_offset == 0:
            return ((codepoint + delta) & 0xFFFF) != 0
        glyph_pos = ranges + index * 2 + range_offset + 2 * (codepoint - start)
        if glyph_pos + 2 > end:
            raise ValueError("cmap glyph offset outside format 4")
        glyph = u16(data, glyph_pos)
        return glyph != 0 and ((glyph + delta) & 0xFFFF) != 0
    return False


def has_glyph_format12(data: bytes, offset: int, codepoint: int) -> bool:
    length = u32(data, offset + 4)
    end = offset + length
    groups = u32(data, offset + 12)
    if length < 16 or end > len(data) or groups > (length - 16) // 12:
        raise ValueError("invalid cmap format 12")
    low, high = 0, groups
    while low < high:
        mid = low + (high - low) // 2
        item = offset + 16 + mid * 12
        first, last, first_glyph = (
            u32(data, item), u32(data, item + 4), u32(data, item + 8)
        )
        if codepoint < first:
            high = mid
        elif codepoint > last:
            low = mid + 1
        else:
            return first_glyph + codepoint - first != 0
    return False


def validate_font(path: pathlib.Path) -> None:
    data = path.read_bytes()
    if len(data) < 12 or len(data) > MAX_FONT_BYTES:
        raise ValueError(f"size outside 12..{MAX_FONT_BYTES} bytes")
    signature = u32(data, 0)
    if signature not in (0x00010000, 0x4F54544F, 0x74727565, 0x74797031):
        raise ValueError("unsupported SFNT signature")
    count = u16(data, 4)
    if count == 0 or count > 256 or 12 + count * 16 > len(data):
        raise ValueError("invalid SFNT table directory")
    tables = {}
    for index in range(count):
        entry = 12 + index * 16
        tag = data[entry:entry + 4]
        offset, length = u32(data, entry + 8), u32(data, entry + 12)
        if offset > len(data) or length > len(data) - offset:
            raise ValueError(f"table {tag!r} is outside file")
        tables[tag] = (offset, length)
    for required in (b"head", b"maxp", b"cmap", b"hhea", b"hmtx"):
        if required not in tables:
            raise ValueError(f"missing required table {required.decode()}")
    cmap_offset, cmap_length = tables[b"cmap"]
    if cmap_length < 4:
        raise ValueError("truncated cmap")
    records = u16(data, cmap_offset + 2)
    if 4 + records * 8 > cmap_length:
        raise ValueError("truncated cmap encoding records")
    subtables = []
    for index in range(records):
        record = cmap_offset + 4 + index * 8
        sub_offset = cmap_offset + u32(data, record + 4)
        if sub_offset + 2 > cmap_offset + cmap_length:
            raise ValueError("cmap subtable offset outside cmap")
        fmt = u16(data, sub_offset)
        if fmt == 4:
            sub_length = u16(data, sub_offset + 2)
            if sub_length < 16 or sub_offset + sub_length > cmap_offset + cmap_length:
                raise ValueError("format 4 subtable outside cmap")
            subtables.append((fmt, sub_offset))
        elif fmt == 12:
            sub_length = u32(data, sub_offset + 4)
            if sub_length < 16 or sub_offset + sub_length > cmap_offset + cmap_length:
                raise ValueError("format 12 subtable outside cmap")
            subtables.append((fmt, sub_offset))
    missing = []
    for codepoint in REQUIRED_CODEPOINTS:
        found = False
        for fmt, offset in subtables:
            if (fmt == 4 and has_glyph_format4(data, offset, codepoint)) or (
                fmt == 12 and has_glyph_format12(data, offset, codepoint)
            ):
                found = True
                break
        if not found:
            missing.append(f"U+{codepoint:04X}")
    if missing:
        raise ValueError("missing Russian glyphs: " + ", ".join(missing))


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check-font-assets.py <font-directory>", file=sys.stderr)
        return 2
    directory = pathlib.Path(sys.argv[1])
    fonts = sorted(directory.glob("*.ttf"))
    if not fonts:
        print(f"no TTF assets found in {directory}", file=sys.stderr)
        return 1
    failed = False
    for font in fonts:
        try:
            validate_font(font)
            print(f"font-ok: {font.name} (RU glyph coverage)")
        except (OSError, ValueError, struct.error) as error:
            failed = True
            print(f"font-invalid: {font.name}: {error}", file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
