# ESP32-S3 xLights-controller

Een eenvoudige wifi-controller voor maximaal vier uitgangen met 12V-WS2811 RGB-pixels.
xLights stuurt de pixels via DDP; de firmware gebruikt Arduino, de ESP32-RMT-
driver en de kleurinstellingen van Adafruit NeoPixel. E1.31 en Art-Net zijn
nog niet geïmplementeerd.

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
3. Voed de 74AHCT125 met 5V en GND. Verbind iedere gebruikte ESP32-data-GPIO
   met een eigen bufferingang, zet de bijbehorende `/OE` laag en verbind elke
   uitgang via een eigen weerstand met **DIN** van de bijbehorende eerste pixel.
   Gebruik geen bidirectionele MOSFET-I²C-levelshifter.
4. Houd de datakabel kort. Sluit de datalijn niet aan of af onder spanning.
   Schakel de pixelvoeding in vóór de controller en de controller uit vóór de
   pixelvoeding om ongewenste voeding via de datalijn te vermijden.

## Instellen en uploaden

1. Kopieer `include/secrets.example.h` naar `include/secrets.h` en vul je
   wifi-naam en wachtwoord in. Wil je OTA gebruiken, stel dan ook een uniek
   `OTA_PASSWORD` van minimaal 12 tekens in. Deze waarden worden bij de
   eerste start als netwerkstandaard opgeslagen en zijn daarna via de
   webinterface te wijzigen. Het bestand staat in `.gitignore`; deel het niet.
   De ESP32-S3 gebruikt 2,4GHz-wifi.
2. De waarden in `include/config.h` zijn de **standaardinstellingen**. Bij de
   eerste start worden ze opgeslagen; daarna kun je ze via de webinterface of
   de seriële monitor aanpassen. Controleer dat de data-GPIO beschikbaar is op
   jouw specifieke bord.
3. Open de projectmap in PlatformIO en kies **Build** en vervolgens **Upload**.
   Open de seriële monitor op 115200 baud en stuur `log info` om statusmeldingen,
   waaronder het IP-adres bij de volgende wifi-verbinding, te zien. Je kunt het
   IP-adres ook in je router opzoeken en daar bij voorkeur via DHCP reserveren.
   Zonder `secrets.h` stopt de build met een foutmelding.

## Configureren via de webinterface

1. Verbind de computer of telefoon met hetzelfde vertrouwde netwerk als de
   ESP32. Zoek het IP-adres van de ESP32 op in je router of in de seriële
   INFO-meldingen en open `http://<IP-adres>/` in een browser.
2. Onder **Controller** stel je de hostname, vier uitgangen, GPIO's,
   pixelaantallen, kleurvolgorde, OTA-voortgang en logniveau in. De getoonde
   DDP-kanaalbereiken horen bij de huidige opgeslagen instellingen; na
   wijzigingen zie je de nieuwe bereiken na de herstart.
3. Onder **Netwerk en OTA** wijzig je de wifi-naam, het wifi-wachtwoord,
   OTA-wachtwoord en het wachtwoord van het herstelnetwerk. Wachtwoorden
   worden nooit teruggetoond: een leeg wachtwoordveld behoudt de bestaande
   waarde. Gebruik de betreffende optie om een wifi-wachtwoord te wissen
   voor een open netwerk of om OTA uit te schakelen. De wifi-naam is maximaal
   32 bytes; een wifi-wachtwoord is leeg of 8–63 bytes, een OTA-wachtwoord
   leeg of 12–64 bytes en het herstelwachtwoord 12–63 bytes.
4. Sla het gewenste formulier op. Controller- en netwerkvelden zijn aparte
   formulieren: sla ze afzonderlijk op. De ESP32 herstart na elke succesvolle
   opslag. Bij een andere wifi-naam of hostname kan het IP-adres veranderen.
   Met **Controllerinstellingen herstellen** herstel je de standaardwaarden
   uit de huidige `config.h`, zonder de netwerkinstellingen te wijzigen.

De seriële commando's blijven beschikbaar. De webserver draait op de
controller zelf en heeft geen internet nodig. Tijdens het laden of opslaan van
de pagina kan de ledverversing tijdelijk vertragen.

