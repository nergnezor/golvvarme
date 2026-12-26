"""Check an unpacked standard artifact and stopped device before ArduinoOTA."""
import argparse
import getpass
import hashlib
import ipaddress
import json
from pathlib import Path
import runpy
import subprocess
import sys
import urllib.request as web


def verify(folder):
    expected = {}
    for line in (folder / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split()
        expected[name] = digest
    images = []
    for name in ("factory.bin", "firmware.bin"):
        data = (folder / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != expected[name]:
            raise ValueError("Fel kontrollsumma")
        images.append(data)
    validate = runpy.run_path(str(Path(__file__).resolve().parents[1] / "test/image.py"))["validate"]
    if not __debug__:
        raise ValueError("Använd Python utan -O")
    validate("standard", *images)


def stopped(s):
    return (s.get("armed") is False and s.get("storage") is True
            and s.get("watchdog") is True and s.get("pump") is False
            and "matterReady" not in s and s.get("variant", "standard") == "standard"
            and len(s.get("zones", [])) == 5
            and all(z.get("valve") is False for z in s["zones"]))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("ip", type=ipaddress.IPv4Address)
    parser.add_argument("folder", type=Path)
    parser.add_argument("espota", type=Path)
    args = parser.parse_args()
    if not args.ip.is_private or not args.espota.is_file():
        parser.error("Ange privat IP och sökväg till Espressifs espota.py")
    verify(args.folder)
    base = "http://" + str(args.ip)
    auth = web.HTTPPasswordMgrWithDefaultRealm()
    auth.add_password(None, base, "admin", getpass.getpass("Administratörslösenord: "))
    client = web.build_opener(web.ProxyHandler({}), web.HTTPDigestAuthHandler(auth))
    with client.open(base + "/api/status", timeout=6) as response:
        if not stopped(json.load(response)):
            raise SystemExit("Fel variant eller ej säkert stopp. Ingen uppdatering.")
    subprocess.run([sys.executable, str(args.espota), "-i", str(args.ip),
                    "-f", str(args.folder / "firmware.bin")], check=True)
    print("Kontrollera status via USB innan drift åter godkänns.")


if __name__ == "__main__":
    main()
