# OLED + Matter med återkallbar servicelänk

Öppna **Visa OLED-skärmen live** på startsidan. Bilden visar den senaste bildbuffert som skickats till skärmen med lyckad I²C-överföring. Vyn hämtar en bild per sekund medan panelen och fliken syns. Vid utebliven bild visas ett fel. Den kan inte avgöra om själva panelen lyser.

Den privata länken från oled-migration fungerar även efter uppdatering till denna version. Den ger åtkomst till zoner, Matter-parkoppling och firmware utan knapp eller tidsgräns. Hantera länken via den vanliga inloggade startsidan under Servicelänk. Den gäller tills du återkallar eller ersätter den. Dela den inte. HTTP är okrypterat. Använd endast ett betrott lokalt nät. Vid ändrad adress ska länken bara användas efter att enheten har identifierats.

# OLED + Matter med webbuppdatering

Den här grenen kombinerar planritningen på OLED med Matter. Använd **bara**
artefakten golvvarme-oled-matter från denna gren. Den har två app-partitioner
på 1 984 KiB och kräver en klassisk ESP32 med 4 MiB flash.
Webbuppdateraren i esp32dev-oled kan inte installera den första versionen.

* Koppla bort laster, stoppa styrningen och verifiera stoppet. Spara en privat
  säkerhetskopia inklusive kalibrering, rumsnamn och nätverksinställningar.
  Räkna med att NVS kan raderas. Kontrollera flashstorlek och kortets identitet.
* Första installation vid byte av partitionstabell görs med factory.bin över
  USB vid adress 0. Den befintliga mindre OLED-partitionen räcker inte.
* Använd USB-konfigurationen nedan om nätverksuppgifterna saknas. Öppna
  centralens LAN-adress och logga in. Välj Matter eller gå till /matter.
  Tryck på Visa parkopplingskod och ange siffrorna i appen på samma mobil,
  eller skanna QR-bilden på en annan skärm. Efter anslutning delas enheten
  till nästa app från den första. Testprodukter kan kräva utvecklarkonto.
* Nästa uppdatering kan installeras med firmware.bin för OLED + Matter
  via Uppdatera firmware när styrningen är stoppad. Installera aldrig en
  fil för standard, gamla OLED eller enbart Matter. Koden förutsätter ett
  privat betrott LAN. HTTP saknar transportkryptering.
* Bygg med bash build-matter.sh oled. QR-biblioteket byggs in lokalt.
  Den här grenen utgår från er/oled och saknar main-grenens reservnät.
  Behåll GPIO 27 för givarna och GPIO 5/4 för OLED. Prova på bänk först.

## Ursprunglig dokumentation för er/oled

Nedan gäller anvisningarna för de äldre varianterna. Vid skillnader gäller
anvisningarna ovan för OLED + Matter.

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

## Utvecklingskort med OLED

Bygg med `pio run -e esp32dev-oled`. Den här varianten har samma webbgränssnitt
som standardbygget med extra stöd för planritning och uppdatering via webben.
Använd alltid OLED-varianten vid OTA.

* SSD1306 128×64 använder GPIO 5 för SDA och GPIO 4 för SCL på adress 0x3C.
* **Anslut DS18B20 till GPIO 27 på OLED-kortet.** Reläerna har samma GPIO som i standardbygget.
* När aktuell och önskad temperatur skiljer sig vid en decimals precision
  visas aktuell temperatur överst och börvärdet på ljus botten under.
  Zon 4 ligger i korridoren och trappan syns nere till höger.
  Båda använder samma stora siffror. Om flera zoner delar rum växlar
  visningen mellan de två värdena i hela grader.
  I grafvyn står börvärdet till höger. Vid samma temperatur visas ett enda
  stort värde i hela grader. Saknad mätning visas som två streck. Under
  **Placera zoner på OLED-skärmen** kan du flytta zonerna och spara
  placeringen på kortet. Placeringen styr inte vilken ventil som öppnas.
  Tre mjuka värmevågor stiger inom varje aktivt rum under en cykel på
  4,8 sekunder. Väggar och temperaturer står stilla.
* Grafvyn visar alla fem temperaturkurvor i en gemensam graf.
  Kurvorna är förskjutna i höjdled från zon 1 överst till zon 5 nederst.
  Alla kurvor använder samma temperaturskala.
  Under varje kurva visas aktuell temperatur avrundad till hela grader.
  Avrundningen gäller bara siffrorna på skärmen.
  Bilden är vriden 90° moturs från liggande läge.