### Live log

De sectie **Live log** op de configuratiepagina ververst automatisch elke
seconde. Ze toont de laatste 32 applicatiemeldingen volgens het huidige
logniveau. Oudere meldingen worden overschreven; bij herstart verdwijnt de
geschiedenis. JavaScript moet aanstaan. De log bevat geen antwoorden op
seriële commando's of meldingen van het Arduino-framework.

Bij **DEBUG** en **TRACE** worden seriële commando's, webacties en
DDP-pakketgegevens zoals type, offset en lengte gelogd. Instellingswaarden,
onbekende commando-inhoud, wachtwoorden en pixeldata worden niet meegelogd.
Een commando dat onmiddellijk herstart kan verdwijnen voordat de webpagina
het heeft opgehaald. Veel DDP-verkeer op DEBUG of TRACE en meerdere open
logvensters kunnen de ledverversing vertragen. Iedereen die de webinterface
kan bereiken kan de log lezen; ook netwerkadressen kunnen daarin voorkomen.

### Wifi herstellen

Als verbinden met het ingestelde wifi-netwerk na ongeveer 30 seconden niet
lukt, start de ESP32 een beveiligd herstelnetwerk `ESP32Xlight-XXXXXX`.
Open de seriële monitor op 115200 baud en herstart zo nodig de ESP32 om de
naam, het herstelwachtwoord en het adres te zien. Verbind je telefoon of
computer met dat netwerk en open het getoonde adres (normaal
`http://192.168.4.1/`). Corrigeer de wifi-instellingen en sla op. Zodra de
ESP32 weer met wifi verbonden is, wordt het herstelnetwerk uitgeschakeld.
Het wachtwoord wordt bij eerste start willekeurig gegenereerd en opgeslagen;
je kunt het vooraf in de webinterface wijzigen. Bewaar het veilig. Het
herstelnetwerk is voor configuratie, niet voor DDP of OTA.

**Beveiliging:** de webinterface heeft op verzoek geen login en gebruikt
HTTP zonder versleuteling. Iedereen op het verbonden netwerk kan instellingen
wijzigen en ingevoerde wachtwoorden kunnen worden afgeluisterd. Gebruik
uitsluitend een vertrouwd, afgeschermd netwerk en stel de interface niet
bloot aan internet. Wifi-, OTA- en herstelwachtwoorden worden onversleuteld
in flash opgeslagen; het herstelwachtwoord verschijnt ook op de seriële
monitor wanneer het herstelnetwerk start.

## Flashpartities

`partitions.csv` bevat de bestaande standaardindeling voor 8 MB flash, met
NVS voor instellingen en twee firmwarepartities voor OTA. Beide PlatformIO-
omgevingen gebruiken dit bestand; de bestaande offsets en groottes zijn
ongewijzigd. De SPIFFS-partitie is aanwezig maar wordt nog niet gebruikt.

Wijzig de indeling niet zonder een migratieplan: OTA schrijft de partitietabel
niet bij. Een andere indeling vereist doorgaans een USB-upload van de tabel
en kan opgeslagen instellingen of firmware onbruikbaar maken. Noteer eerst je
instellingen en zorg dat USB-herstel beschikbaar is.

## Firmware bijwerken via wifi (OTA)

De eerste upload gebeurt via USB: de huidige firmware op de ESP32 moet immers
eerst OTA ondersteunen. Stel bij de eerste start `OTA_PASSWORD` in
`secrets.h` in, of stel daarna via de webinterface een OTA-wachtwoord in.
Zonder wachtwoord van minimaal 12 tekens blijft OTA uit, maar werkt DDP nog
steeds.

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
   groene intensiteit is instelbaar met `otaProgressGreen` via de seriële monitor.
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

## xLights instellen

De ESP32 verschijnt als **één DDP-controller**, ook wanneer je meerdere
uitgangen gebruikt. Je stelt GPIO's en pixelaantallen in op de ESP32; in
xLights koppel je modellen handmatig aan de bijbehorende kanaalbereiken.
De namen van opties kunnen per xLights-versie iets verschillen.

### 1. Uitgangen op de ESP32 instellen

