// display.cpp
// Alles, was auf das E-Ink-Display gezeichnet wird (siehe display.h).
// heltec-eink-modules wird nur hier eingebunden.

#include <Arduino.h>
#include "../config.h"
#include <WiFi.h>
#include <time.h>
// QR-Generator aus dem ESP32-Core (ESP-IDF-Komponente esp_qrcode) - keine
// zusaetzliche Library noetig
#include <qrcode.h>
#include <heltec-eink-modules.h>
#include <Fonts/FreeSansBold12pt7b.h>   // Uhrzeit und Titel Startbildschirm, 7-Bit
// Eigene 8-Bit-Schriften (Latin-1) fuer echte Umlaute, ASCII pixelgleich zu
// den Originalen. Texte vorher mit utf8ToLatin1() umwandeln (text_utils.h).
#include "FreeSansBold9pt8b.h"
#include "FreeSans9pt8b.h"
#include "FreeSansBold8pt8b.h"   // nur Stoerungszeile (eine Groesse kleiner)
#include "FreeSans8pt8b.h"       // Verspaetung (eine Groesse kleiner)
#include "text_utils.h"
#include "line_icons.h"   // nach heltec-eink-modules (braucht BLACK/WHITE)
#include "splash_icons.h" // ebenso
#include "time_utils.h"
#include "stats.h"
#include "display.h"

// --- Layout Abfahrtsliste (Pixelpositionen) ---
#define COL_ICON   3
#define ICON_Y_OFFSET 3
#define COL_DEST   48
#define DEST_MARGIN 5
#define DELAY_MAX_ABS     99

// --- Zeitblock ---
// Schwarzer Block rechts, beginnt an der unteren linken Ecke (Spitze) der
// Uhr-Flaeche und reicht bis zum unteren Rand; die Kopf-Trennlinie bleibt
// mit je 1 px Weiss darueber und darunter sichtbar. Uhrzeit (fett) und
// Verspaetung (8 pt) bzw. Minuten stehen weiss darin. Alle Uhrzeiten
// beginnen an derselben Stelle; der breiteste moegliche Inhalt (Uhrzeit,
// Leerzeichen, "+99"/"-99", gemessen 74 px) steht mittig im Block.
// Die Abfahrten trennt eine 1-px-Linie (im weissen Bereich schwarz, im
// Block weiss).
#define TIME_BLOCK_CONTENT_W 74
#define BLOCK_DEST_GAP       2    // Ziel-Ende (vor DEST_MARGIN) links vom Block
#define ROW_LINE_OFFSET      17   // Trennlinie so weit ueber der Grundlinie

// --- Klassisches Design (Stand 2.7.0, im Portal waehlbar) ---
// Uhr im Rahmen, senkrechter Strich vor der Zeit, Linien zwischen den
// Abfahrten. Rechts von CLASSIC_COL_TIME muessen Uhrzeit ("88:88", 45 px)
// plus Leerzeichen und eine zweistellige Verspaetung in Fettschrift
// (" +99", 36 px) passen; "999+ min" (Minuten-Anzeige) ist schmaler.
#define CLASSIC_COL_PIPE2        199
#define CLASSIC_COL_TIME         212
#define CLASSIC_TIME_TEXT_WIDTH  45
#define CLASSIC_DELAY_TEXT_WIDTH 36
#define DISPLAY_WIDTH_PX         296   // Vision Master E290 quer
static_assert(CLASSIC_COL_TIME + CLASSIC_TIME_TEXT_WIDTH + CLASSIC_DELAY_TEXT_WIDTH
                  <= DISPLAY_WIDTH_PX - 2,
              "Verspaetung passt nicht mehr rechts neben die Uhrzeit");
#define CLASSIC_CLOCK_PAD_X      8     // Rahmen um die Uhr: Innenabstand links/rechts
// Warndreieck direkt links vom Trennstrich, das Ziel endet davor
#define CLASSIC_WARNING_ICON_WIDTH 13
#define CLASSIC_WARNING_ICON_X     189   // Mitte des Dreiecks (Spitze), 183..195
#define CLASSIC_WARNING_DEST_END   183   // Ziel endet davor (plus DEST_MARGIN)
static_assert(CLASSIC_WARNING_ICON_X + CLASSIC_WARNING_ICON_WIDTH / 2 < CLASSIC_COL_PIPE2,
              "Warndreieck ueberlappt den Trennstrich");

// Das Ziel beginnt immer bei COL_DEST, egal wie breit das Liniensymbol ist.
// Das breiteste Symbol (S-Bahn, LINE_ICON_MAX_WIDTH) muss davor passen.
static_assert(COL_ICON + LINE_ICON_MAX_WIDTH < COL_DEST,
              "Liniensymbol ueberlappt die Zielspalte");

// --- Pfeil im Header ---
#define ARROW_LENGTH 12
#define ARROW_HEAD_SIZE 4
#define ARROW_GAP 5
#define ARROW_THICKNESS 2

// --- QR-Screen ---
// Hoechste erlaubte QR-Version: 10 = 57x57 Module, passt mit 2 px pro Modul
// in QR_AREA_SIZE und reicht fuer lange SSIDs/Passwoerter
#define QR_MAX_VERSION 10
#define QR_AREA_SIZE 116
#define QR_MARGIN 5

// --- Header ---
// Uhr weiss auf schwarzer Flaeche oben rechts, linke Kante schraeg (unten
// CLOCK_SLANT px weiter links als oben). Die Flaeche reicht vom oberen Rand
// bis 1 px ueber die Trennlinie.
#define CLOCK_SLANT 12              // Versatz der schraegen Kante oben -> unten
#define CLOCK_PAD 14                // Flaeche oben = Breite von "88:88" + CLOCK_PAD
#define HEADER_CLOCK_GAP 6          // Mindestabstand Header-Text -> Uhr-Flaeche
#define PAGE2_HINT "(2/2)"          // Seitenhinweis bei gemischter Anzeige
#define HEADER_HINT_SPACE 6         // Breite des Leerzeichens vor dem Seitenhinweis
#define STATION_BOX_SIZE 17         // Kaestchen mit Stationsnummer (zwei Stationen)
#define STATION_BOX_GAP 6           // Abstand Kaestchen -> Stationsname

// --- Startbildschirm ---
#define SPLASH_TITLE    "MVG Abfahrtsdisplay"   // 7-Bit-Schrift: keine Umlaute
#define SPLASH_BAR_HEIGHT 38   // schwarzer Titelbalken oben
#define SPLASH_ICON_TOP 48     // Oberkante der Verkehrsmittel-Symbole
#define SPLASH_ICON_GAP 8      // Abstand zwischen den Symbolen
#define SPLASH_VERSION_Y 112   // Grundlinie der Versionszeile

