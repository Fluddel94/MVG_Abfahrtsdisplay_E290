# MVG Departure Display (Heltec Vision Master E290)

[Deutsch](README.md) | **English**

<p align="center">
  <img src="bilder/gehaeuse_slim_foto.jpg" width="32%" alt="Slim case in olive green, display showing departures at Pasing with a disruption line">
  <img src="bilder/display_neu.png" width="32%" alt="Rendered view of the display from 2.8.0 in the slim case: departure times in white in the black time block, Pasing with two delays and one cancellation">
  <img src="bilder/gehaeuse_slim.jpg" width="32%" alt="Display in the slim case, departures at Pasing with disruption line and delays">
</p>

A small e-ink display for your home that shows the next departures at your
Munich stop – live, with delays, cancellations and disruption notices.
Optionally only selected lines and directions, and with a second stop that
a button shows. It runs permanently on a USB power supply and updates
every minute.

**Setup works entirely in the browser**, no programming required: flash the
firmware with the
**[web installer](https://fluddel94.github.io/MVG_Abfahrtsdisplay_E290/)**,
enter your Wi-Fi, pick your stop – done.

> **Note:** The departures come from the **unofficial, undocumented
> interface of MVG** (Munich's public transport company). This project is
> not affiliated with MVG, MVV or Deutsche Bahn. According to MVG's legal
> notice, *moderate use for private, non-commercial purposes* is tolerated
> without explicit permission. The interface may change or be switched off
> at any time. The display is intended for the MVG/MVV area only.

The display, the settings portal and the web installer are in German. This
page explains everything in English.

Want to compile the firmware yourself or change the code?
**[README_TECHNIK_EN.md](README_TECHNIK_EN.md)**.
Changes per version: [CHANGELOG.md](CHANGELOG.md) (German).

---

## What the display does

- **The next 4 departures** with line, destination, time and delay
  (e.g. `+3`). Departures on time show the time only. Optionally minutes
  until departure (**4** min, **jetzt** = now), delay included.
- **Two designs:** *Modern* (times in white in a black block on the
  right, default) or *Klassisch* (classic) as up to version 2.7.0,
  selectable in the portal.
- **Directions:** all mixed, switchable between "Zentrum" (towards the city
  centre) and "Auswärts" (outbound) with a button, one direction only, or
  set per line. The header then reads e.g. "Pasing → Zentrum".
- **Selectable modes of transport:** S-Bahn, U-Bahn, tram, bus, regional
  train.
- **Line selection:** only the lines you care about – per line both
  directions or just one (up to 16 lines per stop).
- **Second stop:** e.g. the bus at your door and the S-Bahn around the
  corner. A button shows it, after 30 s it returns to the first one
  (can be switched off).
- **Two buttons with a function of your choice:** switch direction, second
  stop, more departures (page 2) or guest Wi-Fi QR code.
- **Line symbols** like at the stop.
- **Cancellations and disruptions:** if a train is cancelled, the time is
  struck through; disruptions and cancellations show a warning triangle in
  front of the time (can be switched off). If a train ends early, the
  actual destination is shown.
- **Disruption text:** if one of the next three departures has a
  disruption, its message is shown in the first row (e.g. "S2:
  Notarzteinsatz auf der Strecke"), with three departures below (can be
  switched off, stop 1 only).
- **Split trains** (e.g. S1 airport / Freising) appear as one row – also
  regional trains whose parts have different line numbers (e.g. BRB
  RB 55/56/57, symbol "RB", destinations shortened: "Lenggri./Tegerns.").
- **Rail replacement:** replacement buses for trains, S-Bahn or tram appear
  as "SEV".
- **Short outages stay invisible:** if the MVG interface or the Wi-Fi drops
  briefly, the departures stay on screen for up to a minute (the buttons
  keep working) before an error is shown.
- **Everything is set up in the browser** – also from your phone, via the
  [settings portal](#settings-portal).
- **Updates keep your data:** stop, Wi-Fi and settings are preserved.
- **Optional:** QR code for your guest Wi-Fi at the push of a button.

## What you need

- **Heltec Vision Master E290** (board with built-in 2.9" e-ink display)
- **USB-C cable that transfers data** – charge-only cables don't work
- **USB power supply** for permanent operation
- **PC or Mac** with **Chrome**, **Edge** or **Firefox 151 or later**
  (Safari and phones can't be used for setup)
- **2.4 GHz Wi-Fi** (5 GHz alone is not enough)
- optional: 3D printer for the [case](#case)

## Setup

Open the **[web installer](https://fluddel94.github.io/MVG_Abfahrtsdisplay_E290/)**.
The page is in German, its dialog is in English.

<p align="center">
  <img src="bilder/web_installer.png" width="70%" alt="Start page of the web installer with the Installieren button">
</p>

1. Connect the display via USB to your computer and click **Installieren**
   (install). Firefox first asks whether the page may access serial
   devices – allow it.
2. In the browser window, select the display (usually called *USB
   JTAG/serial debug unit*) and click *Connect*.
3. Choose *Install MVG Abfahrtsdisplay*, **tick Erase device** and confirm.
   This deletes the software Heltec pre-installed. Flashing takes about a
   minute.
4. *Connect to Wi-Fi*: choose your Wi-Fi and enter the password.
5. *Visit device* opens the display's settings in the browser. (The display
   also shows a QR code for this – handy from your phone.)
6. Search for your stop, select it and click **Speichern** (save). The
   display shows the departures right away.
7. Unplug from the computer, put the display in its case and connect the
   power supply – done.

Something not working? See [Troubleshooting](#troubleshooting).

## Operation

There are three buttons side by side above the display. Seen from the
front: **left** (labelled "BOOT" on the board), **middle** (labelled "21"),
**right** (labelled "RST" – restarts the display).

The left and middle buttons each have **one** function, which you choose
in the portal under *Tasten* (buttons):

| Function | What the button shows |
|---|---|
| **Richtung wechseln** (switch direction) | the other direction (only with "Umschaltbar per Taste") |
| **Station 2** | the second stop |
| **Weitere Abfahrten (Seite 2)** (more departures) | departures 5–8 |
| **WLAN-QR-Code** (middle only) | QR code for the guest Wi-Fi for 60 s |
| **Keine Funktion** (none) | – |

A press shows the button's view. Pressing the same button again – or
waiting 30 seconds – returns to the **default view** (stop 1 with its start
direction). The other button shows its own view directly. Without the
checkbox "Tasten-Ansicht nach 30 s beenden" (end button view after 30 s,
portal section "Tasten"), the view stays until you press a button.

| Button | What happens |
|---|---|
| **Middle button**, hold 3 seconds | "Einstellungen/Info" (settings/info) for 60 s: QR code and address of the [settings portal](#settings-portal) (opens for 30 minutes), version, Wi-Fi name with signal, and uptime. Any button = back. |
| **Right button** | restart |

## Settings portal

The display has its own small web page where you set everything – from a
computer or phone on the same Wi-Fi. Changes apply as soon as you save.

**How to open it:** hold the middle button for three seconds. The display
then shows a QR code and the address (e.g. `192.168.178.42`) – scan the QR
code with your phone or type the address into your browser. The portal stays open for 30 minutes; *Portal schließen* (close portal) at the top right ends it
earlier (unsaved changes are lost, the portal asks first). During first setup,
*Visit device* in the web installer takes you there directly.

Each stop is set up in four steps; below every setting the portal shows
what the display will show. *Speichern* (save) sits in the bar at the
bottom, which also shows whether there are unsaved changes. Missing
entries are marked in red.

<p align="center">
  <img src="bilder/portal_station.png" width="32%" alt="Settings portal: stop, modes of transport, direction display with the city-centre question, lines">
  <img src="bilder/portal_linien.png" width="32%" alt="Settings portal: line selection with example destinations per direction">
  <img src="bilder/portal_tasten.png" width="32%" alt="Settings portal: departure time as clock time or minutes, button functions">
</p>

**What you can set** (German labels in *italics*):

1. **Station** (stop): type a name and click *Suchen* (search). For stops
   with the same name, the map link helps. Confirm with *Auswählen*
   (select) – the stop appears as a card, *Ändern* (change) searches for
   another one. The stop ID can also be entered by hand under *Station-ID
   manuell eingeben*. Optionally an *Anzeigename* (display name, up to 40
   characters): it is shown at the top of the display instead of the MVG
   name, e.g. a shorter one.
2. **Verkehrsmittel** (modes of transport): S-Bahn, U-Bahn, Tram, Bus
   (city and regional bus), Regionalzug (regional train). Dashed = not
   served at this stop.
3. **Richtungsanzeige** (direction display):
   - *Alle Richtungen gemischt* – all directions mixed
   - *Umschaltbar per Taste (H/R)* – a button switches between the two
     directions (stop 1 only), plus the *Startansicht* (start view)
   - *Nur Richtung H* / *Nur Richtung R* – one direction only
   - *Je Linie wählen* – set the direction per line in the line selection

   *H* and *R* are MVG's direction codes; the portal shows example
   destinations for them. With *Umschaltbar* and *Nur H/R* it asks **which
   direction runs towards the city centre** – the header then reads
   "→ Zentrum" or "→ Auswärts". For cross-town lines, or if the stop's
   lines run towards the centre in different directions, choose *Keine
   oder gemischt* (none or mixed): with *Nur H/R* only the stop name is
   shown, with *Umschaltbar* "→ H"/"→ R".
4. **Linien** (lines, optional): *Linien auswählen* (select lines) lists
   all lines of the ticked modes of transport with example destinations
   per direction (loading takes about 10 seconds). Tick up to 16 lines;
   without ticks, the display shows all lines of the selected modes of
   transport. *Fertig* (done) collapses the list.

Also:

- **Station 2 (optional):** *Zweite Station hinzufügen* (add second stop) –
  with its own modes of transport, direction and lines, same steps as
  above. The header then shows the stop's number. It is automatically
  assigned to a free button.
- **Anzeige** (display): *Design* of the departure view: *Modern*
  (default) or *Klassisch* (classic, as up to
  2.7.0) with the clock in a frame and a bar before the time. Departure
  time as *Uhrzeit* (clock time,
  10:34 +2) or *Minuten* (**4** min). Checkbox "Störungen anzeigen" (show
  disruptions, default: on): without it there is no warning triangle, and
  cancelled trips are only struck through. With it: *Störungen zeigen als*
  (show disruptions as) *Symbol* (warning triangle only) or *Text + Symbol*
  (default): if one of the first three departures has a disruption
  message, the first row shows the line and message of the earliest one,
  with three departures below. Applies to stop 1 (also when switching
  direction), not to stop 2; page 2 then starts with the fourth departure.
  Messages that are too long are shortened with "...". *Full Refresh alle … Minuten*
  (default 10, 1–60): how often the display redraws completely (brief
  flicker, removes ghosting of old content), with quick updates in between.
- **Tasten** (buttons): shows the default view and the functions of the
  left and middle buttons (see [Operation](#operation)). If a function is
  not assigned to any button, a notice appears. Checkbox "Tasten-Ansicht
  nach 30 s beenden" (end button view after 30 s, default: on).
- **WLAN-QR-Code** (Wi-Fi QR code, when assigned to the middle button):
  heading, name and password of the Wi-Fi your guests should get via QR
  code. The password is shown clearly readable on the display – so only
  use a network you want to share.
- **Wöchentlicher Neustart** (weekly restart, under "Gerät", default:
  on): the display restarts once a week in the night to Sunday at 4 a.m.,
  against memory problems in continuous operation. It is not visible for
  about a minute. If the portal is open for that whole hour, it is skipped that week.
- **Firmware aktualisieren** (update firmware): see [Update](#update).
- **Werkseinstellungen** (factory reset): deletes all settings including
  Wi-Fi.

The portal has no password of its own. While it is open, anyone on your
Wi-Fi can change the settings – that is why it closes by itself after
30 minutes. When you are done, close it right away with *Portal schließen*.

## Update

Stop, Wi-Fi and settings are preserved in every case.

- **By button** (from 2.7.0): in the portal under *Firmware aktualisieren*
  click *Nach Updates suchen* (check for updates). If there is a newer
  version, the portal shows it with a link to what is new; *Installieren*
  downloads it directly from the latest release on GitHub. Meanwhile the
  display shows "Firmware-Update läuft" and restarts afterwards. GitHub
  only sees the address of your internet connection, and it is only asked
  when you press the button.
- **With cable:** open the web installer, **Installieren**, select the
  display, *Update MVG Abfahrtsdisplay*. If the installer asks about
  *Erase device*: **leave it unticked**, otherwise Wi-Fi and stop are gone.
- **As a file:** download `firmware.bin` from the
  [latest release](https://github.com/Fluddel94/MVG_Abfahrtsdisplay_E290/releases/latest),
  select it in the portal under *Firmware aktualisieren* →
  *Firmware-Datei hochladen* (upload firmware file) and click *Hochladen*
  (upload). The display restarts afterwards.

After the update, leave the display powered for about a minute until the
new firmware is confirmed – otherwise it starts with the previous version
the next time it is switched on.

If a new firmware does not start properly (crash within the first 30
seconds with Wi-Fi), the display goes back to the previous version by
itself on the next start. Devices with 2.6.3 or older do not have the
button yet: install 2.7.0 once as a file or by cable.

## Change Wi-Fi

Connect the display via USB, open the web installer, **Installieren**,
select the display, *Change Wi-Fi*. If the connection fails, the previous
Wi-Fi stays stored.

## Troubleshooting

### The display doesn't show up in the browser window
Try a different USB cable (it must transfer data) or a different USB port.

### The computer beeps every second
There is no software on the display (e.g. after an aborted installation),
so it keeps restarting. Use the fallback below.

### Fallback
Unplug the cable. Hold the **left button** (BOOT) while plugging the cable
in, release after two seconds. Then click **Installieren** in the web
installer.
**Important:** after flashing, the display only starts once you unplug and
replug the cable – until then nothing happens on the screen. Then
**Installieren** → *Connect to Wi-Fi*.

### *Connect to Wi-Fi* is missing after installation
Unplug and replug the cable, wait about ten seconds (the display shows
"Keine WLAN-Daten" – no Wi-Fi data), then click **Installieren** again.

### My Wi-Fi is not in the list
Close the dialog and open *Connect to Wi-Fi* again – or choose *Join
other…* at the bottom and type the Wi-Fi name yourself. The display only
supports 2.4 GHz Wi-Fi.

### The display shows "Keine WLAN-Daten"
No Wi-Fi is stored yet (e.g. after a factory reset): connect via USB and
use *Connect to Wi-Fi* in the web installer.

### The display shows a Wi-Fi error
It appears when the Wi-Fi has been gone for more than a minute (20 seconds
at startup). The display names the likely cause (e.g. "Passwort falsch?" –
wrong password?) and retries by itself – first after a few seconds, then
every 30 seconds. If the password is wrong: *Change Wi-Fi* in the web
installer.

### The display keeps losing the Wi-Fi
The display's small radio receives much worse than a laptop or phone and
only supports 2.4 GHz. Often helpful: place the display differently or
closer to the router, use a proper USB power supply instead of the
computer's port. The signal strength is shown in the portal under *Gerät*
(device); worse than about -75 dBm is marginal.

### The display shows an error fetching departures
The MVG interface hasn't answered for over a minute (e.g. maintenance). The
display retries every 10 seconds and shows the departures again by itself
as soon as it works.

### The portal can't be opened
It is only reachable for 30 minutes after opening: hold the middle button
for three seconds and use the QR code or the address shown. Computer or phone must be on
the same Wi-Fi.

## Good to know

- Without a line selection, all lines of the selected modes of transport
  are shown mixed at large stations.
- Rarely served lines at large stations: the preview covers about
  90 minutes. If a selected line runs less often, rows stay empty.
- Replacement buses for regional trains appear as soon as any regional
  train is selected – MVG only provides the train number, not the line.
- Page 2 (departures 5–8) is available for stop 1; stop 2 shows four
  departures.
- Minutes mode shows at most "999+ min".
- Departures on time look the same as departures without live data.
- Replacement buses (SEV) appear with the mode of transport they replace –
  the replacement bus for the S2 also shows when only "S-Bahn" is enabled.
  They usually have no live data.
- Outside Munich, MVG often names stops without the town (e.g. "Stadt
  Busbahnhof" instead of "Wasserburg Stadt Busbahnhof").
- Long stop names are shortened in the header ("." at the end).

More details: [README_TECHNIK_EN.md](README_TECHNIK_EN.md#limitations-in-detail).

## Case

The folder [`gehaeuse/`](gehaeuse/) contains two 3D-printable cases:
**Slim** ([`gehaeuse/slim/`](gehaeuse/slim/), flatter, lid with L-shaped foot)
and **Classic** ([`gehaeuse/klassisch/`](gehaeuse/klassisch/)). Both are a
remix of **"Vision Master E290 V0.3.1 case for Meshtastic"** by
**HarukiToreda** ([Printables 974647](https://www.printables.com/model/974647)),
licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Changes: antenna connector removed, text and logo recesses removed, the case
stands tilted on the table. The remix is also licensed under CC BY 4.0.
The print files are also available on MakerWorld:
[Slim](https://makerworld.com/de/models/3591974-slim-case-for-heltec-e290-mvg-departure-display) and
[Classic](https://makerworld.com/de/models/3385427-heltec-e290-munich-departure-display-mvg-mvv).

## License

- **Code:** [GNU General Public License v3.0 or later](LICENSE)
  (GPL-3.0-or-later).
- **Fonts** `src/FreeSans8pt8b.h`, `src/FreeSans9pt8b.h`,
  `src/FreeSansBold8pt8b.h`, `src/FreeSansBold9pt8b.h`: derived from
  the Adafruit GFX fonts and
  [GNU FreeFont](https://www.gnu.org/software/freefont/) (GPL-3.0-or-later
  with font exception).
- **Line symbols** S-Bahn/U-Bahn: converted from SVG files on
  [Wikimedia Commons](https://commons.wikimedia.org/), marked there as
  public domain. Tram, night tram, bus and train symbols are our own pixel
  graphics. The line symbols may be trademarks of their respective owners
  (MVV, MVG, DB).
- **Transport symbols** on the start screen (`src/splash_icons.h`): our
  own pixel graphics modelled on the MVV symbols; they may also be
  trademarks of their respective owners.
- **Stop list** `haltestellen/`: Münchner Verkehrs- und Tarifverbund GmbH
  (MVV), CC BY 4.0, details in
  [`haltestellen/README.md`](haltestellen/README.md).
- **Case:** CC BY 4.0, see [Case](#case).
- **Web installer:** uses [ESP Web Tools](https://github.com/esphome/esp-web-tools)
  (Apache-2.0), loaded from unpkg.com, not included in this repository.
- Libraries used (not included in this repository) are under their own
  licenses.

Claude (Anthropic) supported the development with agentic coding.

No guarantee for the correctness and completeness of the data shown.
