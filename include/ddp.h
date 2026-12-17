#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// DDP (Distributed Display Protocol) transporteert pixeldata in UDP-pakketten.
// Deze decoder verwerkt alleen bytes: DdpReceiver ontvangt de pakketten en
// beslist aan de hand van Result wanneer PixelOutput het frame toont.
//
// DDP-header zonder timecode (10 bytes; byteposities beginnen bij 0):
//   0     flags: versie in de bovenste 2 bits; onder andere push, query en reply
//   1     volgnummer: 0 = niet gebruikt, anders 1-15; hier niet gecontroleerd
//   2     datatype: 0 = ongespecificeerd, 0x0B = RGB met 8 bits per kleur
//   3     bestemmings-ID: 1 = standaarduitgang, 255 = alle apparaten;
//         250 en 251 worden gebruikt voor configuratie- en statusvragen
//   4-7   byteoffset in de framebuffer, als 32-bits getal (big-endian)
//   8-9   lengte van de data, als 16-bits getal (big-endian)
//   10... optionele data; bij RGB zijn dat R, G en B, elk een byte per pixel
//
// De DDP-specificatie kent ook een optionele timecode van 4 bytes na de
// header. Deze implementatie ondersteunt die niet en wijst zulke pakketten af.
// Framebuffer-offsets lopen aaneengesloten over alle ingeschakelde uitgangen.
// Bijvoorbeeld: 100 pixels op uitgang 1 vullen bytes 0-299; de eerste pixel
// van uitgang 2 begint dan bij byteoffset 300 (controllerkanaal 301).
//
// Een write voor één rode pixel, met push, kan er zo uitzien:
//   41 00 0B 01  00 00 00 00  00 03  FF 00 00
//   |  |  |  |   |            |      +-- RGB-data: rood=255, groen/blauw=0
//   |  |  |  |   |            +--------- 3 databytes
//   |  |  |  |   +---------------------- framebuffer-byteoffset 0
//   |  |  |  +-------------------------- standaarduitgang (ID 1)
//   |  |  +----------------------------- 8-bits RGB
//   |  +-------------------------------- geen volgnummer
//   +----------------------------------- versie 1 en push
namespace ddp {
constexpr size_t headerSize = 10;
// 1440 databytes passen met de DDP-, UDP- en IP-headers in een gebruikelijk
// Ethernet-frame en zijn ook de standaardwaarde in xLights.
constexpr size_t maxDataSize = 1440;
constexpr size_t maxPacketSize = headerSize + maxDataSize;
constexpr uint16_t port = 4048;
constexpr uint8_t configId = 250;
constexpr uint8_t statusId = 251;
constexpr uint8_t xlightsSyncType = 0x80;

enum class Result { invalid, updated, push, sync, configQuery, statusQuery };

// Verwerkt één volledig UDP-pakket. frame is de bestaande RGB-buffer en
// frameSize de grootte daarvan in bytes. Niet-gewijzigde bytes blijven staan,
// zodat meerdere pakketten samen een frame kunnen opbouwen. De decoder houdt
// niet bij of alle delen zijn aangekomen en herschikt geen pakketten op basis
// van het volgnummer; bij verlies of een afwijkende volgorde kunnen dus oude
// of overschreven kleuren zichtbaar worden.
//
// updated: write zonder push geaccepteerd; push: buffer nu tonen;
// sync: afzonderlijk xLights-syncpakket; configQuery/statusQuery: antwoord
// maken; invalid: pakket afwijzen. De aanroeper voert de uitvoer of het
// antwoord uit. Een sync toont alleen als er nog data op weergave wacht.
inline Result applyPacket(const uint8_t* packet, size_t packetSize,
                          uint8_t* frame, size_t frameSize) {
  // Controleer de grootte voordat de header of de data wordt uitgelezen.
  if (packetSize < headerSize || packetSize > maxPacketSize) {
    return Result::invalid;
  }

  const uint8_t flags = packet[0];
  // 0x40 = DDP-versie 1, 0x02 = query. Met 0xFE wordt het pushbit
  // genegeerd, zodat zowel 0x42 als 0x43 als query wordt herkend.
  // Voor discovery accepteren we uitsluitend een lege vraag met offset en
  // lengte 0, datatype 0 en ID 250 of 251; andere DDP-queries niet.
  if ((flags & 0xFE) == 0x42) {
    if (packetSize != headerSize || packet[2] != 0 ||
        packet[4] != 0 || packet[5] != 0 || packet[6] != 0 || packet[7] != 0 ||
        packet[8] != 0 || packet[9] != 0) {
      return Result::invalid;
    }
    if (packet[3] == configId) return Result::configQuery;
    if (packet[3] == statusId) return Result::statusQuery;
    return Result::invalid;
  }
  // xLights gebruikt als uitbreiding een afzonderlijke, lege push:
  // 41 00 80 01 00 00 00 00 00 00. Het volgnummer (byte 1) wordt hier,
  // net als bij andere pakketten, niet gecontroleerd. De overige velden
  // moeten overeenkomen; dit pakket bevat geen pixeldata.
  if (packet[2] == xlightsSyncType) {
    if (flags != 0x41 || packet[3] != 1 || packetSize != headerSize ||
        packet[4] != 0 || packet[5] != 0 || packet[6] != 0 || packet[7] != 0 ||
        packet[8] != 0 || packet[9] != 0) return Result::invalid;
    return Result::sync;
  }
  // Gewone writes: 0x40 zonder push of 0x41 met push. Door het pushbit
  // te maskeren worden alle andere vlaggen, zoals timecode, afgewezen.
  // Alleen ongespecificeerde of 8-bits RGB-data voor ID 1/255 is bruikbaar.
  if ((flags & 0xFE) != 0x40 ||
      (packet[2] != 0 && packet[2] != 0x0B) ||
      (packet[3] != 1 && packet[3] != 255)) {
    return Result::invalid;
  }

  // Zet de netwerkbytevolgorde om naar getallen. De lengte moet exact
  // overeenkomen met het aantal werkelijk ontvangen bytes na de header.
  const uint32_t offset = (static_cast<uint32_t>(packet[4]) << 24) |
                          (static_cast<uint32_t>(packet[5]) << 16) |
                          (static_cast<uint32_t>(packet[6]) << 8) | packet[7];
  const size_t length = (static_cast<size_t>(packet[8]) << 8) | packet[9];
  if (length != packetSize - headerSize) {
    return Result::invalid;
  }

  // Offsets zijn bytes, niet pixels; ook een pakketgrens midden in RGB mag.
  // Een deel buiten de framebuffer wordt niet gekopieerd. Ook als de offset
  // volledig buiten de buffer valt, blijft een geldig pushbit van kracht.
  if (offset < frameSize) {
    const size_t available = frameSize - offset;
    const size_t copyLength = length < available ? length : available;
    memcpy(frame + offset, packet + headerSize, copyLength);
  }
  return (flags & 0x01) ? Result::push : Result::updated;
}

// Maakt een discoveryantwoord in output en retourneert de pakketgrootte,
// of 0 bij een ongeldig verzoek, formatteerfout of te weinig ruimte.
// pixelCount is het totale aantal pixels op alle actieve uitgangen.
inline size_t makeDiscoveryReply(Result query, uint16_t pixelCount,
                                 uint8_t* output, size_t capacity) {
  if (capacity <= headerSize ||
      (query != Result::statusQuery && query != Result::configQuery)) {
    return 0;
  }

  char* payload = reinterpret_cast<char*>(output + headerSize);
  const size_t payloadCapacity = capacity - headerSize;
  int length;
  if (query == Result::statusQuery) {
    // Status geeft fabrikant, model en een vaste versietekst voor discovery.
    length = snprintf(payload, payloadCapacity,
                      "{\"status\":{\"man\":\"Esp32Xlight\",\"mod\":\"ESP32-S3\",\"ver\":\"1\"}}");
  } else {
    // xLights leest ts en l als strings; ts=0 betekent één streng.
    // De fysieke uitgangen worden als één virtuele poort gerapporteerd.
    length = snprintf(payload, payloadCapacity,
                      "{\"config\":{\"ports\":[{\"port\":1,\"ts\":\"0\",\"l\":\"%u\",\"ss\":\"0\"}]}}",
                      static_cast<unsigned>(pixelCount));
  }
  // snprintf telt de afsluitende nulbyte niet mee in length, maar heeft
  // daarvoor wel ruimte nodig. De nulbyte wordt niet als DDP-data verstuurd.
  if (length < 0 || static_cast<size_t>(length) >= payloadCapacity) {
    return 0;
  }

  // Bouw de antwoordheader: versie 1 + reply + push (laatste antwoorddeel),
  // dezelfde status/config-ID en de JSON-lengte in big-endian bytevolgorde.
  // De overige headervelden blijven nul.
  memset(output, 0, headerSize);
  output[0] = 0x45;
  output[3] = query == Result::statusQuery ? statusId : configId;
  output[8] = static_cast<uint8_t>(length >> 8);
  output[9] = static_cast<uint8_t>(length);
  return headerSize + static_cast<size_t>(length);
}
}