Open de seriële monitor op 115200 baud. Bijvoorbeeld, voor twee strengen van
100 en 50 afzonderlijk aanstuurbare RGB-pixels:

```text
config set output1 4,100
config set output2 5,50
config set output3 off
config set output4 off
config show
```

De ESP32 herstart na elk succesvol `config set`-commando. Wacht tot hij weer
verbonden is voordat je het volgende commando verstuurt. GPIO 4 en 5 zijn
voorbeelden: controleer of ze vrij zijn op jouw bord. `config show` toont:

```text
output1: GPIO4, 100 pixels, DDP-kanalen 1-300
output2: GPIO5, 50 pixels, DDP-kanalen 301-450
output3: off
output4: off
```

Noteer ook het IP-adres uit de router of uit de INFO-meldingen bij de
wifi-verbinding. Reserveer bij voorkeur dit adres in de router.

### 2. Controller toevoegen

1. Open in xLights **Controllers**. Kies **Discover** of **Add Ethernet**.
   Bij handmatig toevoegen: selecteer de controller, kies protocol **DDP** en
   vul het IP-adres van de ESP32 in. Geef hem een unieke naam, bijvoorbeeld
   `TuinESP32`, en zet **Active** op actief.
2. Laat **Vendor**, **Controller** en **Variant** leeg als dit type niet in
   xLights staat. Discovery meldt één virtuele uitgang met het totale aantal
   pixels, niet de afzonderlijke GPIO's. Voeg geen extra controller toe voor
   elke uitgang.
3. Schakel **Auto Layout Models** en **Auto Size** uit om onderstaande
   kanaaltoewijzing handmatig te gebruiken. Stel **Channels** in op drie
   maal het totale aantal ingeschakelde pixels: in het voorbeeld
   `(100 + 50) × 3 = 450`. Laat **Channels Per Packet** op maximaal 1440,
   normaal de standaardwaarde.
4. Schakel **Keep Channel Numbers** uit. Zo begint de DDP-data voor deze
   ESP32 altijd bij byteoffset 0, ook als andere controllers eerder in de
   xLights-show staan. De globale xLights-startkanalen hoeven dus niet bij
   1 te beginnen.
5. Bij **File > Settings > Output** kun je **Use Frame Sync** aanzetten als
   je ook de andere controllers in je show wilt synchroniseren. De ESP32
   toont ontvangen data dan na het afzonderlijke xLights-DDP-syncpakket.
   Zonder deze optie werkt de gewone DDP-push op het laatste datapakket.
   De instelling is globaal en beïnvloedt ook andere controllers. Upload
   eerst deze firmwareversie; oudere versies ondersteunen dit syncpakket
   niet. Klik op **Save** op het Controllers-tabblad.

Discovery gebruikt UDP-broadcast en werkt mogelijk niet tussen subnetten of
bij wifi-clientisolatie. Voeg de controller dan handmatig toe. **Upload
Output** configureert deze generieke controller niet: gebruik daarvoor de
seriële commando's hierboven.

### 3. Modellen en kanalen instellen

Maak op het tabblad **Layout** bijvoorbeeld een **Single Line** per
aangesloten streng en selecteer het model. Gebruik voor het eerste model:

- **String Type:** `RGB Nodes`, voor afzonderlijk aanstuurbare RGB-pixels.
- **# Strings:** `1`.
- **Nodes/String:** `100`, het aantal aanstuurbare pixels op uitgang 1.
- **Lights/Node:** `1` als dat veld zichtbaar is en elke node één led is.
  Een WS2811-segment met bijvoorbeeld drie leds die altijd samen dezelfde
  kleur tonen is één node; gebruik dan `3` als het veld beschikbaar is.
  Tel in de ESP32-configuratie en bij **Nodes/String** de aanstuurbare
  nodes, niet het totale aantal losse leds.
- **Starting Location:** kies de kant waar de eerste pixel fysiek is
  aangesloten.

Selecteer bij **Controller** van het model **Use Start Channels**. Klik op
**Start Channel** en daarna op de knop met drie puntjes. Kies bij **Offset
From** de optie **Controller**, selecteer `TuinESP32` en vul startkanaal
`1` in. Maak op dezelfde manier een tweede Single Line met **Nodes/String**
`50` en controller-relatief startkanaal `301`. Sla de layout op.