// --- Warndreieck (Stoerung, Ausfall) ---
// Im weissen Bereich direkt links vom Zeitblock, das Ziel wird in solchen
// Zeilen entsprechend kuerzer.
#define WARNING_BLOCK_X   9    // Mitte des Dreiecks so weit links vom Block
#define WARNING_DEST_GAP  16   // Ziel-Ende (vor DEST_MARGIN) so weit links vom Block

// --- Minuten-Anzeige ---
// Nur Minuten ("4 min", "jetzt", ab 1000 Minuten "999+ min"), rechtsbuendig
// an der rechten Kante des Inhalts im Zeitblock.
#define MINUTES_MAX         999   // darueber "999+" ("999+ min" passt in den Zeitblock)

// --- Stoerungszeile (erste Zeile: Dreieck, "S2:", Stoerungstext) ---
#define INCIDENT_ICON_X      10   // Mittelachse zwischen Spalte 9 und 10 (Dreieck 2..17)
#define INCIDENT_TEXT_X      23   // Linie fett ab hier
#define INCIDENT_LABEL_GAP    4   // Abstand Linie -> Text
#define INCIDENT_RIGHT_MARGIN 3   // Text endet so weit vor dem rechten Rand

// --- Ausfall (durchgestrichene Uhrzeit) ---
#define STRIKE_OVERHANG 2        // Ueberstand des Strichs links und rechts

// --- Einstellungen/Info (mittlere Taste 3 s) ---
#define INFO_QR_SCALE 3          // Pixel je QR-Modul (kleiner als beim WLAN-QR)
#define INFO_QR_TOP 6
#define INFO_TEXT_GAP 6          // Abstand QR-Code -> Textspalte
#define INFO_LINE_HEIGHT 18

static EInkDisplay_VisionMasterE290 display;

// Design der Abfahrtsansicht (DESIGN_ZEITBLOCK / DESIGN_CLASSIC, display.h)
static uint8_t departureDesign = DISPLAY_DESIGN;

// ============================================================
// Text-Hilfsfunktionen
// ============================================================

// Breite eines Textes in Pixeln mit der aktuell gesetzten Schrift
static uint16_t textWidth(String text) {
  int16_t bx, by;
  uint16_t bw, bh;
  display.getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
  return bw;
}

// Kuerzt einen Text mit "." am Ende, bis er in maxWidth passt. Ein
// Leerzeichen direkt vor dem "." wird entfernt ("Grosshesseloher.").
static String fitText(String text, int maxWidth) {
  String result = text;
  if (textWidth(result) <= maxWidth) return result;

  while (result.length() > 1 && textWidth(result + ".") > maxWidth) {
    result = result.substring(0, result.length() - 1);
  }
  result.trim();
  return result + ".";
}

// Wie fitText, aber mit "..." am Ende (Stoerungstext)
static String fitEllipsis(String text, int maxWidth) {
  if (textWidth(text) <= maxWidth) return text;
  while (text.length() > 1 && textWidth(text + "...") > maxWidth) {
    text = text.substring(0, text.length() - 1);
  }
  text.trim();
  return text + "...";
}

// Kuerzt mehrere Ziele "A/B/C" (Fluegelzug) gleichmaessig: Jedes Ziel wird
// auf hoechstens k Zeichen gekuerzt ("." am Ende), k sinkt, bis alles in
// maxWidth passt. Kurze Ziele bleiben so lange vollstaendig.
static String fitEvenly(const String& joined, int maxWidth) {
  if (textWidth(joined) <= maxWidth) return joined;

  const int MAX_PARTS = 4;
  String parts[MAX_PARTS];
  int count = 0;
  int start = 0;
  while (count < MAX_PARTS) {
    int slash = joined.indexOf('/', start);
    if (slash < 0 || count == MAX_PARTS - 1) {
      parts[count++] = joined.substring(start);
      break;
    }
    parts[count++] = joined.substring(start, slash);
    start = slash + 1;
  }

  int maxLen = 0;
  for (int i = 0; i < count; i++) {
    if ((int)parts[i].length() > maxLen) maxLen = parts[i].length();
  }

  for (int k = maxLen - 1; k >= 1; k--) {
    String result;
    for (int i = 0; i < count; i++) {
      String p = parts[i];
      if ((int)p.length() > k) {
        p = p.substring(0, k);
        p.trim();
        p += ".";
      }
      if (i > 0) result += "/";
      result += p;
    }
    if (textWidth(result) <= maxWidth) return result;
  }
  return fitText(joined, maxWidth);
}

// ============================================================
// Grafik-Elemente
// ============================================================

// Zeichnet einen Text waagerecht zentriert (aktuell gesetzte Schrift)
static void printCentered(const String& text, int yBaseline) {
  int16_t bx, by;
  uint16_t bw, bh;
  display.getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
  display.setCursor((display.width() - bw) / 2 - bx, yBaseline);
  display.print(text);
}

// Zeichnet ein kleines Warndreieck mit Ausrufezeichen.
// x = horizontale Mitte des Dreiecks, yBaseline = untere Kante (Textgrundlinie)
static void drawWarningTriangle(int x, int yBaseline) {
  int height = 10;
  int halfWidth = 6;
  int topY = yBaseline - height;
  int bottomY = yBaseline;

  display.fillTriangle(x, topY, x - halfWidth, bottomY, x + halfWidth, bottomY, BLACK);
  display.drawLine(x, topY + 3, x, bottomY - 3, WHITE);
  display.drawPixel(x, bottomY - 1, WHITE);
}

// Grosses Warndreieck fuer die Stoerungszeile (15 Zeilen hoch, 16 px breit,
// Ausrufezeichen 2 px dick). Gerade Breite, damit das Ausrufezeichen genau
// mittig sitzt: die Mittelachse liegt zwischen den Spalten x-1 und x, das
// Dreieck belegt x-8..x+7. yBaseline = untere Kante. (fillTriangle kann
// nur eine ungerade Breite mit 1-px-Spitze zeichnen, daher Zeile fuer Zeile.)
static void drawIncidentTriangle(int x, int yBaseline) {
  const int height = 15;
  for (int r = 0; r < height; r++) {
    int w = 2 * (r / 2 + 1);   // 2, 2, 4, 4, ... 14, 14, 16
    display.fillRect(x - w / 2, yBaseline - (height - 1) + r, w, 1, BLACK);
  }
  display.fillRect(x - 1, yBaseline - 9, 2, 5, WHITE);   // Strich
  display.fillRect(x - 1, yBaseline - 3, 2, 2, WHITE);   // Punkt
}