* En ram med rundade hörn runt zonens kurva betyder att kortet har aktiverat
  zonens ventil och eventuell styrd pump. Lågorna rör sig i ramens nedre
  hörn. Kortet mäter inte vattenflödet.
  I DEMO visas ramen när temperaturen
  ligger minst 0,5 °C under börvärdet. Demot påverkar inga utgångar.
* Med riktiga givare sparar kortet 64 värden per zon och tidsintervall i RAM.
  Punkten längst till höger visar det senaste värdet. Ett avbrott vid
  provtagningen ger ett glapp i kurvan. Vid omstart börjar historiken om.
  `--` betyder att ett giltigt mätvärde saknas.

Tryck kort på BOOT för att växla mellan planen och veckografen.
Hussymbolen visar att nästa tryck tar dig tillbaka till planen.
Aktuellt intervall står bredvid driftläget. Rutan uppe till höger visar
vad nästa tryck gör. `BOOT > 7D` betyder att nästa tryck visar sju dygn.
Rutan byter färg när knappen är nedtryckt. Håller du inne knappen i minst
en sekund behåller du intervallet. EN startar om kortet med planen.
Släpp BOOT före omstart så att kortet startar programmet.

### Egen planritning

Kopiera `src/plan.example.h` till `src/plan.local.h` för att byta ut
exempelritningen. Git ignorerar den lokala filen. Väggarna är horisontella
eller vertikala linjer mellan två punkter på skärmen. X går från 0 till 63
och Y från 8 till 127. Ange den minsta koordinaten först.
Ange också `rooms` som rektanglar med vänsterkant, överkant, högerkant
och nederkant på väggarnas koordinater. Markörens mittpunkt avgör vilket
rum som animeras. Vågorna stannar innanför rektangeln även vid dörröppningar.
Den byggda filen innehåller ritningen. Dela den bara med betrodda mottagare.

### Uppdatera OLED-kortet via Wi-Fi

Installera första versionen med webbstöd via USB. Bygg sedan med
`pio run -e esp32dev-oled`. Använd ett betrott lokalt nätverk.
HTTP är okrypterat. Kontrollen av variant och filintegritet bekräftar
inte vem som skapade filen.

1. Kontrollera att regleringen är stoppad. Skicka vid behov `{"cmd":"stop"}`
   via USB. Låt matningen vara ansluten under hela uppdateringen.
2. Öppna **Uppdatera firmware** på kortets webbsida. Välj
   `.pio/build/esp32dev-oled/firmware.bin` och tryck på **Installera**.
3. Vänta tills kortet startat om och webbsidan bekräftar versionen.
   Kontrollera status innan du godkänner drift via USB.

Du kan även köra `python3 tools/oled_update.py KORTETS_IP` i projektmappen.
Lägg till `--check` för att kontrollera filen och kortets status utan att
installera. Verktyget läser lösenordet från `~/.config/golvvarme/admin`
om filen finns och frågar annars efter det.

## Simulerade temperaturer

Skicka `{"cmd":"demo","enabled":true}` via USB i stoppat läge. Kortet sparar
inställningen. Stäng av med `{"cmd":"demo","enabled":false}`.
Demot visas bara när regleringen är spärrad, inga givare upptäcks och ingen
zon har en givaradress. Regleringen och fältet `c` i `/api/status` använder
alltid riktiga mätvärden. Fälten `shown` och `heating` följer visningsläget.

Webben visar två svartvita vektorbilder bredvid varandra på OLED-modellen.
Planritningen har aktuella temperaturer i vitt och avvikande börvärden
på vit botten. Värmevågorna animeras lokalt i webbläsaren.
Veckokurvorna använder hela radhöjden med gemensam skala.
Tryck på **Visa enbart kurvor i veckovyn** för att dölja siffrorna.
Veckovyn använder samma historik som skärmen. `/api/week` ger fem rader
med 64 värden per rad (float32 little endian, NaN för saknade värden).
Sidan frågar efter status var tredje sekund när fliken är synlig.

Plus och minus ändrar börvärdet med 0,5 °C. Skriv ett värde för att justera
i steg om 0,1 °C. Sätt alla sparar samma börvärde utan att aktivera en zon.

OLED-skärmen visar DEMO när temperaturerna är simulerade. Den räknar om
demokurvorna varje minut och har fast kontrast 127.

Kurvorna beräknas från kortets drifttid och börjar om vid omstart.
`GET /api/demo` ger 169 timvärden per zon i tiondels grader, äldst först.

## Signaler

| Funktion | GPIO |
|---|---|
| OneWire, extern matning | 4 (OLED 27) |
| IN1–IN5 | 18, 19, 21, 22, 23 i ordning |
| IN6 valfri pump | 25 |

[Bänkprov och mätprotokoll för sex reläer](RELATEST.md)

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
