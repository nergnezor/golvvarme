# Experimentell mellanfirmware för OLED

Endast för stoppat testkort med 4 MiB och den gamla OLED-layouten. Ingen värmereglering under service. Ej hårdvarutestad. Använd stabil ström, säkerhetskopia och förbered USB-återställning före installation. Tabellbytet är inte atomärt. Ett avbrott kan slå ut både start och webbåtkomst. Vid spärr kan USB behövas även för att återgå.

1. Installera bridge.bin i befintliga OLED-webben. Detta byter bara program.
2. Följ webbsidan. Om app1 körs behöver samma fil installeras igen så att app0 körs.
3. Först efter separat bekräftelse ersätts partitionstabellen. NVS och OTA-data behåller sina adresser. Tom SPIFFS tas i anspråk.
4. Efter omstart och verifierad ny tabell väljer du firmware.bin från oled-matter-web. Använd aldrig factory.bin i webbformuläret.

Vid fel, bryt inte strömmen. Kontrollera med USB. Vid trasig tabell krävs seriell återställning med rätt komplett OLED-avbild och eventuell återläsning av inställningar.

Bygg endast esp32dev-oled enligt .github/workflows/esp32.yml. Testerna jämför tabeller och modellerar delskrivningar. De provar inte verklig flash eller bootloader.

## Servicelänk utan tidsgräns

Installera denna bridge.bin med ordinarie inloggning. På startsidan väljer administratören Servicelänk och Skapa ny länk. Kopiera hela länken och öppna den i önskad webbläsare. Den fungerar efter omstart utan lösenord eller knapptryck. Den ger status och rätt att uppdatera, inklusive tabellbyte efter separat bekräftelse i webben. Länken är en hemlighet. Använd bara betrott lokalt nät eftersom HTTP är okrypterat. Öppna ingen publik port.

Återkalla från den inloggade startsidan. Ny länk ersätter den gamla. Samma länk fortsätter att fungera i oled-matter-service. Lösenordet ändras aldrig.