// ============================================================
// Abfahrtsansicht
// ============================================================

// Cursor-Vorschub eines Textes in der Schrift font (wie print() ihn macht)
static int textAdvance(const GFXfont* font, const String& text) {
  int x = 0;
  for (unsigned int i = 0; i < text.length(); i++) {
    uint8_t c = (uint8_t)text[i];
    if (c < font->first || c > font->last) continue;
    x += font->glyph[c - font->first].xAdvance;
  }
  return x;
}

// Verspaetung fuer die Anzeige: Verfruehung unter EARLY_DEPARTURE_MIN
// (config.h) wie puenktlich behandeln - "-1" verwirrt und ist meist nur
// Rundung/Prognose
static int shownDelay(const Departure& dep) {
  int delay = dep.delayMin;
  if (delay < 0 && delay > -EARLY_DEPARTURE_MIN) delay = 0;
  return delay;
}

// Uhrzeit-Anzeige: Verspaetung ohne Einheit ("+3", verfruehte Abfahrt "-3",
// Minus steckt schon in der Zahl), auf +/-DELAY_MAX_ABS begrenzt; "" bei
// puenktlich oder Ausfall. Abweichung 0 (auch eine auf 0 gesetzte -1/-2)
// nie anzeigen: Die API meldet puenktliche Abfahrten nie als realtime
// (beobachtet), "+0" kam daher nur durch die Verfruehungs-Regel zustande.
static String delayText(const Departure& dep) {
  int delay = shownDelay(dep);
  if (dep.cancelled || delay == 0) return "";
  if (delay > DELAY_MAX_ABS) delay = DELAY_MAX_ABS;
  if (delay < -DELAY_MAX_ABS) delay = -DELAY_MAX_ABS;
  return (delay > 0 ? "+" : "") + String(delay);
}

// Minuten-Anzeige: Minuten bis zur tatsaechlichen Abfahrt (geplant +
// Verspaetung), gerechnet als Differenz der Minuten wie die Uhr im Header
// (14:07 -> 14:09 = "2 min"). number fett, suffix normal ("4 min", "jetzt",
// ab 1000 Minuten "999+ min"). left/right: gezeichnete Ausdehnung relativ zum
// Cursor (Zahl in FreeSansBold9pt8b, Zusatz in FreeSans9pt8b).
static void minutesText(const Departure& dep, long nowMinute, String& number,
                        String& suffix, int& left, int& right) {
  long diff = (long)((dep.planned + (time_t)shownDelay(dep) * 60) / 60) - nowMinute;
  suffix = " min";
  if (diff <= 0) {
    number = "jetzt";
    suffix = "";
  } else if (diff > MINUTES_MAX) {
    number = String(MINUTES_MAX) + "+";
  } else {
    number = String(diff);
  }

  int16_t bx, by;
  uint16_t bw, bh;
  display.setFont(&FreeSansBold9pt8b);
  display.getTextBounds(number, 0, 0, &bx, &by, &bw, &bh);
  left = bx;
  right = bx + bw - 1;
  if (suffix.length() > 0) {
    int adv = textAdvance(&FreeSansBold9pt8b, number);
    display.setFont(&FreeSans9pt8b);
    display.getTextBounds(suffix, adv, 0, &bx, &by, &bw, &bh);
    right = bx + bw - 1;
  }
}

// Header-Text links: [Nummer] Stationsname [-> Richtung] [(2/2)], vertikal
// mittig zu boxCenterY, muss vor headerRightLimit enden (beide Designs).
// Kuerzung:
// 1. passt alles, Richtung in Langform ("Zentrum" / "Auswaerts")
// 2. sonst Richtung in Kurzform ("Ztr." / "Ausw.")
// 3. reicht auch das nicht, wird zusaetzlich der Stationsname gekuerzt
// Nummer und Seitenhinweis bleiben immer vollstaendig sichtbar.
static void drawHeaderText(const String& stationName, char dirLabel, bool isPage2,
                           int stationNumber, int headerRightLimit, int boxCenterY) {
  display.setFont(&FreeSansBold9pt8b);
  display.setTextColor(BLACK);
  int availableWidth = headerRightLimit - 5;   // Header-Text beginnt bei x = 5

  int nameX = 5;
  if (stationNumber > 0) {
    // Kaestchen mit Nummer, vertikal mittig zur Kopfzeile
    int boxTop = boxCenterY - STATION_BOX_SIZE / 2;
    display.fillRect(5, boxTop, STATION_BOX_SIZE, STATION_BOX_SIZE, BLACK);
    String number(stationNumber);
    int16_t dbx, dby;
    uint16_t dbw, dbh;
    display.getTextBounds(number, 0, 0, &dbx, &dby, &dbw, &dbh);
    display.setTextColor(WHITE);
    display.setCursor(5 + (STATION_BOX_SIZE - dbw) / 2 - dbx,
                      boxTop + (STATION_BOX_SIZE - dbh) / 2 - dby);
    display.print(number);
    display.setTextColor(BLACK);
    nameX += STATION_BOX_SIZE + STATION_BOX_GAP;
    availableWidth -= STATION_BOX_SIZE + STATION_BOX_GAP;
  }

  if (isPage2) availableWidth -= HEADER_HINT_SPACE + textWidth(PAGE2_HINT);

  String suffix;
  if (dirLabel == 'Z') suffix = LABEL_ZENTRUM;
  else if (dirLabel == 'A') suffix = LABEL_AUSWAERTS;
  else if (dirLabel == 'H' || dirLabel == 'R') suffix = String(dirLabel);
  int arrowTotalWidth = ARROW_GAP + ARROW_LENGTH + ARROW_HEAD_SIZE + ARROW_GAP;

  String name = stationName;
  if (suffix.length() > 0) {
    if (textWidth(name) + arrowTotalWidth + textWidth(suffix) > availableWidth) {
      if (dirLabel == 'Z') suffix = LABEL_ZENTRUM_SHORT;
      if (dirLabel == 'A') suffix = LABEL_AUSWAERTS_SHORT;
    }
    name = fitText(name, availableWidth - arrowTotalWidth - textWidth(suffix));
  } else {
    name = fitText(name, availableWidth);
  }

  // Vertikale Position nur am Namen ausrichten (Klammern des Seitenhinweises
  // haben Unterlaengen und wuerden den Text verschieben)
  int16_t nbx, nby;
  uint16_t nbw, nbh;
  display.getTextBounds(name, 0, 0, &nbx, &nby, &nbw, &nbh);
  int headerCursorY = boxCenterY - nby - nbh / 2;

  display.setCursor(nameX, headerCursorY);
  display.print(name);
  int headerX = nameX + nbw;

  if (suffix.length() > 0) {
    int arrowStartX = headerX + ARROW_GAP;
    int arrowEndX = arrowStartX + ARROW_LENGTH;
    display.fillRect(arrowStartX, boxCenterY - ARROW_THICKNESS / 2, ARROW_LENGTH, ARROW_THICKNESS, BLACK);
    display.fillTriangle(
      arrowEndX, boxCenterY - ARROW_HEAD_SIZE,
      arrowEndX, boxCenterY + ARROW_HEAD_SIZE,
      arrowEndX + ARROW_HEAD_SIZE, boxCenterY,
      BLACK
    );
    int suffixStartX = arrowEndX + ARROW_HEAD_SIZE + ARROW_GAP;
    display.setCursor(suffixStartX, headerCursorY);
    display.print(suffix);
    headerX = suffixStartX + textWidth(suffix);
  }

  if (isPage2) {
    display.setCursor(headerX + HEADER_HINT_SPACE, headerCursorY);
    display.print(PAGE2_HINT);
  }
}

