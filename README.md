# ESP32-S3 xLights-controller

Een eenvoudige wifi-controller voor één uitgang met 12V-WS2811 RGB-pixels.
xLights stuurt de pixels via DDP; de firmware gebruikt Arduino en de
Adafruit NeoPixel-library. E1.31 en Art-Net zijn nog niet geïmplementeerd.

## Benodigd

- ESP32-S3-DevKitC-1, USB-kabel en PlatformIO in VS Code.
- Een 12V-voeding passend bij de **werkelijke maximale stroom** van jouw pixels.
- Een geschikte 5V-voeding voor de ESP32 en een 5V-logiclevelbuffer,
  bijvoorbeeld een 74AHCT125. Controleer de specificaties van jouw pixels:
  een 12V-voedingsspanning betekent niet dat hun data-ingang 12V verdraagt.
- Een weerstand van 300–500 ohm in de datalijn, dicht bij de eerste pixel,
  en een elco van 500–1000 µF over de ledvoeding bij de pixels, geschikt
  voor minimaal 16V (bij voorkeur 25V). Let op de polariteit.

## Aansluiten

Werk spanningsloos; sluit nooit 12V aan op een ESP32-pin of de 5V-buffer.

1. Sluit de pixels aan op hun eigen 12V-voeding volgens de markeringen.
   Kies kabels, connectoren en zekeringen passend bij de stroom; voed lange
   strengen zo nodig op meerdere punten. Meet en volg de pixelspecificaties.
2. Verbind de massa (GND) van de 12V-voeding, de ESP32 en de buffer met elkaar.
   Gebruik een geschikte aparte 5V-voeding voor de buffer; voed de ESP32 via
   USB of een geschikte geregelde 5V-voeding volgens de boarddocumentatie.
3. Voed de 74AHCT125 met 5V en GND. Verbind GPIO4 met een ingang, zet de
   bijbehorende `/OE` laag en verbind de uitgang via de weerstand met **DIN**
   van de eerste pixel. Gebruik geen bidirectionele MOSFET-I²C-levelshifter.
4. Houd de datakabel kort. Sluit de datalijn niet aan of af onder spanning.
   Schakel de pixelvoeding in vóór de controller en de controller uit vóór de
   pixelvoeding om ongewenste voeding via de datalijn te vermijden.

## Instellen en uploaden

1. Kopieer `include/secrets.example.h` naar `include/secrets.h` en vul je
   wifi-naam en wachtwoord in. Wil je OTA gebruiken, stel dan ook een uniek
   `OTA_PASSWORD` van minimaal 12 tekens in. Dit bestand staat in `.gitignore`;
   deel het niet. De ESP32-S3 gebruikt 2,4GHz-wifi.
2. Stel in `include/config.h` het aantal **afzonderlijk aanstuurbare pixels**
   en de vrije data-GPIO in. De standaard is 50 pixels op GPIO4; 50 is alleen
   een voorbeeld. Controleer dat de GPIO beschikbaar is op jouw specifieke bord.
   Als kleuren verwisseld zijn, pas `NEO_GRB` aan naar de kleurvolgorde van je
   pixels, bijvoorbeeld `NEO_RGB`.
   Stel ook `wifiHostname` in: dit is de apparaatnaam die de ESP32 bij de
   router aanmeldt, niet de naam van je wifi-netwerk. Gebruik per controller
   een unieke naam van 1–31 letters, cijfers of koppeltekens, zonder
   koppelteken aan het begin of einde. De router bepaalt of hij de naam toont.
3. Open de projectmap in PlatformIO en kies **Build** en vervolgens **Upload**.
   Open de seriële monitor op 115200 baud en stuur `log info` om statusmeldingen,
   waaronder het IP-adres bij de volgende wifi-verbinding, te zien. Je kunt het
   IP-adres ook in je router opzoeken en daar bij voorkeur via DHCP reserveren.
   Zonder `secrets.h` stopt de build met een foutmelding.

## Firmware bijwerken via wifi (OTA)

De eerste upload gebeurt via USB: de huidige firmware op de ESP32 moet immers
eerst OTA ondersteunen. Heb je al een `secrets.h`, voeg dan `OTA_PASSWORD`
toe. Zonder wachtwoord van minimaal 12 tekens blijft OTA uit, maar werkt DDP
nog steeds. Upload de aangepaste firmware eerst via USB.

Daarna kun je vanaf een vertrouwde computer op hetzelfde netwerk in VS Code:

1. Het IP-adres van de ESP32 opzoeken in de router of via INFO-logging in de
   seriële monitor tijdens de wifi-verbinding.
2. Kies **Terminal > Run Task... > ESP32: firmware uploaden via OTA**.
   Vul in de terminal het IP-adres en het **eerder ingestelde** OTA-wachtwoord
   in; het wachtwoord wordt niet getoond. De taak bouwt en uploadt de firmware.
   Dit werkt met bash op macOS en Linux en vereist PlatformIO voor VS Code.
   De USB-omgeving blijft de standaard. Voor OTA bouwt PlatformIO een aparte
   firmwareversie.
3. Tijdens het ontvangen van de firmware vult een groene balk zich vanaf de
   eerste pixel. Aan het einde start de ESP32 opnieuw op; bij een fout worden
   de laatst ontvangen DDP-kleuren hersteld. De balk is bewust gedimd en de
   groene intensiteit is instelbaar met `otaProgressGreen` in `include/config.h`.
   Laat de ESP32 en pixelvoeding tijdens de update ingeschakeld.

