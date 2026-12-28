# Bänkprov · Otronic OT2375-B18 / AA027

Datum __________  Kortrevision __________  Mätare __________

**Endast fristående lågspänningsprov.** Lämna samtliga skruvplintar COM, NO och NC tomma.
Håll ESP32, pump, ställdon, transformator och den gamla anläggningen helt separerade från reläkortet.
Avbryt vid oklar märkning, värme, lukt, fladdrande reläer eller oväntade tillslag.

## Förbered nu

- [ ] Ta fram multimeter, isolerade mätspetsar, isolerad bygel och en reglerad extern 5 V DC-källa med strömbegränsning. Kontrollera polariteten. Använd aldrig en lös nätspänningsanslutning.
- [ ] Svart kabel i mätarens COM, röd i V/Ω. Välj V⎓, auto eller 20 V. Använd inte strömläget.
- [ ] Om du vill kontrollera ESP32 separat, mata enbart via USB och mät mellan GND och 3V3. Förväntat cirka 3,3 V. Uppmätt ______ V.
- [ ] Kontrollera att regleringen är spärrad. Vid spärrad start kan GPIO vara högimpediva. Ingen bestämd vilospänning kan förutsättas. Demovisning aktiverar inga reläer.

## När modulen kommer

1. Kontrollera artikelnummer och märkning på själva kortet. Identifiera matning och signaljord. Om flera matningsanslutningar eller byglar finns, bekräfta deras funktion innan matning. Gissa inte stiftordningen.
2. Anslut med matningen avstängd. Mata sedan bara reläkortet med 5 V DC. Svart spets på GND, röd på matningens plus. Uppmätt ______ V. Kontrollera att alla reläer förblir frånslagna.
3. Behåll svart spets på signaljord. Mät varje obelastad IN mot signaljord. Skriv in värdena. **Ingen mätning här godkänner direktanslutning till ESP32.**
4. Om ingångsmärkningen är klar och matningen korrekt, koppla tillfälligt en enda IN till signaljord med en isolerad bygel. Kontrollera att motsvarande LED tänds och reläet klickar. Ta bort bygeln. Reläet ska släppa och LED slockna. Upprepa för varje kanal. Brygga aldrig matningsplus till jord.
5. Kontrollera separat med all matning urkopplad att COM–NO är öppet och COM–NC slutet i vila. Använd kontinuitetsläge endast på spänningslösa kretsar. Klick och LED bevisar inte att kontakten fungerar under last.

| Ingång | GPIO i firmware | Funktion | V i vila | Endast rätt relä drar | Släpper | Vilokontakt OK |
|---|---:|---|---|---|---|---|
| IN1 | 18 | Zon 1 | | | | |
| IN2 | 19 | Zon 2 | | | | |
| IN3 | 21 | Zon 3 | | | | |
| IN4 | 22 | Zon 4 | | | | |
| IN5 | 23 | Zon 5 | | | | |
| IN6 | 25 | Reserv vid extern pump | | | | |

## Före sammankoppling

[Otronic](https://www.otronic.nl/en/relay-module-5v-low-6-channel) anger aktiv låg styrning och extern 5 V-matning. Ingångsström och säkra trösklar för 3,3 V saknas på produktsidan.
[Espressif](https://docs.espressif.com/projects/esp-faq/en/latest/hardware-related/hardware-design.html) anger 3,6 V som övre gräns för GPIO. En multimeter kan missa korta pulser.

Möjlig lösning att utvärdera är en icke-inverterande buffert med öppen drain, exempelvis [TI SN74LVC07A](https://www.ti.com/product/SN74LVC07A), med ingångar dragna till 3,3 V för inaktiv nivå. Kontrollera först kortrevision, ingångsström per kanal och totalt, jordning och beteende när bara en sida har ström. Ingen koppling är verifierad ännu.

- [ ] Med lasterna fortfarande frånkopplade, verifiera säkert frånslag vid reset, uppstart i båda matningsordningarna och strömavbrott. Kontrollera korta pulser med oscilloskop eller logikanalysator med lämplig spänningstålighet.
- [ ] Kontrollera verklig kontaktväxling med en separat lågspänningsindikator innan ställdon ansluts. Lämna IN6 frånkopplad vid extern pump.
- [ ] Verifiera separat transformatorns och ställdonens märkdata, temperaturbegränsning och pumpens flödesväg före drift. Bänkprovet räcker inte för driftsättning.
