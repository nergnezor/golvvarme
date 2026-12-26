"""Generate and provision a private handover card over local USB."""
import argparse
import io
import json
import secrets
import time
from pathlib import Path


def card(key):
    import qrcode
    import qrcode.image.svg

    def qr(text):
        code = qrcode.make(text, image_factory=qrcode.image.svg.SvgPathImage)
        data = io.BytesIO()
        code.save(data)
        return "<svg" + data.getvalue().decode().split("<svg", 1)[1]

    wifi = qr("WIFI:T:WPA;S:Golvvarme-reserv;P:" + key + ";;")
    site = qr("http://192.168.4.1/")
    return f"""<!doctype html><html lang="sv"><meta charset="utf-8">
<title>Golvvärme · Behåll vid centralen</title>
<style>@page{{size:A5;margin:12mm}}body{{font:12pt/1.35 system-ui;color:#122733;max-width:122mm;margin:auto}}
h1{{font-size:21pt}}section{{display:flex;align-items:center;border-top:1px solid;padding:2mm 0}}
svg{{width:38mm;height:38mm;flex:none}}small{{font-size:10pt}}code{{font-size:11pt}}</style>
<h1>Golvvärme · Lokal åtkomst</h1>
<p>Rummens temperatur regleras lokalt även utan internet. Använd kortet för att ändra temperatur eller byta Wi-Fi.</p>
<p><b>1. Håll BOOT på centralen i fem sekunder.</b> Släpp knappen. Centralen ska redan vara på. Tryck inte på EN.</p>
<section>{wifi}<div><b>2. Skanna med mobilen</b><br>Anslut till Golvvarme-reserv. Stanna kvar även utan internet.<br><code>{key}</code></div></section>
<section>{site}<div><b>3. Skanna för att öppna</b><br>eller skriv i webbläsaren<br><b>http://192.168.4.1</b><br>Här kan du ändra temperatur och välja ”Byt hemnätverk”.</div></section>
<p>Reservnätet stängs efter 15 minuter. För att stänga tidigare, håll BOOT i fem sekunder igen.</p>
<small>Förvara kortet skyddat vid centralen. Den som har koden kan ändra inställningarna när reservnätet är öppet.</small></html>"""


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("port", help="USB-serieport till den avsedda ESP32-enheten")
    parser.add_argument("output", type=Path, help="Ny privat HTML-fil utanför repot")
    args = parser.parse_args()
    import serial

    if Path(__file__).resolve().parents[1] in args.output.resolve().parents:
        parser.error("Spara kortet utanför repot.")
    key = secrets.token_hex(10)
    content = card(key)
    with serial.Serial(args.port, 115200, timeout=1) as device:
        time.sleep(3)
        device.reset_input_buffer()
        with args.output.open("x", encoding="utf-8") as file:
            args.output.chmod(0o600)
            file.write(content)
        device.write((json.dumps({"cmd": "reserve", "key": key}) + "\n").encode())
        for _ in range(10):
            reply = device.readline().strip()
            if reply == b"OK":
                print("Reservnyckeln är sparad. Öppna och skriv ut det privata kortet.")
                return
            if reply == b"FEL":
                break
    raise SystemExit("Ingen bekräftelse. Använd inte kortet förrän anslutningen har provats.")


if __name__ == "__main__":
    main()