// Zeitblock-Design: zeichnet Header und Abfahrtsliste in den Displayspeicher
// (ohne display.update()). Header: Stationsname, bei dirLabel mit "-> Richtung"
// ('Z' Zentrum, 'A' Auswaerts, 'H'/'R' Kennung, 0 = keine), auf Seite 2
// mit Hinweis "(2/2)" (isPage2). Bei stationNumber 1/2 steht die Nummer
// weiss in einem schwarzen Kaestchen vor dem Namen. minutes: Abfahrtszeit
// als Minuten bis zur Abfahrt. incidents: Warndreieck bei Stoerung/Ausfall.
// incidentDep: Abfahrt, deren Stoerungstext die erste Zeile zeigt (die
// Abfahrten folgen dann ab Zeile 2), nullptr = keine Stoerungszeile.
static void drawContent(const Departure departures[], int found,
                        const String& stationName, char dirLabel,
                        bool isPage2, bool minutes, bool incidents,
                        int stationNumber, const Departure* incidentDep) {
  display.setTextColor(BLACK);

  display.setFont(&FreeSansBold12pt7b);

  String time = getCurrentTime();

  int16_t rbx, rby;
  uint16_t rbw, rbh;
  display.getTextBounds("88:88", 0, 0, &rbx, &rby, &rbw, &rbh);

  // Kopfzeilenhoehe wie bisher (frueher Rahmen um die Uhr)
  int boxPaddingY = 6;
  int boxH = rbh + boxPaddingY * 2;
  int boxY = 2;
  int separatorY = boxY + boxH + 3;

  // Schwarze Uhr-Flaeche: y = 0 bis areaBottom (1 px weiss ueber der
  // Trennlinie), rechts bis zum Rand, linke Kante schraeg. Zeile fuer Zeile
  // gezeichnet, Versatz gerundet.
  int lastX = display.width() - 1;
  int areaBottom = separatorY - 2;
  int areaLeft = lastX - (rbw + CLOCK_PAD);
  for (int y = 0; y <= areaBottom; y++) {
    int x0 = areaLeft - (2 * y * CLOCK_SLANT + areaBottom) / (2 * areaBottom);
    display.fillRect(x0, y, display.width() - x0, 1, BLACK);
  }

  // Uhr weiss, die gezeichneten Ziffern mittig zur mittleren Breite der
  // Flaeche (vertikal ergibt boxPaddingY oben und unten gleichen Abstand)
  int16_t tbx, tby;
  uint16_t tbw, tbh;
  display.getTextBounds(time, 0, 0, &tbx, &tby, &tbw, &tbh);
  int areaMidLeft = areaLeft - CLOCK_SLANT / 2;
  int timeCursorX = areaMidLeft + (display.width() - areaMidLeft - tbw) / 2 - tbx;
  int timeCursorY = boxY + boxPaddingY - tby;
  display.setTextColor(WHITE);
  display.setCursor(timeCursorX, timeCursorY);
  display.print(time);
  display.setTextColor(BLACK);

  int boxCenterY = boxY + boxH / 2;

  // Header-Text endet vor der unteren linken Ecke der Uhr-Flaeche
  drawHeaderText(stationName, dirLabel, isPage2, stationNumber,
                 areaLeft - CLOCK_SLANT - HEADER_CLOCK_GAP, boxCenterY);

  display.fillRect(0, separatorY, display.width(), 3, BLACK);

  int rowHeight = 22;
  int yStart = separatorY + 3 + 17;

  // Aktuelle Minute seit 1970 fuer die Minuten-Anzeige (0 = Uhrzeit zeigen,
  // auch solange die Zeit noch nicht abgeglichen ist)
  long nowMinute = 0;
  if (minutes) {
    time_t now = ::time(nullptr);   // "time" ist oben die Uhrzeit (String)
    if (now > 1700000000) nowMinute = (long)(now / 60);
  }

  // Stoerungszeile: Dreieck, Linie und Text in Fett 8 pt (Text mit "..."
  // gekuerzt). Die Abfahrten ruecken eine Zeile nach unten.
  int firstRow = 0;
  if (incidentDep != nullptr && found > 0) {
    int y = yStart;
    drawIncidentTriangle(INCIDENT_ICON_X, y);
    display.setFont(&FreeSansBold8pt8b);
    // Text 1 px hoeher als das Dreieck, damit unter den Unterlaengen
    // 1 px Luft zur Linie bleibt
    display.setCursor(INCIDENT_TEXT_X, y - 1);
    display.print(incidentDep->line + ":");
    int textX = display.getCursorX() + INCIDENT_LABEL_GAP;
    display.setCursor(textX, y - 1);
    display.print(fitEllipsis(incidentDep->incident,
                              display.width() - INCIDENT_RIGHT_MARGIN - textX));
    // Linie unter der Stoerungszeile (Unterlaengen reichen bis y + 3)
    display.drawLine(0, y + 5, display.width(), y + 5, BLACK);
    firstRow = 1;
  }

  // Zeitblock: ab der Spitze der Uhr-Flaeche bis zum unteren Rand. Wie
  // unter der Kopflinie bleibt unter der Linie der Stoerungszeile 1 px weiss.
  int blockX = areaLeft - CLOCK_SLANT;
  int blockTop = (firstRow > 0) ? yStart + 7 : separatorY + 4;
  if (found > 0) {
    display.fillRect(blockX, blockTop, display.width() - blockX,
                     display.height() - blockTop, BLACK);
  }
  int contentLeft = blockX + (display.width() - blockX - TIME_BLOCK_CONTENT_W) / 2;
  int contentRight = contentLeft + TIME_BLOCK_CONTENT_W - 1;

  if (found == 0) {
    display.setFont(&FreeSans9pt8b);
    display.setCursor(5, yStart);
    display.print(isPage2 ? "Keine weiteren Abfahrten" : "Keine Abfahrten gefunden");
    return;
  }

  bool asMinutes = (nowMinute > 0);
  int destEnd = blockX - BLOCK_DEST_GAP;
  int destEndWarning = blockX - WARNING_DEST_GAP;

  for (int i = 0; i < found; i++) {
    int y = yStart + (i + firstRow) * rowHeight;

    // Trennlinie zur vorherigen Abfahrt (zur Stoerungszeile trennt deren Linie)
    if (i > 0) {
      int lineY = y - ROW_LINE_OFFSET;
      display.fillRect(0, lineY, blockX, 1, BLACK);
      display.fillRect(blockX, lineY, display.width() - blockX, 1, WHITE);
    }

    display.setFont(&FreeSans9pt8b);

    // Liniensymbol: S-/U-Bahn und Tram als Bitmap, Busse und unbekannte
    // Linien als generierter Rahmen mit Nummer (line_icons.h). Die Breite
    // variiert (max. 36 px), das Ziel beginnt trotzdem immer bei COL_DEST.
    drawLineIcon(display, COL_ICON, y - LINE_ICON_HEIGHT + ICON_Y_OFFSET,
                 departures[i].line, departures[i].isBus);
    // Der Text-Fallback fuer Bus-Icons setzt die Schrift zurueck
    display.setFont(&FreeSans9pt8b);
    display.setTextColor(BLACK);

    // Warndreieck bei Stoerung oder Ausfall (abschaltbar): links vom
    // Zeitblock, das Ziel endet dann davor
    bool warning = incidents &&
                   (departures[i].hasWarning || departures[i].cancelled);

    int destMaxWidth = (warning ? destEndWarning : destEnd) - COL_DEST - DEST_MARGIN;

    String dest = departures[i].multiDest
                      ? fitEvenly(departures[i].destination, destMaxWidth)
                      : fitText(departures[i].destination, destMaxWidth);
    display.setCursor(COL_DEST, y);
    display.print(dest);

    if (warning) drawWarningTriangle(blockX - WARNING_BLOCK_X, y);

    // Zeiten weiss im Zeitblock. Gezeichnete Ausdehnung des Textes merken
    // (fuer den Strich bei Ausfall)
    display.setTextColor(WHITE);
    int textLeft, textRight;
    display.setFont(&FreeSansBold9pt8b);
    if (asMinutes) {
      String number, suffix;
      int left, right;
      minutesText(departures[i], nowMinute, number, suffix, left, right);
      int cursorX = contentRight - right;
      textLeft = cursorX + left;
      textRight = cursorX + right;
      display.setFont(&FreeSansBold9pt8b);
      display.setCursor(cursorX, y);
      display.print(number);
      if (suffix.length() > 0) {
        display.setFont(&FreeSans9pt8b);
        display.print(suffix);
      }
    } else {
      // Abfahrtszeit fett, erste gezeichnete Spalte bei contentLeft
      int16_t tbx, tby;
      uint16_t tbw, tbh;
      display.getTextBounds(departures[i].time, 0, y, &tbx, &tby, &tbw, &tbh);
      int cursorX = contentLeft - tbx;
      textLeft = contentLeft;
      textRight = contentLeft + tbw - 1;
      display.setCursor(cursorX, y);
      display.print(departures[i].time);
    }

    if (departures[i].cancelled) {
      // Ausfall: Uhrzeit bzw. Minuten durchstreichen. Strich an den
      // tatsaechlich gezeichneten Zeichen ausrichten (die Schrift hat links
      // einen Vorlauf), Hoehe: Mitte der Ziffern in der fetten Schrift
      int16_t tbx, tby;
      uint16_t tbw, tbh;
      display.setFont(&FreeSansBold9pt8b);
      display.getTextBounds("0", 0, y, &tbx, &tby, &tbw, &tbh);
      int strikeY = tby + tbh / 2;
      display.drawLine(textLeft - STRIKE_OVERHANG, strikeY,
                       textRight + STRIKE_OVERHANG, strikeY, WHITE);

    } else if (!asMinutes) {
      // Verspaetung in 8 pt, davor ein Leerzeichen in 9 pt
      String delay = delayText(departures[i]);
      if (delay.length() > 0) {
        display.setFont(&FreeSans9pt8b);
        display.print(" ");
        display.setFont(&FreeSans8pt8b);
        display.print(delay);
      }
    }
    display.setTextColor(BLACK);
  }
}

