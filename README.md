# Golvvärme på WeMos ESP32

Bänkprov utan relä- eller pumpstyrning. Ingen nätverksanslutning krävs.
Kontrollera kortmodell och GPIO 4 innan du ansluter givare. Lämna reläkortet frånkopplat.

## Givarprov

1. Bygg med PlatformIO via `pio run`. Profilen esp32dev är preliminär.
2. Efter kontroll av kort och port, ladda upp med `pio run -t upload --upload-port PORT`.
   Öppna seriell monitor med `pio device monitor -p PORT -b 115200`.
3. Identifiera varje DS18B20 separat och anteckna hela adressen inklusive 0x.
   Kopiera `src/zones.example.h` till `src/zones.local.h` om lokal fil saknas.
   Ange rumsnamn och byt tredje fältet i respektive rad mot adressen.
   Fälten är rumsnamn, relänummer, adress, börvärde, temperaturkorrektion,
   initialt värmebehov och antal giltiga mätningar.
4. Bygg och ladda upp igen. Kontrollera att alla fem adresser återkommer stabilt
   på den gemensamma bussen. Värm en givare i taget och verifiera rumsnamnet.
   Jämför mot referenstermometer efter stabilisering. Korrektion = referens minus avläst råvärde.
5. Koppla bort en givare och verifiera givarfel. Två giltiga avläsningar krävs
   efter fel. En kortslutning på gemensam buss kan påverka alla zoner.

## Test

Kör `g++ -std=c++11 test/control.cpp -o /tmp/golv-test && /tmp/golv-test`.
Testet omfattar reglerlogiken, inte ESP32 eller den fysiska installationen.

## Planerat

IN1–5 motsvarar zonerna 1–5 i ordning.
Verifiera reläernas logiknivåer, säkert uppstartsläge, pump och oberoende
temperaturskydd före drift. Matter för Google Home och SmartThings samt
historik och API på ROG 6 återstår.