| Model | ESP32-uitgang | Pixels | Relatieve kanalen | Start Channel |
|---|---|---:|---|---:|
| Eerste streng | output1 | 100 | 1–300 | 1 |
| Tweede streng | output2 | 50 | 301–450 | 301 |

Voor andere aantallen: het startkanaal is **1 + 3 × het aantal pixels op
alle eerdere ingeschakelde uitgangen**. Uitgeschakelde uitgangen gebruiken
geen kanalen. Een model dat halverwege een uitgang begint, krijgt daarbovenop
drie kanalen per eerdere pixel op die uitgang. Controleer dat modellen niet
onbedoeld overlappen en binnen de ingestelde **Channels** vallen.

Pas na een wijziging van pixelaantallen of actieve uitgangen ook **Channels**
en de betrokken startkanalen in xLights aan; `config show` geeft de nieuwe
bereiken. De firmware zet de ontvangen RGB-kanalen zelf om naar de ingestelde
`pixelType`-kleurvolgorde: stel die volgorde op de ESP32 in en verwissel de
kleuren niet nogmaals in het xLights-model.

### 4. Testen

Zet **Output to Lights** aan. Open **Tools > Test**, selecteer de kanalen
van de ESP32 en test de RGB-kleuren één voor één met lage intensiteit. Test
zo ook het eerste en laatste kanaalbereik van elke uitgang. Schakel de test
weer uit als je klaar bent.

Werkt het niet, controleer dan IP-adres, **Active**, UDP-poort 4048,
wifi-clientisolatie, de gekozen kanaalbereiken en of **Keep Channel Numbers**
uitstaat. Controleer bij ingeschakelde **Use Frame Sync** of de ESP32 ook
het syncpakket ontvangt; probeer anders tijdelijk zonder frame sync.
Bij verwisselde kleuren controleer je `pixelType`; bij verkeerde of
ontbrekende pixels controleer je ook het ingestelde aantal nodes en de
aansluiting van de datalijn en gezamenlijke massa.

## Configureren via de seriële monitor

Open de PlatformIO Serial Monitor op **115200 baud** met regelafsluiting LF of
CRLF. Stuur `config help` voor de beschikbare commando's en `config show` om de
huidige instellingen te bekijken. Wijzig één instelling per commando:

```text
config set wifiHostname tuin-esp32
config set output1 4,400
config set output2 5,100
config set output3 off
config set pixelType GRB-800
config set otaProgressGreen 24
config set logLevel warning
```

Na een succesvolle wijziging wordt de configuratie opgeslagen en herstart de
ESP32 automatisch. Gebruik per controller een unieke hostname van 1–31
letters, cijfers of koppeltekens, zonder koppelteken aan het begin of einde.
De router bepaalt of hij die naam toont. Gebruik `output1` t/m `output4` met
`GPIO,pixelaantal` om een uitgang te activeren, of `off` om die uit te zetten.
De GPIO's van actieve uitgangen moeten verschillen; minstens één uitgang moet
actief blijven. Het totale aantal afzonderlijk aanstuurbare RGB-pixels is
1–21845; grote aantallen kunnen meer geheugen vragen dan beschikbaar is.
De GPIO moet een beschikbare uitgang op jouw bord zijn: niet elke GPIO is vrij,
ook niet als de firmware het nummer accepteert. De oudere commando's
`pixelCount` en `dataPin` wijzigen uitsluitend uitgang 1.
Kies voor `pixelType` RGB, RBG, GRB, GBR, BRG of BGR gevolgd door `-800`
of `-400` voor de kleurvolgorde en snelheid; deze instelling geldt voor alle
uitgangen. `otaProgressGreen` is 0–255;
`logLevel` is trace, debug, info, warning of error.

De ESP32 emuleert EEPROM in niet-vluchtig flashgeheugen. Controller- en
netwerkinstellingen blijven bij normaal herstarten en firmware-uploaden
behouden. Na de eerste start hebben wijzigingen in `include/config.h` of
`include/secrets.h` geen effect op opgeslagen instellingen. Met `config reset`
herstel je alleen de controllerinstellingen van de **huidige firmware**.
Met `config network-reset` herstel je wifi en OTA naar `secrets.h` en genereer
je een nieuw herstelwachtwoord. Beide commando's herstarten de ESP32. Een
volledige flash-wisactie of gewijzigde partitietabel kan instellingen wissen.

