"""Check ESP32 installation image layout before publishing an artifact."""
import struct
import sys
from pathlib import Path


def validate(variant, factory, app):
    assert variant in {"standard", "matter", "oled-matter"}
    assert len(factory) <= 4 * 1024 * 1024
    assert factory[0x1000] == 0xE9 and app[0] == 0xE9
    assert factory[0x1003] >> 4 == 2, "expected 4 MiB ESP32 boot header"
    parts = {}
    for offset in range(0x8000, 0x9000, 32):
        magic, kind, subtype, start, size = struct.unpack_from("<HBBII", factory, offset)
        if magic != 0x50AA:
            break
        assert start >= 0x9000 and start + size <= 4 * 1024 * 1024
        parts[kind, subtype] = (start, size)
    assert parts[1, 2][0] == 0x9000  # NVS
    start, size = parts[0, 16]  # ota_0
    assert start == 0x10000 and len(app) <= size
    assert factory[start:start + len(app)] == app
    if variant == "oled-matter":
        assert parts[0, 17] == (0x200000, 0x1f0000)
        assert size == 0x1f0000 and parts[1, 0] == (0xe000, 0x2000)
        assert app[288:].startswith(b"golvvarme-oled-matter-v1\0")
        assert b"/api/oled" in app and b"/api/service" in app
        assert b"/api/matter/pair" in app and b"/api/firmware" in app
    if variant == "standard":
        assert parts[0, 17] == (0x150000, 0x140000)
        assert size == 0x140000 and parts[1, 0] == (0xe000, 0x2000)
    print(variant, len(app), "bytes, partition layout OK")


if __name__ == "__main__":
    validate(sys.argv[1], Path("factory.bin").read_bytes(), Path("firmware.bin").read_bytes())
