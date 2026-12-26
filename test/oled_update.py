from pathlib import Path
import runpy
import sys

check = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/oled_update.py"))["check_image"]
image = Path(sys.argv[1]).read_bytes()
assert check(image) == image[176:184].hex()
for offset in (0, 23, 288, 4000, -1):
    damaged = bytearray(image)
    damaged[offset] ^= 1
    try:
        check(damaged)
    except ValueError:
        continue
    raise AssertionError(offset)
print("OLED image OK")
