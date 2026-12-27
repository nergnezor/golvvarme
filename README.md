# Golvvärme för fem rum

Firmware för bänkprov med klassisk ESP32, fem tretråds DS18B20 på GPIO 4 och
sex aktiva låga reläsignaler. ESP32 styr lokalt även utan nät. Regleringen
använder ±0,5 °C hysteres, 21 °C från början och en mätcykel på cirka 10 s.
Utgångarna är spärrade vid första start. Programmet är inte ett oberoende
övertemperaturskydd och har inte provats på den fysiska installationen.

## Arkitektur

Standardbygget kombinerar ESP-IDF och Arduino som komponent i PlatformIO.
Matter-varianten använder Arduino CLI och ESP-IDF som följer med Arduino-ESP32.
Arduino hanterar fortfarande delar av nätverksstarten, webbservern, USB och
respektive OTA- eller Matter-bibliotek. De två externa biblioteken är OneWire
och ArduinoJson. Inga filer från nickav/na behövs.

| Fil under src | Ansvar |
|---|---|
| main.cpp | Start och hantering av USB och nätverk |
| runtime.h | Statisk FreeRTOS-uppgift, watchdog och lås för ögonblicksbilder |
| sensors.h | OneWire, asynkron mätning, adress och CRC |
| control.h, controller.h | Temperaturreglering, datakvalitet och zoninställningar |
| pump.h, relays.h | Öppningstid och aktivt låga GPIO-utgångar |
| storage.h, app.h | ESP-IDF NVS och tillämpning av inställningar |
| network.h, web.h, page.h | Wi-Fi, JSON-API och gränssnitt |
| usb.h, ota.h, matter_adapter.h | Konfiguration och variantspecifika tjänster |

Regleruppgiften har en statisk stack på 6 KiB och kör ungefär var 50:e ms.
Mätningarna använder fasta arrayer. En statisk mutex skyddar tillstånd och
utgångar. Inga OneWire-transaktioner, NVS-skrivningar eller nätverksanrop
hålls inne i låset. När ett stopp eller en ändring kommer via USB eller webb
kan förgrundsuppgiften stänga en utgång direkt under samma lås.
Watchdog övervakar regleruppgiften. En blockerad webbserver ska därmed inte
starta om temperaturregleringen. Webb, JSON, uppstart och nätverksbibliotek
kan allokera minne. Den statiska minnesmodellen gäller reglerloopen.

## Välj bygge

