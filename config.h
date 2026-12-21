// config.h
// Zentrale Konfiguration. Oben: Standardwerte der Geraete-Einstellungen
// (Schritt 1-3 plus optionale Zusatzfunktionen). Darunter: Konstanten, die
// fuer alle Geraete gleich sind, und eine Pruefung der Standardwerte.
// Zugangsdaten gehoeren NICHT hierher, sondern (optional) in secrets.h.
// Layout-Konstanten (Pixelpositionen) liegen direkt in src/display.cpp.
#pragma once

// ============================================================
// STANDARDWERTE DER GERAETE-EINSTELLUNGEN
// Die Einstellungen werden im Geraet gespeichert (NVS, siehe
// src/settings.cpp). Die Werte hier gelten nur, solange dort noch nichts
// gespeichert ist - gespeicherte Werte haben immer Vorrang.
// Schritt 1-3 der Reihe nach durchgehen. WLAN-Zugangsdaten stehen nicht
// hier, sondern (optional) in secrets.h.
// ============================================================

// ------------------------------------------------------------
// SCHRITT 1: STATION
// ------------------------------------------------------------
// globalId der Haltestelle, Format "de:09162:2". Normalerweise leer lassen:
// Dann oeffnet das Geraet beim ersten Start das Einstellungsportal, dort
// wird die Station per Namenssuche gewaehlt. Wer selbst vorbelegen will:
// ID aus der Haltestellenliste haltestellen/Haltestellen_Suche_s26.csv
// (Spalte "Globale ID", siehe README Abschnitt "Station finden").

#define STATION_GLOBAL_ID ""   // z.B. "de:09162:2" = Marienplatz

// Optionale zweite Station, normalerweise leer lassen und im
// Einstellungsportal waehlen. Linien je Station waehlt man nur im Portal.
// Eine Taste mit der Belegung "Station 2" zeigt sie (Standard: linke Taste),
// nach STATION_AUTO_RESET_MS (30 s) zurueck zu Station 1.
#define STATION2_GLOBAL_ID ""

// ------------------------------------------------------------
// SCHRITT 2: RICHTUNGSANZEIGE
// ------------------------------------------------------------
// 0 = alle Richtungen gemischt, Header nur Stationsname.
//     -> 2a und 2b ueberspringen.
// 1 = umschaltbar: eine Richtung (Zentrum oder Auswaerts), Header
//     "Station -> Richtung". Eine Taste mit der Belegung "Richtung
//     wechseln" (Standard: linke Taste) schaltet um, nach
//     DIRECTION_AUTO_RESET_MS (30 s) zurueck zur Standardansicht. Gilt nur
//     ohne STATION2_GLOBAL_ID. "Nur H/R" und "je Linie" gibt es im Portal.
//     Sinnvoll an Stationen ausserhalb der Innenstadt.
#define FEATURE_DIRECTION_VIEW 0

// 2a) NUR bei FEATURE_DIRECTION_VIEW 1 (sonst ohne Wirkung):
//     Welcher API-Marker faehrt Richtung Zentrum?
//     1 = ":H:" ist Richtung Zentrum, 0 = ":R:" ist Richtung Zentrum.
//     Die MVG-API kennzeichnet die Fahrtrichtung in der lineId nur mit
//     ":H:"/":R:" (empirisch ermittelt, nicht offiziell dokumentiert) -
//     welche davon Richtung Zentrum ist, haengt von Linie und Station ab.
//     Pruefen: API-Antwort im Browser oeffnen und lineId mit destination
//     vergleichen (siehe README).
#define ZENTRUM_IS_H 1

// 2b) NUR bei FEATURE_DIRECTION_VIEW 1 (sonst ohne Wirkung):
//     Standardansicht: 1 = Zentrum, 0 = Auswaerts
#define DEFAULT_VIEW_ZENTRUM 1

// ------------------------------------------------------------
// SCHRITT 3: VERKEHRSMITTEL (1 = anzeigen, 0 = ausblenden)
// ------------------------------------------------------------
// Mindestens eines muss 1 sein. Gefiltert wird schon beim Abruf (API-
// Parameter transportTypes), die Liste wird durch ausgeblendete
// Verkehrsmittel also nicht kuerzer.
#define SHOW_SBAHN 1
#define SHOW_UBAHN 1
#define SHOW_TRAM  1
#define SHOW_BUS   1   // Stadtbusse (MVG) und Regionalbusse (MVV)
#define SHOW_BAHN  0   // Regionalzuege, angezeigt z.B. als "RB56" / "RE5"