// Klassisches Design (Aussehen wie 2.7.0): Uhr im Rahmen, Strich "|" vor
// der Zeit, Linien zwischen den Abfahrten, Verspaetung fett 9 pt. Einzige
// Abweichung: die Minuten-Anzeige nutzt minutesText() (nur Minuten, ab
// 1000 Minuten "999+ min"), linksbuendig ab CLASSIC_COL_TIME.
// Parameter wie drawContent().
static void drawContentClassic(const Departure departures[], int found,
                               const String& stationName, char dirLabel,
                               bool isPage2, bool minutes, bool incidents,
                               int stationNumber, const Departure* incidentDep) {
  display.setTextColor(BLACK);
  display.setFont(&FreeSansBold12pt7b);

  String time = getCurrentTime();

  int16_t rbx, rby;
  uint16_t rbw, rbh;
  display.getTextBounds("88:88", 0, 0, &rbx, &rby, &rbw, &rbh);

  int boxPaddingY = 6;
  int boxW = rbw + CLASSIC_CLOCK_PAD_X * 2;
  int boxH = rbh + boxPaddingY * 2;
  int boxX = display.width() - boxW - 5;
  int boxY = 2;

  display.drawRect(boxX, boxY, boxW, boxH, BLACK);

  int16_t tbx, tby;
  uint16_t tbw, tbh;
  display.getTextBounds(time, 0, 0, &tbx, &tby, &tbw, &tbh);
  display.setCursor(boxX + (boxW - tbw) / 2, boxY + boxPaddingY - tby);
  display.print(time);

  int boxCenterY = boxY + boxH / 2;
  drawHeaderText(stationName, dirLabel, isPage2, stationNumber,
                 boxX - HEADER_CLOCK_GAP, boxCenterY);

  int separatorY = boxY + boxH + 3;
  display.fillRect(0, separatorY, display.width(), 3, BLACK);

  int rowHeight = 22;
  int yStart = separatorY + 3 + 17;

  // Aktuelle Minute seit 1970 fuer die Minuten-Anzeige (0 = Uhrzeit zeigen,
  // auch solange die Zeit noch nicht abgeglichen ist)
  long nowMinute = 0;
  if (minutes) {
    time_t now = ::time(nullptr);   // "time" ist oben die Uhrzeit (String)
    if (now > 1700000000) nowMinute = (long)(now / 60);
  }

  // Stoerungszeile: Dreieck, Linie und Text in Fett 8 pt (Text mit "..."
  // gekuerzt). Die Abfahrten ruecken eine Zeile nach unten.
  int firstRow = 0;
  if (incidentDep != nullptr && found > 0) {
    int y = yStart;
    drawIncidentTriangle(INCIDENT_ICON_X, y);
    display.setFont(&FreeSansBold8pt8b);
    display.setCursor(INCIDENT_TEXT_X, y);
    display.print(incidentDep->line + ":");
    int textX = display.getCursorX() + INCIDENT_LABEL_GAP;
    display.setCursor(textX, y);
    display.print(fitEllipsis(incidentDep->incident,
                              display.width() - INCIDENT_RIGHT_MARGIN - textX));
    display.drawLine(0, y + 6, display.width(), y + 6, BLACK);
    firstRow = 1;
  }

  if (found == 0) {
    display.setFont(&FreeSans9pt8b);
    display.setCursor(5, yStart);
    display.print(isPage2 ? "Keine weiteren Abfahrten" : "Keine Abfahrten gefunden");
    return;
  }

  bool asMinutes = (nowMinute > 0);

  for (int i = 0; i < found; i++) {
    int y = yStart + (i + firstRow) * rowHeight;

    display.setFont(&FreeSans9pt8b);
    drawLineIcon(display, COL_ICON, y - LINE_ICON_HEIGHT + ICON_Y_OFFSET,
                 departures[i].line, departures[i].isBus);
    // Der Text-Fallback fuer Bus-Icons setzt die Schrift zurueck
    display.setFont(&FreeSans9pt8b);
    display.setTextColor(BLACK);

    // Warndreieck bei Stoerung oder Ausfall (abschaltbar) an fester Stelle
    // links vom Trennstrich - das Ziel endet dann davor
    bool warning = incidents &&
                   (departures[i].hasWarning || departures[i].cancelled);

    int destMaxWidth = (warning ? CLASSIC_WARNING_DEST_END : CLASSIC_COL_PIPE2)
                       - COL_DEST - DEST_MARGIN;
    String dest = departures[i].multiDest
                      ? fitEvenly(departures[i].destination, destMaxWidth)
                      : fitText(departures[i].destination, destMaxWidth);
    display.setCursor(COL_DEST, y);
    display.print(dest);

    if (warning) drawWarningTriangle(CLASSIC_WARNING_ICON_X, y);

    display.setCursor(CLASSIC_COL_PIPE2, y);
    display.print("|");

    // Gezeichnete Ausdehnung des Textes merken (fuer den Strich bei Ausfall)
    int textLeft, textRight;
    if (asMinutes) {
      // Zahl bzw. "jetzt" fett, " min" normal
      String number, suffix;
      int left, right;
      minutesText(departures[i], nowMinute, number, suffix, left, right);
      textLeft = CLASSIC_COL_TIME + left;
      textRight = CLASSIC_COL_TIME + right;
      display.setFont(&FreeSansBold9pt8b);
      display.setCursor(CLASSIC_COL_TIME, y);
      display.print(number);
      display.setFont(&FreeSans9pt8b);
      display.print(suffix);
    } else {
      int16_t bx, by;
      uint16_t bw, bh;
      display.getTextBounds(departures[i].time, CLASSIC_COL_TIME, y, &bx, &by, &bw, &bh);
      textLeft = bx;
      textRight = bx + bw - 1;
      display.setCursor(CLASSIC_COL_TIME, y);
      display.print(departures[i].time);
    }

    if (departures[i].cancelled) {
      // Ausfall: Uhrzeit bzw. Minuten durchstreichen, Hoehe: Mitte der
      // Ziffern (normale Schrift)
      int16_t bx, by;
      uint16_t bw, bh;
      display.setFont(&FreeSans9pt8b);
      display.getTextBounds("0", CLASSIC_COL_TIME, y, &bx, &by, &bw, &bh);
      int strikeY = by + bh / 2;
      display.drawLine(textLeft - STRIKE_OVERHANG, strikeY,
                       textRight + STRIKE_OVERHANG, strikeY, BLACK);
    } else if (!asMinutes) {
      // Verspaetung fett, davor ein Leerzeichen in normaler Schrift
      String delay = delayText(departures[i]);
      if (delay.length() > 0) {
        display.print(" ");
        display.setFont(&FreeSansBold9pt8b);
        display.print(delay);
        display.setFont(&FreeSans9pt8b);
      }
    }

    if (i < found - 1) {
      display.drawLine(0, y + 6, display.width(), y + 6, BLACK);
    }
  }
}