Hämta artefakten för rätt variant under [Actions](https://github.com/nergnezor/golvvarme/actions).
Båda använder C++ och samma reglering med ESP-IDF. Kontrollera processorn och flashstorleken
med esptool före installation. Byggena förutsätter klassisk ESP32 med 4 MB flash.

* **standard** har webb, API och ArduinoOTA. Börja med denna.
* **matter** har webb, API och fem experimentella Matter-termostater i zonordning.
  Den använder en större app-partition utan OTA. Stöd i en viss hubb, tillgängligt RAM
  och parkoppling behöver verifieras. Använd ett isolerat testnät för utvecklingsbygget.

Kontrollera filerna med `sha256sum -c SHA256SUMS`. För en tom enhet används
`factory.bin` från adress 0 med rätt USB-port. Den innehåller även startprogram
och partitionstabell. Säkerhetskopiera befintligt innehåll före flashning.
`firmware.bin` är endast appen. Byt inte partitionstyp via OTA.
Räkna med att NVS kan innehålla gamla inställningar inklusive driftgodkännande
efter uppdatering. Stoppa därför utgångarna före uppdatering och håll alla
laster frånkopplade vid första start eller byte av variant.

## Signaler

| Funktion | GPIO |
|---|---|
| OneWire, extern matning | 4 |
| IN1–IN5 | 18, 19, 21, 22, 23 i ordning |
| IN6 valfri pump | 25 |

[Otronic OT2375-B18](https://www.otronic.nl/en/relay-module-5v-low-6-channel)
anges som 5 V. Kontrollera nivåanpassning, matning och inaktivt läge vid
reset och spänningsbortfall innan några laster ansluts. Utgångarna kan vara
högimpediva innan programmet startat. Ett gränssnitt som ger säkert frånslag
även då behövs. Lägg aldrig 5 V på ESP32:s GPIO. Behåll oberoende
temperaturbegränsning och verifiera flödesväg för pumpen. Fast elinstallation
hanteras av ett registrerat elinstallationsföretag.

## Konfigurera med USB

Skicka ett JSON-objekt per rad i 115200 baud med LF. Använd lokal terminal
utan loggning för hemligheter. Ingen Wi-Fi-anslutning krävs för givarprovet.

1. Skicka `{"cmd":"stop"}` och kontrollera `{"cmd":"status"}`.
   Kontrollera att armed är false och att storage och watchdog är true.
2. Identifiera givarna en i taget under sensors. Kopiera de 16 hextecknen i id
   i exakt den ordning som visas. Vid saknade värden, kontrollera även stabiliteten
   med alla fem kablar anslutna. Kloner kan ha avvikande scratchpad.
3. Ersätt platshållaren och upprepa för zon 1–5. Exempel på separata kommandon

```json
{"cmd":"zone","zone":1,"id":"GIVARENS_16_HEX","target":21,"offset":0,"enabled":true}
{"cmd":"name","zone":1,"name":"Rum 1"}
```

Börvärde 7–28 °C. Korrigering −3 till +3 °C räknas som referens minus råvärde.
Namn och kalibrering ändras i stoppat läge. Rumsnamn och inställningar sparas i NVS.
Ändra en adress genom att först frigöra den med id 0000000000000000.
En saknad eller felaktig givare stänger sin zon. Två godkända mätningar
krävs efter fel. En kortslutning kan slå ut hela bussen. Frånslag kan ge frysrisk.

4. Pumpen är extern från början. Låt IN6 vara fysiskt frånkopplad då.
   `{"cmd":"pump","managed":true,"seconds":180}` väljer pumpstyrning.
   Välj 30–900 s enligt ställdonens verkliga öppningstid.
   Pumpen begärs först när minst en ventil fått hela tiden. När sista sådana
   ventil stänger stoppas pumpen direkt. Detta är tidsstyrning utan flödesgivare.
5. Vid bänkprov med frånkopplade laster, verifiera logiknivåer och inaktivt läge.
   Först efter kontroll kan `{"cmd":"arm","confirm":"ACTIVE_LOW_VERIFIED"}` användas.
   Fem unika tilldelade givare med två giltiga avläsningar krävs.
   Verifiera varje kanal separat genom att ändra börvärde, simulera givaravbrott,
   starta om och kontrollera att rätt signal slås från. Kontrollera även att varje
   rum hör ihop med rätt fysisk ventil innan drift.
6. `{"cmd":"stop"}` stoppar samtliga styrda utgångar och sparar spärren.
   Kontrollera alltid svaret OK. Normal omstart återupptar tidigare godkänd drift
   efter nya mätningar. Watchdog-återställning, panik och brownout spärrar drift.

## Lokalt nät

I stoppat läge, skicka följande med egna värden. Enheten startar om.
Välj ett separat slumpmässigt administratörslösenord på 16–64 tecken.

```json
{"cmd":"wifi","ssid":"NÄTNAMN","psk":"WIFI-LÖSENORD","admin":"BYT-TILL-EGET-LÅNGT-LÖSENORD"}
```

Öppna IP-adressen som skrivs ut över USB och logga in som admin.
Standardbygget annonserar också golvvarme.local. HTTP Digest ger inte
transportkryptering. Använd endast ett betrott privat nät och ingen publik
portvidarebefordran. NVS är inte krypterad i dessa byggen.

* GET /api/status ger mätningar, styrsignaler, ålder i ms och nonce.
* POST /api/zone tar JSON som `{"zone":2,"target":20.5,"enabled":true}`.
  Använd samma autentisering samt rubriken X-Control med aktuell nonce.
* Standardbygget öppnar ArduinoOTA i tre minuter efter USB-kommandot
  `{"cmd":"ota"}` i stoppat läge med Wi-Fi. Använd administratörslösenordet.
  Uppdatera bara från betrodd dator. Ingen signaturverifiering av firmware ingår.
* Matter-bygget ger lokal parkopplingskod via `{"cmd":"pair"}` när Wi-Fi är
  anslutet och enheten ännu inte är parkopplad. Dela enheten från första
  ekosystemet till nästa. Kontrollera zonordningen. Vid givarfel kan Matter
  visa senaste temperaturen. Kontrollera alltid felstatus i lokala API:t.

## ROG 6 och lokal utveckling

`python3 rog6/monitor.py` läser status varje minut och sparar sju dygn i
rog6/history.sqlite. Ange FLOOR_HOST (IP-adress) och FLOOR_ADMIN i en privat
processmiljö. Inga tjänster installeras automatiskt. Klockslag i databasen
är Unix-sekunder. Skriptet loggar fel utan lösenord.

* Standardbygge med PlatformIO via `pio run -e esp32dev`.
* Matter med Arduino CLI via `bash build-matter.sh`.
* Testa reglering och pump via
  `g++ -std=c++11 test/control.cpp -o /tmp/golv-test && /tmp/golv-test`.
* Prova simulerade OneWire- och GPIO-drivrutiner via
  `g++ -std=c++11 -Itest/fakes test/drivers.cpp -o /tmp/golv-drivers && /tmp/golv-drivers`.
  Dessa två värdtester avbryter vid anrop till vanliga C++ new eller new[].
  De mäter inte ESP32:s drivrutiner eller faktisk stackförbrukning.

Lokala standardvärden kan anges i src/zones.local.h enligt src/zones.example.h.
NVS går före dessa värden. Publicera aldrig lokala filer eller privata byggbilder.

CI kör också test/long_run.cpp med 60 simulerade dygn och kontrollerar att
installationsbilden innehåller rätt partitioner och exakt samma app som firmware.bin.

## Ny ägare eller byte av router

Golvvärmen fungerar lokalt även utan router. Ingen app eller inloggning hos
föregående ägare behövs för reservnätet. En installatör måste först ställa
in det privata kortet enligt nedan.

1. Låt centralen vara på. Håll BOOT i fem sekunder och släpp. Håll inte
   knappen vid omstart. Tryck inte på EN.
2. Skanna första QR-koden på kortet för att ansluta till **Golvvarme-reserv**.
   Välj att stanna ansluten även om mobilen varnar för att internet saknas.
3. Skanna andra QR-koden eller öppna http://192.168.4.1 på mobilen.
   Justera temperaturerna direkt eller välj **Byt hemnätverk**.
4. Ange namnet och lösenordet till det nya hemnätet på 2,4 GHz. Välj ett
   nytt separat lösenord till golvvärmen, 16–64 tecken. Användarnamnet är admin.
   Vänta på bekräftelsen. Vid kanalbyte kan mobilen behöva återanslutas till
   reservnätet. Det nya nätet sparas först efter att ESP32 fått en IP-adress.
5. Anslut mobilen till hemnätet och öppna adressen som visas. Stäng reservnätet
   med BOOT i fem sekunder. Det stängs också efter 15 minuter.

Den som har kortet och åtkomst till det aktiva reservnätet kan ändra temperatur,
Wi-Fi och administratörslösenord. Håll kortet privat. Reservnätet tillåter en
mobil åt gången. Använd ett annat subnät än 192.168.4.0/24 i hemnätet.
Installationssidan använder HTTP på det lösenordsskyddade reservnätet.
Inga givare, kalibreringar eller driftgodkännanden återställs av nätbytet.
**Vid ägarbyte** behöver tidigare Matter-kopplingar, behörigheter i Google Home
och SmartThings samt eventuell extern övervakning hanteras separat.
Byt även reservnyckeln om det gamla kortet kan finnas kvar hos någon annan.

### Engångsinstallation av kortet

Efter firmwareuppdatering, med ordinarie Wi-Fi redan konfigurerat, kör från en
dator med Python, pyserial och qrcode. Stäng andra serieprogram och välj rätt
USB-port. Öppning av USB-porten kan starta om ESP32. Gör detta i serviceläge.

```sh
python3 tools/owner_card.py /dev/ttyUSB0 ~/golvvarme-kort.html
```

Verktyget skapar ett slumpmässigt lösenord, skickar det lokalt över USB och
skapar ett privat A5-kort utanför repot. Skriv ut kortet, provskanna båda
koderna och förvara det vid centralen. Verktyget ersätter befintlig reservnyckel.
Vid behov kan nätet öppnas eller stängas från USB med
`{"cmd":"reserve","on":true}` eller `{"cmd":"reserve","on":false}`.
Om Wi-Fi-radion är ur funktion finns USB-kommandona fortfarande kvar.

### Uppdatera standardversionen

En push uppdaterar aldrig automatiskt en installerad central. Använd bara
en betrodd standardartefakt från rätt commit. Packa upp den i en egen katalog.
Använd Espressifs espota.py från Arduino-ESP32 4.0.0, som frågar efter
lösenord utan att du behöver lägga det på kommandoraden.

1. Planera ett värmeavbrott. Stoppa via USB med `{"cmd":"stop"}`, kontrollera
   OK, alla utgångar och `{"cmd":"status"}`. Öppna med `{"cmd":"ota"}`.
2. Kör inom tre minuter, med rätt adress och lokala sökvägar

```sh
python3 tools/update.py 192.168.4.1 /sökväg/standard /sökväg/espota.py
```

Använd enhetens LAN-adress om du uppdaterar via hemnätet. Första gången
behövs hemnätet eller USB eftersom äldre firmware saknar reservnätet.
Verktyget kontrollerar checksummor, layout, variant och stoppstatus innan
det skickar firmware.bin. Checksummorna verifierar inte vem som gjort bygget.
Efter omstart, verifiera givare, spärr och utgångar enligt USB-avsnittet
innan du godkänner drift igen. Matter-varianten uppdateras via USB.

## Parkoppla från webben (Matter-varianten)

Anslut till samma betrodda hemnät som centralen och stäng reservnätet.
Logga in som admin på centralens IP-adress och välj **Matter**. Direktvägen är
`/matter`. Tryck **Visa parkopplingskod**. Om parkopplingen har stängts
öppnar knappen ett nytt femminutersfönster via hemnätet för en oparad enhet.
Skanna med Google Home eller SmartThings från en annan skärm eller mata in
siffrorna på samma mobil. Vid omstart skapas nya startuppgifter.
Koden döljs efter två minuter eller när sidan hamnar i bakgrunden.
Att dölja koden stänger inte ett redan öppet Matter-fönster.

Efter första parkopplingen används den anslutna appens funktion för att dela
enheten med nästa ekosystem. Enheten kan visa att den har en registrerad
styrenhet, men kan inte garantera att en viss app är online.
Det går inte att fabriksåterställa eller ta bort parkopplingar från denna sida.
Google Home och SmartThings kan kräva utvecklarregistrering för testprodukter.

QR-renderaren qrcode-generator 1.4.4 (MIT) kontrolleras mot en fast checksumma
och byggs in med licenstext i Matter-bygget. Webbläsaren skapar bilden lokalt.
Koder finns endast i svar på ett autentiserat knapptryck och via USB-kommandot
pair, aldrig i vanliga statusanrop. HTTP saknar transportkryptering.