// ------------------------------------------------------------
// SCHRITT 4: ABFAHRTSZEIT
// ------------------------------------------------------------
// Design der Abfahrtsansicht:
// 0 = Modern: Uhr und Abfahrtszeiten weiss auf schwarzem Block rechts
// 1 = Klassisch (wie bis 2.7.0): Uhr im Rahmen, Strich vor der Zeit
// Standardwert, im Portal unter "Anzeige" einstellbar.
#define DISPLAY_DESIGN 0

// 0 = Uhrzeit mit Verspaetung ("10:34 +2")
// 1 = Minuten bis zur Abfahrt, Verspaetung eingerechnet ("4 min", "jetzt";
//     ab 1000 Minuten "999+ min")
#define SHOW_MINUTES 0

// 1 = Warndreieck bei Stoerungen und Ausfaellen (vor der Uhrzeit bzw.
//     rechts neben den Minuten);
// 0 = keins, ausgefallene Fahrten nur mit durchgestrichener Zeit.
// Standardwert, im Portal unter "Anzeige" einstellbar.
#define SHOW_INCIDENTS 1
// Nur mit SHOW_INCIDENTS 1: 1 = Stoerungstext der naechsten gestoerten
// Abfahrt (unter den ersten drei) in der ersten Zeile, darunter drei
// Abfahrten - gilt fuer Station 1 (auch Richtungsansicht), nicht fuer
// Seite 2 und Station 2. 0 = nur Warndreieck. Standardwert, im Portal unter
// "Anzeige" einstellbar.
#define SHOW_INCIDENT_TEXT 1

// ============================================================
// ZUSATZFUNKTIONEN (optional, standardmaessig aus)
// ============================================================

// --- WLAN-QR-Code ---
// 1 = kurzer Druck auf die mittlere Taste zeigt 60 s lang einen QR-Code zum
//     Verbinden mit einem WLAN (z.B. Gast-WLAN) plus SSID/Passwort.
//     Zugangsdaten (Standardwerte) in secrets.h (qrWlanSsid,
//     qrWlanPassword).
// 0 = aus: mittlere Taste kurz = Seite 2. Der Log-Screen (langer Druck)
//     bleibt verfuegbar.
#define FEATURE_WIFI_QR 0

// Ueberschrift neben dem QR-Code. Passt bis ca. 13 Zeichen in Fettschrift.
// Normaler Text, Umlaute direkt schreiben (UTF-8, z.B. "Gäste-WLAN").
#define QR_SCREEN_TITLE "WLAN"

// ============================================================
// AB HIER NICHTS AENDERN - gemeinsame Konstanten fuer alle Geraete
// ============================================================

// --- Pins ---
#define BOOT_BUTTON 0     // linke Taste: Belegung im Portal
#define QR_BUTTON 21      // mittlere Taste: kurz Belegung im Portal, lang Log-Screen

// --- Abfahrten ---
#define MAX_DEPARTURES_SHOWN 4
// Zwischenspeicher je Ansicht: Seite 1 + Seite 2 (8 Zeilen) plus Vorrat.
// Gezeichnet wird mit Daten aus dem Abruf der Vorminute (beim Ueberbruecken
// von Stoerungen aelter), abgefahrene Fahrten fallen vorher heraus. An
// grossen Stationen (Pasing: 8 Fahrten = rund 4 Minuten) blieben bei nur
// 8 Plaetzen oft nur 3 Zeilen uebrig (beobachtet 11.11.2026).
#define DEPARTURE_CACHE_SIZE 16
#define MAX_RAW_ENTRIES 24      // ausgewertete Fahrten je Liste (Richtung bzw. gemischt)
// So viele Abfahrten werden bei der MVG abgefragt. Die API zaehlt das Limit
// ueber ALLE Verkehrsmittel der Station und filtert erst danach (beobachtet
// 01.10.2026, Moosach: Limit 20 nur S-Bahn -> 5 Fahrten, Limit 60 -> 14).
// An grossen Stationen mit einem einzelnen Verkehrsmittel reicht 20 daher
// nicht fuer 4 Zeilen je Richtung.
#define API_DEPARTURE_LIMIT 60
// Limit bei gewaehlten Linien (Linienauswahl im Portal): Weil die API ueber
// alle Verkehrsmittel zaehlt, blieben fuer einzelne Linien sonst zu wenige
// Fahrten uebrig. 100 ist das Maximum der API (rund 90 Min. am Hbf).
#define API_DEPARTURE_LIMIT_LINES 100
// Verfruehte Abfahrten erst ab so vielen Minuten anzeigen ("-3"). Kleinere
// Werte (-1, -2) entstehen meist durch Rundung/Prognose und werden wie
// puenktlich behandelt.
#define EARLY_DEPARTURE_MIN 3

