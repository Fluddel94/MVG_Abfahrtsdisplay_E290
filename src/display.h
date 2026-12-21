// display.h
// Alles, was auf das E-Ink-Display gezeichnet wird. Einzige Datei, die die
// Display-Library (heltec-eink-modules) einbindet.
#pragma once
#include <Arduino.h>
#include "mvg_api.h"

// Display initialisieren (einmalig in setup())
void displayInit();

// Design der Abfahrtsansicht (Portal "Anzeige", DISPLAY_DESIGN in config.h),
// gilt ab dem naechsten displayShowDepartures(). Unbekannte Werte = Zeitblock.
#define DESIGN_ZEITBLOCK 0   // schwarzer Zeitblock rechts (ab 2.8.0)
#define DESIGN_CLASSIC   1   // Uhr im Rahmen, Strich vor der Zeit (bis 2.7.0)
void displaySetDesign(uint8_t design);

// Startbildschirm mit Projektname und Firmware-Version
void displayShowSplash(const char* firmwareVersion);

// Abfahrtsansicht zeichnen.
// dirLabel: Richtung im Header "Station -> ..." - 'Z' Zentrum, 'A'
//   Auswaerts (ggf. Kurzform), 'H'/'R' die Kennung, 0 = nur Stationsname.
// isPage2: Seitenhinweis "(2/2)" hinter dem Header.
// minutes: Abfahrtszeit als Minuten bis zur Abfahrt ("4 min", "jetzt",
//   ab 1000 Minuten "999+ min"); false: Uhrzeit mit Verspaetung.
// incidents: Warndreieck bei Stoerung/Ausfall (links vom Zeitblock);
//   false: keins, ausgefallene Fahrten nur durchgestrichen.
// stationNumber = 1 oder 2: Nummer im schwarzen Kaestchen vor dem Namen
//   (nur bei zwei Stationen), 0 = ohne.
// incidentDep: erste Zeile = Stoerungstext dieser Abfahrt (Dreieck, "S2:",
//   Text mit "..." gekuerzt), die Abfahrten folgen darunter (dann hoechstens
//   3 uebergeben). nullptr = keine Stoerungszeile.
// fullRefresh = true: sauberer Full Refresh, false: Fast Mode (schneller,
//   doppeltes Update gegen Grauschleier).
void displayShowDepartures(const Departure departures[], int found,
                           const String& stationName, char dirLabel,
                           bool isPage2, bool minutes, bool incidents,
                           bool fullRefresh, int stationNumber = 0,
                           const Departure* incidentDep = nullptr);

// Fehlerbildschirme
// WLAN-Fehler mit vermuteter Ursache und optionalem Hinweis ("" = keiner),
// Texte siehe wifi_diag.h. retrying = true: unterste Zeile "Automatischer
// Neuversuch...", false: "Warte auf Einrichtung..." (keine WLAN-Daten).
void displayShowWifiError(const char* ssid, const char* reason, const char* hint,
                          bool retrying);
void displayShowApiError();

// QR-Code + Zugangsdaten fuer ein WLAN (z.B. Gast-WLAN). title,
// qrWlanSsid und qrWlanPassword in UTF-8.
void displayShowWifiQr(const char* title, const char* qrWlanSsid,
                       const char* qrWlanPassword);

// Einstellungen/Info (Momentaufnahme beim Aufruf): QR-Code zum Portal,
// Version, IP-Adresse, WLAN-Name, Signal, Laufzeit. portalAddress: IP-
// Adresse ohne "http://", portalUntil: Uhrzeit "HH:MM", zu der das Portal
// schliesst ("" = unbekannt).
void displayShowInfo(const char* firmwareVersion, const char* portalAddress,
                     const char* portalUntil);

// Firmware-Upload im Portal laeuft
void displayShowUpdate();

// Ersteinrichtung (noch keine Station): QR-Code mit der Portal-Adresse plus
// Adresse im Klartext (ohne "http://")
void displayShowPortalSetup(const char* url, const char* address);
