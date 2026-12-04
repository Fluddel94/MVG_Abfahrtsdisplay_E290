// online_update.h
// Update per Knopfdruck im Portal: neueste Version auf GitHub ermitteln und
// mit der installierten vergleichen. Nur auf Knopfdruck, nie von selbst.
//
// Ohne GitHub-API (Abruflimits, JSON): https://github.com/<Repo>/releases/latest
// antwortet mit einer Weiterleitung auf die Seite des neuesten Releases
// (.../releases/tag/v2.7.0), die Version steht in dieser Adresse. Vorab-
// Versionen sind nie "latest". Ohne Release leitet GitHub auf .../releases
// weiter, ein privates oder fehlendes Repository antwortet mit 404.
// Geladen wird dann .../releases/download/<Tag>/firmware.bin genau dieses
// Tags (Herunterladen und Schreiben: portal.cpp).
//
// GitHub sieht dabei nur die IP-Adresse des Anschlusses.
//
// Diese Datei ist reine Datenlogik (ohne Netzwerk) und hat native Tests
// (Testumgebung, test_update.cpp).
#pragma once
#include <Arduino.h>

// Name der Datei im Release, die das Geraet installiert
#define UPDATE_FIRMWARE_FILE "firmware.bin"

// MAJOR.MINOR.PATCH mit optionaler Vorab-Kennung ("-dev", "-rc.1")
struct FwVersion {
  int major = 0;
  int minor = 0;
  int patch = 0;
  String pre;   // ohne "-", leer = Release
};

// false, wenn der Text keine solche Version ist (ein "v" vorn ist erlaubt;
// "+build" am Ende wird ignoriert)
bool parseFwVersion(const String& text, FwVersion& out);

// <0, 0, >0 nach Semantic Versioning: 2.7.0-dev < 2.7.0-rc.1 < 2.7.0 < 2.7.1
int compareFwVersions(const FwVersion& a, const FwVersion& b);

enum UpdateCheckStatus {
  UPDATE_AVAILABLE,       // neueres Release als die installierte Firmware
  UPDATE_CURRENT,         // installiert = neuestes Release
  UPDATE_NEWER_INSTALLED, // installiert ist neuer (Entwicklungsstand)
  UPDATE_NO_RELEASE,      // Repository hat noch kein Release
  UPDATE_NOT_FOUND,       // 404: Repository privat oder nicht vorhanden
  UPDATE_NO_CONNECTION,   // keine Antwort (WLAN, Internet, Zeitlimit)
  UPDATE_UNEXPECTED,      // jede andere Antwort
};

struct UpdateCheckResult {
  UpdateCheckStatus status = UPDATE_UNEXPECTED;
  String latest;   // z.B. "2.7.0" (wenn ein Release gefunden wurde)
  String tag;      // z.B. "v2.7.0"
};

String updateLatestUrl(const char* repository);
String updateFirmwareUrl(const char* repository, const String& tag);
String updateNotesUrl(const char* repository, const String& tag);

// Wertet die Antwort auf GET updateLatestUrl() aus (Weiterleitung NICHT
// folgen): httpCode wie vom HTTPClient (negativ = keine Verbindung),
// location = Inhalt des Location-Headers.
UpdateCheckResult evaluateLatestRelease(int httpCode, const String& location,
                                        const char* repository, const String& installed);

// Kurzname fuer Portal und seriellen Monitor: "available", "current",
// "newer", "none", "notfound", "offline", "error"
const char* updateStatusName(UpdateCheckStatus status);