// --- Richtungsnamen im Header ---
// Kurzform, falls die Langform nicht vor die Uhr passt (siehe display.cpp).
// Umlaute als Latin-1-Escape (\xE4 = ae), passend zu den Display-Schriften
// (feste Texte im Code; Texte aus den Einstellungen sind dagegen UTF-8).
#define LABEL_ZENTRUM "Zentrum"
#define LABEL_ZENTRUM_SHORT "Ztr."
#define LABEL_AUSWAERTS "Ausw\xE4rts"
#define LABEL_AUSWAERTS_SHORT "Ausw."

// --- Zeitsteuerung ---
// Gezeichnet wird jede Minute bei Sekunde UPDATE_TARGET_SECOND (Uhrzeit und
// Abfahrten aus dem Zwischenspeicher). Abgerufen wird schon vorher, zu
// einer Sekunde zwischen FETCH_WINDOW_START und FETCH_WINDOW_END, die
// einmal nach dem Start gewuerfelt wird und dann bis zum naechsten
// Neustart gleich bleibt - so fragen nicht alle Geraete gleichzeitig bei
// der MVG an. Station 2 wird direkt danach abgerufen, aber nur, wenn es dann
// noch nicht spaeter als FETCH_OTHER_LATEST ist (sonst in der naechsten
// Minute). Sind die Daten beim Zeichnen aelter als FETCH_MAX_AGE_MS (z.B.
// Abruf verpasst), wird wie frueher direkt vor dem Zeichnen abgerufen.
#define UPDATE_TARGET_SECOND 1
#define FETCH_WINDOW_START 30
#define FETCH_WINDOW_END 50
#define FETCH_OTHER_LATEST 48
#define FETCH_MAX_AGE_MS 50000UL
// Full Refresh (sauberes Neuzeichnen gegen Geisterbilder) alle so viele
// Minuten, dazwischen Fast Mode. Standardwert, im Portal unter "Anzeige"
// einstellbar (FULL_REFRESH_MIN bis FULL_REFRESH_MAX).
#define FULL_REFRESH_EVERY 10
#define FULL_REFRESH_MIN 1
#define FULL_REFRESH_MAX 60
// Anzeigename je Station (Portal, optional): hoechstens so viele Bytes
// UTF-8 (das Portal begrenzt auf 40 Zeichen; Umlaute brauchen 2 Bytes).
// Zu lange Namen kuerzt das Display beim Zeichnen ohnehin auf die Breite.
#define DISPLAY_NAME_MAX 80
// Update per Knopfdruck im Portal: GitHub-Repository, dessen Releases
// angeboten werden (Datei firmware.bin, Tag vX.Y.Z). Ein Fork traegt hier
// sein eigenes ein.
#define UPDATE_REPOSITORY "Fluddel94/MVG_Abfahrtsdisplay_E290"
// Rueckfall: Neue Firmware gilt erst als gut, wenn sie so lange mit WLAN
// laeuft (oder FIRMWARE_CONFIRM_MAX_MS ohne WLAN). Startet sie vorher neu,
// kehrt das Geraet von selbst zur vorherigen Firmware zurueck.
#define FIRMWARE_CONFIRM_WIFI_MS 30000ULL
#define FIRMWARE_CONFIRM_MAX_MS 600000ULL
#define BUTTON_DEBOUNCE_MS 500UL       // Mindestabstand zwischen zwei gezaehlten Druecken
#define BUTTON_EDGE_STABLE_MS 30UL     // Entprellung: Taste vorher so lange stabil
#define BUTTON_LATCH_MAX_AGE_MS 15000UL // aeltere gemerkte Druecke verwerfen
#define ERROR_RETRY_INTERVAL_MS 10000UL
// Misslingt ein Abruf der Abfahrten, bleibt die bisherige Anzeige stehen
// (Uhrzeit wird weiter aktualisiert) und es wird alle
// ERROR_RETRY_INTERVAL_MS erneut versucht, ohne die Tasten zu blockieren.
// Erst wenn so lange kein Abruf geklappt hat: Fehlerbildschirm + API-Fail.
#define API_ERROR_SCREEN_DELAY_MS 60000UL
// Scheitern die Abrufe so lange am Stueck (bei bestehendem WLAN), startet
// das Geraet neu - aber nur, wenn seit dem Start schon einmal ein Abruf
// geklappt hat (sonst Neustart-Schleife, falls die MVG laenger ausfaellt).
#define API_RESTART_AFTER_MS 600000UL
// Woechentlicher Neustart: 1 = an (Standardwert, im Portal unter "Geraet"
// abschaltbar). Das Geraet startet einmal pro Woche neu, zur ersten
// Gelegenheit in dieser Stunde (nicht bei offenem Portal). Nicht 2-3 Uhr:
// dort liegt die Zeitumstellung.
#define WEEKLY_RESTART 1
#define WEEKLY_RESTART_WDAY 0      // Wochentag, 0 = Sonntag
#define WEEKLY_RESTART_HOUR 4      // Stunde (Ortszeit)
// Kein Neustart, wenn das Geraet erst so kurz laeuft (sonst in derselben
// Stunde gleich nochmal)
#define WEEKLY_RESTART_MIN_UPTIME_MS 3600000ULL
// Startbildschirm (Projektname + Version) mindestens so lange zeigen.
// WLAN, Uhrzeit und erster Abruf laufen im Hintergrund weiter.
#define SPLASH_DURATION_MS 5000UL
// WLAN-Fehlerbildschirm erst, wenn so lange keine Verbindung besteht -
// beim Start (noch keine Abfahrten zum Anzeigen) ...
#define WIFI_ERROR_SCREEN_DELAY_MS 20000UL
// ... und im Betrieb: bis dahin bleiben die bisherigen Abfahrten stehen
// (Uhrzeit laeuft weiter), z.B. waehrend eines Router-Neustarts
#define WIFI_LOST_SCREEN_DELAY_MS 60000UL
#define HTTP_TIMEOUT_MS 10000        // 5000 fuehrte zu Fehlercode -11 (TLS-Handshake)
#define DIRECTION_AUTO_RESET_MS 30000UL
#define PAGE_AUTO_RESET_MS 30000UL   // Seite 2 -> zurueck zur Standardansicht
#define STATION_AUTO_RESET_MS 30000UL   // Station 2 -> zurueck zu Station 1
// 1 = die Ansicht einer Taste (Richtung, Station 2, Seite 2) endet nach den
//     drei Zeiten oben von selbst; 0 = sie bleibt bis zum naechsten
//     Tastendruck. Standardwert, im Portal unter "Tasten" einstellbar.
#define VIEW_AUTO_BACK 1
#define QR_DISPLAY_DURATION_MS 60000UL
#define LOG_DISPLAY_DURATION_MS 60000UL
#define LONG_PRESS_MS 3000UL
// Einstellungsportal: so lange offen nach dem Oeffnen (Einstellungen/Info, nach
// "WLAN verbinden"); ohne gespeicherte Station bleibt es dauerhaft offen
#define PORTAL_DURATION_MS 1800000UL   // 30 Minuten

// --- API-Stoerungsstatistik (gleitendes 24h-Fenster, siehe stats.cpp) ---
#define API_FAIL_WINDOW_MS 86400000UL
// Mehr als 50 Stoerungen in 24h werden als 50 angezeigt.
#define API_FAIL_HISTORY_SIZE 50

// --- Diagnose ---
// 1 = zusaetzliche Ausgaben im seriellen Monitor (Antwortgroessen, freier
// Arbeitsspeicher, Einzelschritte der Linienliste) zur Fehlersuche, siehe
// src/debug_log.h. Fuer den Alltag und Releases 0.
#define DEBUG_LOG 0

// --- Zeitzone ---
// Deutschland inkl. Sommerzeit (POSIX-Format), verwendet in setup().
#define TIMEZONE_INFO "CET-1CEST,M3.5.0,M10.5.0/3"

// ============================================================
// PRUEFUNG DER STANDARDWERTE (Fehler schon beim Kompilieren)
// ============================================================
#if !(SHOW_SBAHN || SHOW_UBAHN || SHOW_TRAM || SHOW_BUS || SHOW_BAHN)
#error "config.h Schritt 3: mindestens ein Verkehrsmittel (SHOW_...) muss 1 sein"
#endif