// ============================================================
// Oeffentliche Funktionen
// ============================================================

void displayInit() {
  display.landscape();
}

void displaySetDesign(uint8_t design) {
  departureDesign = (design == DESIGN_CLASSIC) ? DESIGN_CLASSIC : DESIGN_ZEITBLOCK;
}

// Startbildschirm: Projektname, Verkehrsmittel-Symbole, Firmware-Version
// (inkl. Zusatz einer Erweiterung). Bleibt stehen, bis das .ino den ersten richtigen Bildschirm
// zeichnet (siehe SPLASH_DURATION_MS in config.h).
void displayShowSplash(const char* firmwareVersion) {
  display.fastmodeOff();
  display.clearMemory();
  display.setTextColor(BLACK);

  // Titel weiss auf schwarzem Balken
  display.fillRect(0, 0, display.width(), SPLASH_BAR_HEIGHT, BLACK);
  display.setTextColor(WHITE);
  display.setFont(&FreeSansBold12pt7b);
  printCentered(SPLASH_TITLE, 27);
  display.setTextColor(BLACK);

  // Verkehrsmittel-Symbole in einer Reihe, mittig
  int rowWidth = SPLASH_ICON_GAP * (SPLASH_ICON_COUNT - 1);
  for (uint8_t i = 0; i < SPLASH_ICON_COUNT; i++) rowWidth += SPLASH_ICONS[i].width;
  int x = (display.width() - rowWidth) / 2;
  for (uint8_t i = 0; i < SPLASH_ICON_COUNT; i++) {
    display.drawXBitmap(x, SPLASH_ICON_TOP, SPLASH_ICONS[i].bits,
                        SPLASH_ICONS[i].width, SPLASH_ICON_HEIGHT, BLACK);
    x += SPLASH_ICONS[i].width + SPLASH_ICON_GAP;
  }

  display.setFont(&FreeSansBold9pt8b);
  printCentered("Version " + String(firmwareVersion), SPLASH_VERSION_Y);

  display.update();
}