Je kunt ook handmatig uploaden vanuit een PlatformIO-terminal op macOS/Linux.
Voer het **eerder ingestelde** OTA-wachtwoord onzichtbaar in. Gebruik voor
eenvoudige shellverwerking bij voorkeur een willekeurig wachtwoord met alleen
letters en cijfers:

   ```sh
   read -rs OTA_PASSWORD
   echo
   export PLATFORMIO_UPLOAD_FLAGS="--auth=$OTA_PASSWORD"
   pio run -e esp32-s3-ota -t upload --upload-port 192.168.1.123
   unset OTA_PASSWORD PLATFORMIO_UPLOAD_FLAGS
   ```

Vervang het voorbeeld-IP door dat van de ESP32; `pio` moet beschikbaar zijn.

OTA vereist bereikbaarheid van UDP-poort 3232 op de ESP32 en een TCP-verbinding
van de ESP32 terug naar de computer op een door PlatformIO gekozen poort;
controleer zo nodig de firewall. OTA herstelt na wifi-herverbinding. Als de
update wordt onderbroken, probeer opnieuw; houd USB beschikbaar voor herstel.

**Beveiliging:** ArduinoOTA gebruikt wachtwoordauthenticatie, maar versleutelt
de firmwareoverdracht niet en biedt geen bescherming tegen afluisteren of
offline wachtwoordraden. Gebruik een sterk, uniek wachtwoord en alleen een
vertrouwd, afgeschermd netwerk. De firmware bevat de wifi- en OTA-gegevens:
deel geen firmwarebestanden. Het OTA-wachtwoord kan lokaal zichtbaar zijn
voor andere processen en bij verbose-builds in uitvoer terechtkomen; deel geen
logs en gebruik geen verbose-modus voor OTA. Gebruik geen netwerk dat je
niet vertrouwt.

## xLights

1. Voeg op het tabblad Controllers een Ethernet-controller toe met protocol
   **DDP** en het IP-adres uit de seriële monitor. Gebruik unicast.
   Je kunt ook **Discover** gebruiken: de ESP32 beantwoordt DDP-discovery
   met zijn IP-adres en geconfigureerde pixelaantal. Upload eerst deze firmware.
   Discovery gebruikt UDP-broadcast en werkt mogelijk niet tussen subnetten
   of bij wifi-clientisolatie; voeg dan de controller handmatig toe.
2. Stel het aantal kanalen in op drie per pixel (bij 50 pixels: 150).
   Laat de controllerdata bij kanaal 1 beginnen; de DDP-byteoffset begint bij 0.
3. Koppel een RGB-model met hetzelfde aantal pixels aan de controller en zet
   **Output to Lights** aan. Test eerst met lage helderheid en weinig pixels.

## Seriële logging

De applicatie logt op 115200 baud met tijd sinds opstarten en niveau: TRACE,
DEBUG, INFO, WARNING of ERROR. Het ingestelde niveau toont ook alle hogere
niveaus. Standaard is dit WARNING; verander `config::logLevel` in
`include/config.h` en upload opnieuw voor een andere standaard.

Stuur in de seriële monitor een commando met een regelafsluiting (LF of CRLF):

- `log` toont het huidige niveau.
- `log trace`, `log debug`, `log info`, `log warning` of `log error` wijzigt
  het niveau tijdelijk. Hoofdletters zijn ook toegestaan.

Het commando geeft altijd een bevestiging; na herstart geldt weer de
geconfigureerde standaard. TRACE logt ieder DDP-pakket en kan de
verversingssnelheid sterk verlagen. Ook DEBUG kan invloed hebben op timing.
Tijdens een OTA-overdracht kunnen commando's pas na de overdracht worden
verwerkt. Meldingen van het Arduino-framework hebben hun eigen loginstellingen
en vallen niet onder dit applicatielogniveau.

## Code-indeling

- `src/main.cpp`: opstarten, wifi en het aanroepen van de onderdelen.
- `src/pixel_output.*`: RGB-buffer, led-uitvoer en OTA-voortgangsbalk.
- `src/ddp_receiver.*`: ontvangen van DDP-pakketten; de decoder staat in
  `include/ddp.h`.
- `src/ota_service.*`: ArduinoOTA en de bijbehorende meldingen.
- `include/logger.h` en `src/logger.cpp`: niveaus en seriële commando's.

## Gedrag en beperkingen

- DDP UDP-poort 4048; RGB 8-bit, ID 1 of 255. Deelberichten worden met
  byteoffsets samengevoegd en pas bij de DDP-push getoond. Niet-ondersteunde
  pakketten worden geteld in de seriële monitor. Discovery ondersteunt DDP
  status- en configuratievragen; configuratie wijzigen via DDP, timecode,
  RGBW en andere protocollen zijn niet geïmplementeerd.
- De laatste kleuren blijven staan bij verlies van data of wifi; er is geen
  automatische uitschakeling of stroombegrenzing. Dimensioneer de voeding op
  volledig wit en gebruik deze basis niet als veiligheidsvoorziening.
- DDP gebruikt UDP: pakketten kunnen verloren gaan of verkeerd aankomen; er is
  geen gegarandeerde aflevering. Grote aantallen pixels beperken de
  verversingssnelheid en vereisen meer geheugen en voedingscapaciteit.
- Alleen gebruiken op een vertrouwd, afgeschermd netwerk: DDP heeft geen
  authenticatie. Iedereen op het netwerk kan de leds aansturen.

Bronnen: [DDP-specificatie](http://www.3waylabs.com/ddp/),
[Adafruit aansluitadviezen](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices),
[xLights-controllerhandleiding](https://manual.xlights.org/chapters/chapter-four-set-up/lighting-networks).
