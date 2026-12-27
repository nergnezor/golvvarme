# SmartThings Edge för fem värmezoner

Experimentell drivrutin för fysisk SmartThings-hubb. Profilen innehåller fem komponenter i en enhet. Den visar temperaturer och börvärden. Telefonens detaljvy kan variera. Den skapar inga separata enhetskort. Använd webbgränssnittet för att aktivera eller stänga av en zon.

## Innan du byter

Kontrollera att rätt hubb och golvvärmeenhet är valda. Spara namnet på nuvarande drivrutin och aktuella börvärden. Fingeravtrycket är generiskt för Matter-termostater. Välj endast golvvärmen. Installera aldrig på en annan termostat. Vid annat antal än fem termostatändpunkter blockeras rapportering och styrning. Mappningen förutsätter stigande ändpunktsnummer i samma ordning som webbzonerna.

## Installation med SmartThings CLI

Logga in med ägarkontot i SmartThings CLI. Använd en privat Edge-kanal som din hubb är ansluten till. Om kanalen saknas kan du använda smartthings edge:channels:create och smartthings edge:channels:enroll.

    smartthings edge:drivers:package --upload golvvarme-edge.zip --install
    smartthings edge:drivers:switch

Välj golvvärmen och Golvvarme fem zoner. Behåll Matter-parkopplingen. Paketet installeras på hubben. Lägg aldrig zip-filen på ESP32.

## Kontroll och återgång

Kontrollera alla fem börvärden mot webben med regleringen stoppad. Ändra ett börvärde i taget med 0,5 °C, kontrollera vilken zon som ändras och återställ värdet. Giltigt intervall är 7–28 °C. Inga simulerade temperaturer skickas till Matter. Uteblivna givarmätningar kan ge kvarstående äldre värden i appen. Vid fel, använd smartthings edge:drivers:switch för att välja tidigare drivrutin.

Testa från denna katalog med lua test.lua. Bygg om med smartthings edge:drivers:package --build-only golvvarme-edge.zip driver. Testerna använder simulerad Matter-kommunikation. Installation och appvisning behöver verifieras på hubben.