// Abfahrtsansicht im eingestellten Design (displaySetDesign)
static void drawDepartures(const Departure departures[], int found,
                           const String& stationName, char dirLabel,
                           bool isPage2, bool minutes, bool incidents,
                           int stationNumber, const Departure* incidentDep) {
  if (departureDesign == DESIGN_CLASSIC) {
    drawContentClassic(departures, found, stationName, dirLabel, isPage2, minutes,
                       incidents, stationNumber, incidentDep);
  } else {
    drawContent(departures, found, stationName, dirLabel, isPage2, minutes,
                incidents, stationNumber, incidentDep);
  }
}

void displayShowDepartures(const Departure departures[], int found,
                           const String& stationName, char dirLabel,
                           bool isPage2, bool minutes, bool incidents,
                           bool fullRefresh, int stationNumber,
                           const Departure* incidentDep) {
  if (fullRefresh) {
    display.fastmodeOff();
    display.clearMemory();
    drawDepartures(departures, found, stationName, dirLabel, isPage2, minutes,
                   incidents, stationNumber, incidentDep);
    display.update();
  } else {
    // Fast Mode: zweimal hintereinander aktualisieren, verbessert den
    // Kontrast pro Update und wirkt Grauschleier entgegen
    display.fastmodeOn();
    display.clearMemory();
    drawDepartures(departures, found, stationName, dirLabel, isPage2, minutes,
                   incidents, stationNumber, incidentDep);
    display.update();
    display.update();
  }
}

// WLAN-Fehlerbildschirm: Netzname, vermutete Ursache und ggf. ein Hinweis
// (Texte aus wifi_diag.cpp, bereits Latin-1). hint "" = keine Hinweiszeile.
void displayShowWifiError(const char* ssid, const char* reason, const char* hint,
                          bool retrying) {
  display.fastmodeOff();
  display.clearMemory();

  display.setTextColor(BLACK);
  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(5, 30);
  display.print("Kein WLAN");

  int maxTextWidth = display.width() - 10;

  display.setFont(&FreeSans9pt8b);
  display.setCursor(5, 55);
  display.print(fitText("Netz: " + utf8ToLatin1(String(ssid)), maxTextWidth));

  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(5, 75);
  display.print(fitText(reason, maxTextWidth));

  display.setFont(&FreeSans9pt8b);
  if (hint != nullptr && hint[0] != '\0') {
    display.setCursor(5, 95);
    display.print(fitText(hint, maxTextWidth));
  }

  display.setCursor(5, 118);
  display.print(retrying ? "Automatischer Neuversuch..." : "Warte auf Einrichtung...");

  display.update();
}

void displayShowApiError() {
  display.fastmodeOff();
  display.clearMemory();

  display.setTextColor(BLACK);
  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(5, 30);
  display.print("API nicht erreichbar");

  display.setFont(&FreeSans9pt8b);
  display.setCursor(5, 55);
  display.print("MVG-Abfahrten aktuell");
  display.setCursor(5, 75);
  display.print("nicht abrufbar.");

  display.setCursor(5, 105);
  display.print("Erneuter Versuch alle 10s...");

  display.update();
}

// Zeichnet den QR-Code. Wird von esp_qrcode_generate() WAEHREND der
// Erzeugung aufgerufen - die QR-Daten sind nur innerhalb dieses Callbacks
// gueltig. Die gezeichnete Kantenlaenge landet in qrDrawnSize (0 = Fehler).
static int qrDrawnSize = 0;
// Feste Modulgroesse und obere Kante (0 bzw. -1 = passend zu QR_AREA_SIZE,
// senkrecht mittig). Setzt drawQr() vor der Erzeugung.
static int qrFixedScale = 0;
static int qrFixedTop = -1;

static void drawQrCallback(esp_qrcode_handle_t qrcode) {
  int moduleCount = esp_qrcode_get_size(qrcode);
  int scale = qrFixedScale > 0 ? qrFixedScale : QR_AREA_SIZE / moduleCount;
  if (scale < 1) scale = 1;
  int qrPixelSize = moduleCount * scale;

  int qrX = QR_MARGIN;
  int qrY = qrFixedTop >= 0 ? qrFixedTop : (display.height() - qrPixelSize) / 2;

  for (int y = 0; y < moduleCount; y++) {
    for (int x = 0; x < moduleCount; x++) {
      if (esp_qrcode_get_module(qrcode, x, y)) {
        display.fillRect(qrX + x * scale, qrY + y * scale, scale, scale, BLACK);
      }
    }
  }
  qrDrawnSize = qrPixelSize;
}

// Maskiert Sonderzeichen fuer das WLAN-QR-Format (\ ; , : " mit "\" davor),
// sonst werden SSIDs/Passwoerter mit diesen Zeichen falsch gelesen
static String escapeWifiQr(const char* text) {
  String out;
  for (const char* p = text; *p; p++) {
    if (*p == '\\' || *p == ';' || *p == ',' || *p == ':' || *p == '"') {
      out += '\\';
    }
    out += *p;
  }
  return out;
}

// QR-Code links auf dem Display zeichnen (QR-Generator aus dem ESP32-Core,
// ESP-IDF-Komponente esp_qrcode; die Version waehlt er selbst, hoechstens
// QR_MAX_VERSION). scale/top: feste Modulgroesse und obere Kante (0 bzw.
// -1 = so gross wie QR_AREA_SIZE erlaubt, senkrecht mittig). Rueckgabe:
// gezeichnete Kantenlaenge in Pixeln, 0 = Fehler (dann steht "QR-Fehler" an
// seiner Stelle).
static int drawQr(const String& payload, int scale = 0, int top = -1) {
  qrFixedScale = scale;
  qrFixedTop = top;
  esp_qrcode_config_t cfg = {};
  cfg.display_func = drawQrCallback;
  cfg.max_qrcode_version = QR_MAX_VERSION;
  cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;

  qrDrawnSize = 0;
  esp_err_t err = esp_qrcode_generate(&cfg, payload.c_str());
  if (err != ESP_OK || qrDrawnSize == 0) {
    Serial.print("QR-Code konnte nicht erzeugt werden, Fehler: ");
    Serial.println((int)err);
    display.setFont(&FreeSans9pt8b);
    display.setCursor(QR_MARGIN, 70);
    display.print("QR-Fehler");
    return 0;
  }
  return qrDrawnSize;
}