Bij beschadigde opslag start wifi en pixeluitvoer niet; gebruik de seriële
monitor en `config reset` om controllerinstellingen te herstellen. Bij
beschadigde netwerkinstellingen gebruik je `config network-reset`. Als er
onvoldoende geheugen is voor de pixels, stel dan via de webinterface of
seriële monitor een lager pixelaantal in. Houd USB beschikbaar voor herstel.

Bij de eerste start van deze versie worden oude opgeslagen instellingen
overgenomen naar uitgang 1; uitgangen 2–4 staan aanvankelijk uit. De oude
opslag blijft bewaard voor herstel, maar wordt daarna niet meer bijgewerkt.

## Seriële logging

De applicatie logt op 115200 baud met tijd sinds opstarten en niveau: TRACE,
DEBUG, INFO, WARNING of ERROR. Het ingestelde niveau toont ook alle hogere
niveaus. Het opgeslagen `logLevel` bepaalt het niveau bij opstarten.

Stuur in de seriële monitor een commando met een regelafsluiting (LF of CRLF):

- `log` toont het huidige niveau.
- `log trace`, `log debug`, `log info`, `log warning` of `log error` wijzigt
  het niveau tijdelijk. Hoofdletters zijn ook toegestaan.

Het commando geeft altijd een bevestiging; na herstart geldt weer de
geconfigureerde standaard. DEBUG en TRACE loggen ieder DDP-pakket en kunnen
de verversingssnelheid sterk verlagen.
Tijdens een OTA-overdracht kunnen commando's pas na de overdracht worden
verwerkt. Meldingen van het Arduino-framework hebben hun eigen loginstellingen
en vallen niet onder dit applicatielogniveau.

## Code-indeling

- `src/main.cpp`: opstarten, wifi en het aanroepen van de onderdelen.
- `src/pixel_output.*`: RGB-buffer, parallelle RMT-uitvoer en OTA-voortgangsbalk.
- `src/ddp_receiver.*`: ontvangen van DDP-pakketten; de decoder staat in
  `include/ddp.h`.
- `src/ota_service.*`: ArduinoOTA en de bijbehorende meldingen.
- `src/web_config.*` en `src/network_settings.cpp`: webinterface en opgeslagen
  netwerkgegevens.
- `include/logger.h` en `src/logger.cpp`: niveaus en seriële commando's.

## Gedrag en beperkingen

- DDP UDP-poort 4048; RGB 8-bit, ID 1 of 255. Deelberichten worden met
  byteoffsets samengevoegd en bij een DDP-push of het afzonderlijke
  xLights-DDP-syncpakket getoond. Een sync zonder nieuwe data wordt genegeerd.
  Het syncpakket is een xLights-uitbreiding; ontvangst via broadcast hangt
  af van het netwerk. Door wifi- en uitvoervertraging is gelijktijdige
  weergave tussen controllers niet gegarandeerd. Niet-ondersteunde pakketten
  worden geteld in de seriële monitor. Discovery ondersteunt DDP status- en
  configuratievragen; configuratie wijzigen via DDP, timecode, RGBW en
  andere protocollen zijn niet geïmplementeerd.
- Actieve uitgangen gebruiken afzonderlijke, synchroon gestarte RMT-kanalen.
  Een kortere streng is eerder klaar; verschillende lengtes kunnen daarom op
  verschillende momenten de nieuwe kleuren tonen. Test de signalen en timing
  van jouw installatie, zeker bij veel pixels en gelijktijdig wifi-verkeer.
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
[xLights-controllerhandleiding](https://manual.xlights.org/chapters/chapter-four-set-up/lighting-networks),
[startkanalen instellen](https://manual.xlights.org/xlights/chapters/chapter-four-tabs/models/model-attribute/changing-start-chanel)
en [Single Line-modellen](https://manual.xlights.org/xlights/chapters/chapter-four-tabs/models/single-line-model).
