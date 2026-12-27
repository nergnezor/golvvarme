"""Embed the QR renderer and license at build time. No runtime network requests."""
import hashlib
from pathlib import Path
import sys
import time
import urllib.request


def fetch(url, digest):
    for attempt in range(4):
        try:
            with urllib.request.urlopen(url, timeout=25) as response:
                data = response.read()
            break
        except (urllib.error.URLError, TimeoutError):
            if attempt == 3:
                raise
            time.sleep(2 ** attempt)
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("QR asset checksum mismatch")
    return data.decode("utf-8")


source = fetch("https://cdn.jsdelivr.net/npm/qrcode-generator@1.4.4/qrcode.js",
               "18ae399f81182bc9de916e9c77b195df20cc58d6f2d55a62b085a299f1bf1780")
license_text = fetch("https://raw.githubusercontent.com/kazuhikoarase/qrcode-generator/master/LICENSE",
                     "3a850fa5f08101db6f40676c2786e10bd2cd5fff7b12ffdf1e0c434d4e49d90c")
Path(sys.argv[1]).write_text('#pragma once\nstatic const char qrJs[] PROGMEM=R"QRJS(/*!\n' +
                             license_text + '\n*/\n' + source + ')QRJS";\n')
