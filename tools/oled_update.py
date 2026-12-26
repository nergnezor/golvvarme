"""Install an OLED application over the authenticated local web interface."""
import argparse
import getpass
import hashlib
import ipaddress
import json
from pathlib import Path
import time
import urllib.error
import urllib.request as web

MARKER = b"golvvarme-esp32dev-oled-v1"


def check_image(data):
    if not 4096 <= len(data) <= 0x140000 or data[0] != 0xE9 or data[23] != 1:
        raise ValueError("Välj firmware.bin för esp32dev-oled")
    if data[288:289 + len(MARKER)] != MARKER + b"\0":
        raise ValueError("Fel kortvariant eller äldre firmware utan webbstöd")
    if hashlib.sha256(data[:-32]).digest() != data[-32:]:
        raise ValueError("Fel kontrollsumma i firmware.bin")
    return data[176:184].hex()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ip", type=ipaddress.IPv4Address)
    parser.add_argument("image", nargs="?", type=Path,
                        default=Path(".pio/build/esp32dev-oled/firmware.bin"))
    parser.add_argument("--check", action="store_true", help="Verifiera utan att installera")
    args = parser.parse_args()
    if not args.ip.is_private:
        parser.error("Ange kortets lokala IP-adress")
    data = args.image.read_bytes()
    target = check_image(data)
    base = f"http://{args.ip}/api/"
    path = Path.home() / ".config/golvvarme/admin"
    password = path.read_text().strip() if path.is_file() else getpass.getpass("Lösenord: ")
    auth = web.HTTPDigestAuthHandler()
    auth.add_password("Golv", base, "admin", password)
    client = web.build_opener(web.ProxyHandler({}), auth)

    def status():
        with client.open(base + "status", timeout=5) as response:
            return json.load(response)

    current = status()
    if current.get("firmwareType") != MARKER.decode() or not current.get("canUpdate"):
        raise ValueError("Kontrollera OLED-variant, webbstöd och stoppat läge")
    print(f"{current['oledBuild']} → {target}")
    if args.check:
        return
    request = web.Request(base + "firmware", data, headers={
        "Content-Type": "application/octet-stream", "X-Control": current["nonce"]
    })
    with client.open(request, timeout=120) as response:
        if response.read() != b"OK":
            raise ValueError("Kortet bekräftade inte installationen")
    print("Väntar på omstart…")
    deadline = time.monotonic() + 60
    while time.monotonic() < deadline:
        time.sleep(2)
        try:
            result = status()
        except (OSError, web.URLError):
            continue
        if result["nonce"] == current["nonce"]:
            continue
        if result.get("oledBuild") != target or not result.get("canUpdate"):
            raise ValueError("Kontrollera version och driftläge efter omstart")
        print(f"Verifierad version {target}. Regleringen är stoppad.")
        return
    raise ValueError("Kunde inte bekräfta omstarten")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        raise SystemExit(str(error))