void displayShowWifiQr(const char* title, const char* qrWlanSsid,
                       const char* qrWlanPassword) {
  display.fastmodeOff();
  display.clearMemory();
  display.setTextColor(BLACK);

  // QR-Code-Inhalt: Standard-Format fuers automatische Verbinden per Scan.
  // Bleibt UTF-8 (nicht utf8ToLatin1) - so erwarten es die Handys.
  String qrPayload = "WIFI:T:WPA;S:" + escapeWifiQr(qrWlanSsid) +
                     ";P:" + escapeWifiQr(qrWlanPassword) + ";;";

  drawQr(qrPayload);

  // Text rechts neben dem QR-Bereich (feste Position, unabhaengig von der
  // gewaehlten QR-Version)
  int textX = QR_MARGIN + QR_AREA_SIZE + 12;
  int maxTextWidth = display.width() - textX - 5;

  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(textX, 20);
  display.print(fitText(utf8ToLatin1(String(title)), maxTextWidth));

  display.setFont(&FreeSans9pt8b);

  display.setCursor(textX, 45);
  display.print("SSID:");
  display.setCursor(textX, 62);
  display.print(fitText(utf8ToLatin1(String(qrWlanSsid)), maxTextWidth));

  display.setCursor(textX, 85);
  display.print("Passwort:");
  display.setCursor(textX, 102);
  display.print(fitText(utf8ToLatin1(String(qrWlanPassword)), maxTextWidth));

  display.update();
}

// Einstellungen/Info: kleiner QR-Code zum Portal links oben, Version
// darunter; rechts IP-Adresse, bis wann das Portal offen ist, WLAN-Name,
// Signal und Laufzeit (Momentaufnahme beim Aufruf).
void displayShowInfo(const char* firmwareVersion, const char* portalAddress,
                     const char* portalUntil) {
  display.fastmodeOff();
  display.clearMemory();
  display.setTextColor(BLACK);

  String url = "http://" + String(portalAddress) + "/";
  int qrSize = drawQr(url, INFO_QR_SCALE, INFO_QR_TOP);
  if (qrSize == 0) qrSize = QR_AREA_SIZE / 2;   // "QR-Fehler" steht dort
  int textX = QR_MARGIN + qrSize + INFO_TEXT_GAP;
  int maxTextWidth = display.width() - textX - 2;

  // Version zentriert unter dem QR-Code. Passt sie nicht in die Spalte
  // (z.B. mit Zusatz "-privat"), Zusatz ab "-" in eine zweite Zeile.
  display.setFont(&FreeSans9pt8b);
  String version = "v" + String(firmwareVersion);
  String version2 = "";
  int dash = version.indexOf('-');
  if (textWidth(version) > qrSize && dash > 0) {
    version2 = version.substring(dash + 1);
    version = version.substring(0, dash);
  }
  int versionY = INFO_QR_TOP + qrSize + 20;
  int columnWidth = textX - QR_MARGIN - 2;
  version = fitText(version, columnWidth);
  display.setCursor(QR_MARGIN + max(0, (qrSize - (int)textWidth(version)) / 2), versionY);
  display.print(version);
  if (version2.length() > 0) {
    version2 = fitText(version2, columnWidth);
    display.setCursor(QR_MARGIN + max(0, (qrSize - (int)textWidth(version2)) / 2),
                      versionY + INFO_LINE_HEIGHT);
    display.print(version2);
  }

  // Titel und IP-Adresse fett
  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(textX, 16);
  display.print("Einstellungen/Info");
  display.setCursor(textX, 38);
  display.print(portalAddress);

  display.setFont(&FreeSans9pt8b);
  int y = 56;
  display.setCursor(textX, y);
  if (portalUntil != nullptr && portalUntil[0] != '\0') {
    display.print("Portal offen bis ");
    display.print(portalUntil);
  } else {
    display.print("Portal 30 Min. offen");
  }

  y += INFO_LINE_HEIGHT;
  display.setCursor(textX, y);
  bool connected = WiFi.status() == WL_CONNECTED;
  String ssid = connected ? utf8ToLatin1(WiFi.SSID()) : String("--");
  display.print(fitText("WLAN: " + ssid, maxTextWidth));

  // Bewertung und Wert, z.B. "Signal: gut, -64 dBm"
  y += INFO_LINE_HEIGHT;
  display.setCursor(textX, y);
  String signal = "Signal: --";
  if (connected) {
    int rssi = WiFi.RSSI();
    signal = "Signal: " + String(wifiQualityText(rssi)) + ", " + String(rssi) + " dBm";
  }
  display.print(fitText(signal, maxTextWidth));

  // Laufzeit seit dem Start: "3 T 4 h", unter einem Tag "5 h 12 min"
  y += INFO_LINE_HEIGHT;
  display.setCursor(textX, y);
  unsigned long minutesUp = (unsigned long)(uptimeMs() / 60000ULL);
  unsigned long days = minutesUp / 1440;
  unsigned long hours = (minutesUp / 60) % 24;
  String uptime;
  if (days > 0) uptime = String(days) + " T " + String(hours) + " h";
  else uptime = String(hours) + " h " + String(minutesUp % 60) + " min";
  display.print("Laufzeit: " + uptime);

  display.update();
}

// Ersteinrichtung: QR-Code links, rechts Hinweis und Adresse. Die
// Textspalte beginnt direkt neben dem tatsaechlich gezeichneten QR-Code.
void displayShowPortalSetup(const char* url, const char* address) {
  display.fastmodeOff();
  display.clearMemory();
  display.setTextColor(BLACK);

  int qrSize = drawQr(String(url));
  int textX = QR_MARGIN + (qrSize > 0 ? qrSize : QR_AREA_SIZE) + 12;

  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(textX, 24);
  display.print("Einrichtung");

  display.setFont(&FreeSans9pt8b);
  display.setCursor(textX, 50);
  display.print("QR-Code scannen");
  display.setCursor(textX, 68);
  display.print("oder im Browser");
  display.setCursor(textX, 86);
  display.print("(gleiches WLAN):");

  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(textX, 108);
  display.print(address);

  display.update();
}

// Firmware-Upload im Portal laeuft (bleibt bis zum Neustart stehen)
void displayShowUpdate() {
  display.fastmodeOff();
  display.clearMemory();
  display.setTextColor(BLACK);

  display.setFont(&FreeSansBold9pt8b);
  display.setCursor(5, 30);
  display.print("Firmware-Update l\xE4" "uft");

  display.setFont(&FreeSans9pt8b);
  display.setCursor(5, 58);
  display.print("Bitte nicht vom Strom trennen.");
  display.setCursor(5, 84);
  display.print("Danach startet das Display");
  display.setCursor(5, 102);
  display.print("von selbst neu.");

  display.update();
}
