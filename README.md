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
   wifi-naam en wachtwoord in. Dit bestand staat in `.gitignore`; deel het niet.
   De ESP32-S3 gebruikt 2,4GHz-wifi.
2. Stel in `include/config.h` het aantal **afzonderlijk aanstuurbare pixels**
   en de vrije data-GPIO in. De standaard is 50 pixels op GPIO4; 50 is alleen
   een voorbeeld. Controleer dat de GPIO beschikbaar is op jouw specifieke bord.
   Als kleuren verwisseld zijn, pas `NEO_GRB` aan naar de kleurvolgorde van je
   pixels, bijvoorbeeld `NEO_RGB`.
3. Open de projectmap in PlatformIO en kies **Build** en vervolgens **Upload**.
   Open de seriële monitor op 115200 baud. Het verkregen IP-adres verschijnt
   zodra wifi en de DDP-poort actief zijn. Reserveer bij voorkeur dit adres
   via DHCP in je router. Zonder `secrets.h` stopt de build met een foutmelding.

## xLights

1. Voeg op het tabblad Controllers een Ethernet-controller toe met protocol
   **DDP** en het IP-adres uit de seriële monitor. Gebruik unicast.
2. Stel het aantal kanalen in op drie per pixel (bij 50 pixels: 150).
   Laat de controllerdata bij kanaal 1 beginnen; de DDP-byteoffset begint bij 0.
3. Koppel een RGB-model met hetzelfde aantal pixels aan de controller en zet
   **Output to Lights** aan. Test eerst met lage helderheid en weinig pixels.

## Gedrag en beperkingen

- DDP UDP-poort 4048; RGB 8-bit, ID 1 of 255. Deelberichten worden met
  byteoffsets samengevoegd en pas bij de DDP-push getoond. Niet-ondersteunde
  pakketten worden geteld in de seriële monitor. Timecode, discovery,
  configuratie via DDP, RGBW en andere protocollen zijn niet geïmplementeerd.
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
