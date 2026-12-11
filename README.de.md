<!-- translated-from: README.md sha256:08718f56025d1abff66c91a099138feac31ca93483b46662fac1d2c57d656967 -->
<p align="center"><a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a></p>

> **Übersetzung der [englischen README](README.md), erstellt mit Hilfe von KI.** Bei Abweichungen gilt die englische Fassung. Korrekturen sind willkommen: Eröffne ein [Issue zur Korrektur der Übersetzung](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml).

<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd: Overlay mit Statistiken für 3dfx-Glide-Spiele unter Windows 9x" width="100%">
</h1>

<p align="center">
  <b>Statistik-Overlay, Benchmarks und Screenshots für 3dfx-Glide-2.x- und -3.x-Spiele unter Windows 9x/ME</b><br>
  FPS · 1 % Low · Speicher · Glide-Version · Karte und SLI — als <code>glide2x.dll</code> / <code>glide3x.dll</code> zum direkten Austauschen, ohne Treiberänderungen.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Neuestes Release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="Lizenz: MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Plattform: Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="3dfx-Karten, Glide 2.x und 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Version 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Workflow-Prüfung" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Sicherheitsrichtlinie" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot: GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions per Commit-Hash festgelegt" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Releases mit Attestierung und unveränderlich" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **Status: 1.0.** Die neueste Version steht auf der [Releases-Seite](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). Die Tests auf echter Hardware decken Windows 98 SE mit einem Voodoo2-12-MB-Paar im SLI und `glide2x.dll` ab, mit sechs Spielen, eines davon (Driver) auch auf einer Voodoo3 3000 PCI; zwei weitere Spiele funktionieren noch nicht; siehe [Kompatibilität](#kompatibilität). Das Konfigurationstool wurde unter Windows 98 SE mit diesen Spielen benutzt und startet unter Windows 11; Windows 95, ME, 2000 und XP sind nicht getestet. `glide3x.dll` und die übrigen Kartenfamilien wurden nur gegen ein simuliertes Glide getestet; siehe [Unterstützte Karten](#unterstützte-karten). Ergebnisse mit anderen Spielen und Karten sind willkommen.

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="Das Overlay in Unreal Gold: FPS, 1 % und 0,1 % Low, Textur- und Framebuffer-Speicher, Glide-Version und Karte, in der oberen linken Ecke" width="100%">
  <br>
  <i>Unreal Gold in 1024x768 auf einem Voodoo2-Paar im SLI, gespeichert mit der Screenshot-Taste und <code>include_overlay=1</code>. Die Lows zeigen in den ersten 20 Sekunden <code>--</code>.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II mit einem minimalen Overlay in der oberen rechten Ecke: FPS, Glide-Version und Karte" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc mit allen Zeilen des Overlays in der oberen linken Ecke: FPS, Lows, Speicher, Auflösung, RAM, Glide-Version und Karte" width="49%">
  <br>
  <i>Links: Quake II (800x600), nur mit den Zeilen FPS und Info, in der oberen rechten Ecke (<code>corner=tr</code>). Rechts: Croc (800x600) mit allen Zeilen. Dasselbe Voodoo2-Paar im SLI, dieselbe Screenshot-Taste.</i>
</p>

## Inhalt

[Funktionen](#funktionen) · [Karten](#unterstützte-karten) · [Installation](#installation) · [Konfigurationstool](#konfigurationstool) · [Bedienung](#bedienung) · [Leistung](#auswirkung-auf-die-leistung) · [Statistik](#sitzungsstatistik) · [Benchmarks](#benchmark-aufzeichnung) · [Screenshots](#screenshots-und-gamma) · [Zeichnen](#wie-das-overlay-gezeichnet-wird) · [Kosten](#die-kosten-des-overlays-messen) · [Konfiguration](#konfiguration-glideovlini) · [Download überprüfen](#einen-download-überprüfen) · [Kompatibilität](#kompatibilität) · [Kompilieren](#kompilieren) · [Sicherheit](#sicherheit)

## Funktionen

- **Klein:** Proxys, die jeden Glide-Aufruf an die Original-DLL weiterleiten und kurz vor jedem Buffer-Tausch 5×7-Bitmaptext in eine Ecke des Bildschirms zeichnen, mit Glides eigenen Dreiecken. Keine C-Laufzeitbibliothek, keine FPU-Befehle im Proxy, keine Texturen und keine Framebuffer-Sperre für das Overlay. Das Zeichnen hat einen [gemessenen Preis](#auswirkung-auf-die-leistung).
- **Konfigurationstool:** `voodoo-osd.exe` installiert die Proxys in einen Spielordner und bearbeitet `glideovl.ini` mit einer Live-Vorschau des Overlays. Klassisches Win32-Fenster, kein Installer, nichts bleibt im Hintergrund laufen. Siehe [unten](#konfigurationstool).
- **Sicher von Grund auf:** lädt die echte Glide-DLL nur über einen absoluten Pfad, berührt nie das Netzwerk, schreibt nur sein größenbegrenztes Log neben die DLL und seine eigenen Dateien in die [Ausgabeordner](#ausgabeordner), prüft jeden Wert seiner INI und fällt auf reines Pass-through zurück, wenn etwas Benötigtes fehlt.
- **Was es anzeigt:** FPS, 1 % und 0,1 % Low, Textur- und Framebuffer-Speicher, die tatsächliche Glide-Version, die Karte mit ihrem Speicher, SLI-Status oder Chipanzahl und die verwendete Platine. Optional Frametime, Auflösung und System-RAM.
- **Benchmarks:** Eine Taste zeichnet jede Frametime in eine CSV im Fraps-Stil auf, mit einer Textzusammenfassung.
- **Screenshots:** Eine Taste speichert das Frame als BMP oder PNG, mit angewendeter Gamma der Karte, damit das Bild nicht dunkler ist als das, was der Monitor zeigte.
- **Überprüfbare Releases:** deterministisch gepacktes Zip, `SHA256SUMS`, GitHub-Build-Provenienz-Attestierung, unveränderliche GitHub-Releases.

So funktioniert es:

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Unterstützte Karten

| Karte | Glide 2.x | Glide 3.x | Getestet |
|-------|-----------|-----------|----------|
| Voodoo Graphics | ja | ja | nur simuliertes Glide |
| Voodoo Rush | ja | keine Treiber-DLL zum Abgleich | nur simuliertes Glide |
| Voodoo2, einzeln | ja | ja | nur simuliertes Glide |
| Voodoo2, SLI | ja | ja | **echte Hardware** mit `glide2x.dll`; `glide3x.dll` nur mit simuliertem Glide |
| Zwei Voodoo2 ohne SLI | ja | ja | nur simuliertes Glide |
| Banshee | ja | ja | nur simuliertes Glide |
| Voodoo3 | ja | ja | **echte Hardware** mit `glide2x.dll` (ein Spiel); `glide3x.dll` nur simuliertes Glide |
| Voodoo4 / Voodoo5 | ja | ja | nur simuliertes Glide |

Glide 1.x (`glide.dll`) wird nicht unterstützt. Details, Sonderfälle (32 bpp, FSAA, OpenGL-Spiele, Windows 2000/XP) und die Testmatrix stehen in [docs/HARDWARE.md](docs/HARDWARE.md) (auf Englisch).

### Einschränkungen

- **32 bpp (Voodoo4/5):** `renderer=lfb` zeichnet nichts; er schreibt nur 16-bpp-RGB565. Verwende den Standard-Renderer.
- **FSAA (Voodoo4/5):** `renderer=lfb` wird abgeschaltet, wenn `FX_GLIDE_AA_SAMPLE` größer als 1 ist. FSAA, das nur in der Systemsteuerung des Treibers aktiviert wurde, wird **nicht erkannt**: Verwende dann nicht `lfb`.
- **Banshee und neuer mit Glide 2.x:** Es werden weder Speichergröße noch Chipanzahl angezeigt (der Treiber meldet keine echten Werte).

## Voraussetzungen

- Windows 95/98/ME (2000/XP funktionieren möglicherweise, wenn der 3dfx-Treiber Glide mitbringt; nicht getestet)
- Eine 3dfx-Karte mit installiertem Glide-Treiber
- Ein Spiel, das Glide 2.x (`glide2x.dll`) oder Glide 3.x (`glide3x.dll`) verwendet

## Installation

1. Lade das Release-Zip herunter und **überprüfe es** (siehe [unten](#einen-download-überprüfen)).
2. Installiere es **mit dem [Konfigurationstool](#konfigurationstool)** (empfohlen) oder **von Hand**:

   **Mit dem Tool.** Entpacke den ganzen Ordner an eine Stelle deiner Wahl, zum Beispiel `C:\Software\voodoo-osd` (nicht `C:\WINDOWS`), öffne `voodoo-osd.exe`, wechsle auf den Tab *Install*, wähle die `.exe` des Spiels und drücke *Install*. Das Tool liest, welche Glide-DLL das Spiel verwendet, zeigt vor dem Drücken der Schaltfläche, was es mit jeder Datei tun wird, und kopiert `glide2x.dll` und/oder `glide3x.dll` sowie eine `glideovl.ini` in den Spielordner.

   **Von Hand.** Kopiere `glideovl.ini` in den **eigenen Ordner des Spiels**, neben die `.exe` des Spiels (bei manchen Spielen ist das ein Unterordner `System`, z. B. bei Unreal Gold), dazu die DLL, die das Spiel verwendet:
   - `glide2x.dll` für Glide-2.x-Spiele (die meisten Glide-Spiele);
   - `glide3x.dll` für Glide-3.x-Spiele.

   Wenn du nicht weißt, welche, kopiere beide: Die, die das Spiel nicht lädt, tut nichts.
3. Starte das Spiel. Das Overlay erscheint in der gewählten Ecke (standardmäßig oben links; siehe `corner` [unten](#konfiguration-glideovlini)). `glideovl.log` zeigt, welche API aktiv ist (`api: glide2x` oder `api: glide3x`).

> **Ersetze niemals die DLLs in `C:\WINDOWS\SYSTEM`.** Das ist die echte Laufzeit des Treibers, und die Proxys brauchen sie. Lege die Proxys immer nur in den Spielordner. Das Tool weigert sich, etwas anderes zu tun.

> **Ein Spiel, das schon eine eigene `glide2x.dll` in seinem Ordner hat** (manche haben eine): Das Tool bricht ab und sagt es dir, denn diese Datei ist nicht voodoo-osd, und das Tool ersetzt oder löscht nie eine Datei, die nicht seine eigene ist. Verschiebe die DLL des Spiels zuerst von Hand; wenn der Proxy danach diese statt der aus `C:\WINDOWS\SYSTEM` verwenden soll, trage ihren Pfad in `real_dll` (oder `real_dll3`) in `glideovl.ini` ein.

### Deinstallation

Mit dem Tool: Tab *Install*, *Uninstall* (es fragt nach, bevor es `glideovl.ini` und `glideovl.log` löscht, und berührt nie deine Benchmarks und Screenshots). Von Hand: Lösche `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` und den Ordner `voodoo-osd` aus dem Spielordner (und deine eigenen [Ausgabeordner](#ausgabeordner), falls du welche festgelegt hast). Sonst wird nichts verändert.

## Konfigurationstool

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, Tab Overlay: die Optionen links und eine Live-Vorschau des Overlays rechts" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, Tab Capture: Benchmark-Aufzeichnung, Screenshots mit einer Gamma-Probe und die Ordner" width="49%">
  <br>
  <i>Die Tabs Overlay und Capture (unter Wine; das Fenster ist etwa 600x430 Pixel groß und hat das klassische Windows-Aussehen).</i>
</p>

`voodoo-osd.exe` ist ein ganz normales Programm: Kopiere es neben die DLLs, öffne es, ändere, was du willst, und schließe es. **Nichts bleibt im Hintergrund laufen**, und die Proxys lesen weiterhin nur `glideovl.ini`. Es braucht keinen Installer, keine weiteren Dateien und kein Netzwerk; es ist für Windows 95, 98, ME, 2000 und XP geschrieben (nur die Win32-ANSI-Funktionen von Windows 95; **getestet unter Windows 98 SE, wo es zum Einrichten der Spiele in der [Kompatibilitätstabelle](#kompatibilität) benutzt wurde, und es startet unter Windows 11; die anderen Versionen sind nicht getestet**), passt auf einen Bildschirm mit 640x480, und alles lässt sich mit der Tastatur bedienen.

- **Profile** (oben): ein Eintrag pro Spiel, wie bei dgVoodoo, plus das *Template* (die `glideovl.ini` neben dem Tool, die für neue Spiele verwendet wird). Jeder Eintrag zeigt das Spiel, welche unserer DLLs in seinem Ordner installiert sind, und den Ordner; wählst du ihn, wird **die eigene `glideovl.ini` dieses Spiels** geladen. Ein Spiel kommt in die Liste, wenn du es mit dem Tool installierst oder mit *Add game...* (wähle seine `glideovl.ini`, für Spiele, die du von Hand installiert hast). Das Tool merkt sich das Spiel, das du zuletzt bearbeitet hast; die Liste liegt in `voodoo-osd.ini` neben dem Tool, du kannst es also in einem einzigen Ordner halten (zum Beispiel `C:\Soft\voodoo-osd`) und von dort aus alle deine Spiele verwalten. Nur eine Datei namens `glideovl.ini` kann bearbeitet werden.
- **Overlay:** aktiviert, anfangs sichtbar, Renderer, Größe, Ecke, Rand, Farben, Hintergrund, die Tasten zum Ein-/Ausblenden und für A/B sowie die anzuzeigenden Zeilen, mit einer **Live-Vorschau**, die vom selben Code gezeichnet wird, der das Overlay im Spiel zeichnet, mit realistischen Beispielzahlen, bei 640x480, 800x600, 1024x768...
- **Capture:** Benchmark-Aufzeichnung (Taste, Puffer, aufbewahrte Dateien), am Anfang ausgelassene Statistik, Screenshots (Taste, Format, Gamma automatisch oder fest mit einem Schieberegler und einem Streifen, der den Framebuffer vor und nach der Gamma zeigt) und die Ordner, in die Benchmarks und Screenshots gehen. Ein Ordner wird mit den Regeln des Proxys selbst geprüft (lokales Laufwerk; kein Netzwerk, kein CD-ROM, kein `..`, keine Gerätenamen, keine Windows-Ordner).
- **Install:** Die `.exe` des Spiels zeigt, welche DLL es verwendet; eine Tabelle zeigt vor dem Drücken, was *Install* mit jeder Datei tun wird (kopieren, eine ältere voodoo-osd-DLL ersetzen, behalten oder blockiert); *Uninstall*; die Spiele, in die es installiert hat; die im System gefundenen 3dfx-Karten; erweiterte Einstellungen (`log`, `real_dll`, `real_dll3`) und Schaltflächen zum Öffnen von `glideovl.log` und der Ausgabeordner.
- **About:** Version, Lizenz, Hinweise und die Adresse dieses Projekts.

**Benchmarks und Screenshots, ein Ordner pro Spiel.** Wenn das Tool ein Spiel installiert, schreibt es die vollständigen Pfade `benchmarks_dir` und `screenshots_dir` in die `glideovl.ini` dieses Spiels: `Benchmarks\<game>` und `Screenshots\<game>` unter dem eigenen Ordner des Tools (`<game>` ist der Name des Spielordners; bei einem Ordner namens `System`, `Bin`... wird auch der darüberliegende hinzugefügt, z. B. `Unreal_Gold_System`, damit sich zwei Spiele keinen Ordner teilen). Alles, was du aufzeichnest, landet an einem Ort, nach Spiel geordnet, statt in vielen `voodoo-osd`-Ordnern. Wenn du das Tool verschiebst, ändere die Pfade im Tab *Capture*. Ohne das Tool landen die Dateien wie bisher in `voodoo-osd\` im Spielordner.

**Was es anfasst und was es nie tut.** Es schreibt die von dir gewählte `glideovl.ini` (nur die Schlüssel, die du geändert hast, mit `WritePrivateProfileStringA`, sodass deine Kommentare und unbekannte Schlüssel erhalten bleiben; es legt vor dem ersten Schreiben eine `glideovl.ini.bak` an und prüft, dass die Datei so zurückgelesen wird, wie sie gesetzt wurde), seine eigene `voodoo-osd.ini` (die Liste der Spiele) und, wenn du *Install* drückst, die DLLs und eine neue `glideovl.ini` im Spielordner. Eine DLL ist nur dann „unsere“, wenn ihre Versionsressource es sagt; es überschreibt oder löscht nie eine andere Datei, berührt nie `C:\WINDOWS` oder dessen Ordner `SYSTEM` und überschreibt nie eine vorhandene `glideovl.ini`. Steht eine Datei im Weg, die nicht unsere ist, bricht es ab, und es wird überhaupt nichts verändert. Die Regeln stehen in [CLAUDE.md](CLAUDE.md) und [SECURITY.md](SECURITY.md); wie es funktioniert, in [docs/TOOL.md](docs/TOOL.md) (auf Englisch).

## Bedienung

| Taste | Aktion |
|-------|--------|
| **Alt + R** | Overlay ein-/ausblenden (jede Alt-Taste; konfigurierbar) |
| **Alt + F11** | Eine [Benchmark-Aufzeichnung](#benchmark-aufzeichnung) starten / beenden |
| **Alt + F1** | Einen [Screenshot](#screenshots-und-gamma) speichern |
| **Shift + 1** | A/B-Modus: wechselt zwischen *Overlay gezeichnet* und *nur messen* ([Kosten](#die-kosten-des-overlays-messen)) |

Die Spiele erhalten diese Tasten ebenfalls. Ein ausgeblendetes Overlay zeichnet nichts außer den kurzen Anzeigen `REC` und `SHOT SAVED`.

Was standardmäßig auf dem Bildschirm steht, mit den Namen in Orange und den Werten in Weiß:

```
FPS      78.0               Bilder pro Sekunde, alle halbe Sekunde aktualisiert
1% LOW   60.8               die langsamsten 1 % der Frames seit Sitzungsbeginn
0.1%     44.2               die langsamsten 0,1 %
MEM 1.2/4 0.5/4MB FB 3.0/4MB   belegter / gesamter Texturspeicher je TMU, belegter / gesamter Framebuffer (je Platine)
GLIDE 2.56.0.2105           Version der Original-Glide-DLL
2X VOODOO2 12MB SLI         Karte, Speicher EINER Platine, SLI ein/aus („2X“ = zwei Platinen im SLI)
```

Optionale Zeilen: `FRAME 11.06 MS` (mittlere Frametime), die Auflösung (`1024X768 60HZ`) und der System-`RAM`. Mittelwerte und Extremwerte werden nicht gezeichnet: Sie stehen im Log und in den Benchmark-Zusammenfassungen.

Hinweise:

- **SLI:** Texturen werden auf beiden Platinen dupliziert, der Textur-Gesamtwert ist also der einer Platine (8 MB bei einer Voodoo2 mit 12 MB). Der Framebuffer ist auf die Platinen aufgeteilt, jede hält also die Hälfte.
- **Textur „belegt“** ist der Speicher, in den das Spiel seit dem Öffnen des Fensters geschrieben hat, ermittelt über jeden Download und seinen Adressbereich, je TMU. Glide hat keinen Aufruf, um Texturspeicher freizugeben, der Wert sinkt also nicht, wenn ein Spiel ihn wiederverwendet. Texturen, die über Glides `gu`-Hilfsfunktionen geladen werden, sind nicht sichtbar. Paletten und NCC-Tabellen (`grTexDownloadTable`) belegen keinen Texturspeicher. Bei Karten mit einheitlichem Speicher wird nur der belegte Gesamtwert angezeigt. **Der belegte Framebuffer ist exakt** (Puffer × Breite × Höhe × 2 Byte).
- Das Prozessormodell und seine ungefähre Geschwindigkeit gehen ins `glideovl.log` und in die Benchmark-Zusammenfassungen.
- Die Zeiten stammen von `QueryPerformanceCounter`, in Mikrosekunden. Ohne ihn fallen die Frametimes auf in Millisekunden gezählte Mittelwerte zurück, und die Lows, der A/B-Modus und die Benchmark-Aufzeichnung stehen nicht zur Verfügung.
- `1% LOW` und `0.1%` zeigen in den ersten `skip_seconds` (20) der [Sitzung](#sitzungsstatistik) `--`.
- Die Sitzungsstatistik wird beim Schließen des Spiels in `glideovl.log` geschrieben ([Details](#sitzungsstatistik)).

Wenn etwas falsch aussieht, öffne `glideovl.log` (neben der DLL). Ein gesunder Start sieht so aus:

```
voodoo-osd proxy starting, version 0.3.0
api: glide2x
real glide2x: C:\WINDOWS\SYSTEM\glide2x.dll
missing export (stub returns 0): __grGetSipValues@12
exports forwarded: 163
exports missing: 1
overlay: renderer glide
overlay: hooks installed
overlay: window open, width 1024
overlay: window open, height 768
overlay: card 2X VOODOO2 12MB SLI
```

Ein „missing“ Export ist einer, den der Treiber deiner Karte nicht hat und eine andere Familie schon. Der Proxy stellt einen Stub bereit, der 0 zurückgibt, und das Log nennt ihn; das ist normal.

## Auswirkung auf die Leistung

**Das Zeichnen des Overlays ist nicht umsonst, und die Kosten wachsen mit der Textmenge.** Frames zählen und zeitmessen kostet fast nichts; der Preis ist das Zeichnen der Zeichen, in jedem Frame.

**Mit der Standardanzeige kannst du mit etwa 0,6 bis 0,7 ms pro Frame (3 bis 4 %) rechnen**, auf einem System wie dem unten:

| Spiel | Overlay auf dem Bildschirm | Frametime, verglichen mit Nichtzeichnen |
|---|---|---|
| Unreal Gold, 1024x768 | Standard, 6 Zeilen (etwa 800 Dreiecke) | +0,63 ms (+4,0 %) |
| Driver, 800x600 | Standard, 6 Zeilen | +0,70 ms (+3,3 %) |
| Unreal Gold, 1024x768 | 3 Zeilen (früheres Layout, etwa 440 Dreiecke) | etwa +0,3 ms (+2 %) |
| Unreal Gold, 1024x768 | 9 Zeilen (früheres Layout, etwa 1500 Dreiecke) | etwa +1,4 ms (+10 %) |
| beliebig | nichts (nur messen, oder mit Alt + R ausgeblendet) | Referenz |

Das sind Schätzwerte: Innerhalb einer Sitzung unterscheiden sich Spielabschnitte stärker voneinander als die gemessenen Kosten. Schalte Zeilen in `glideovl.ini` ab, um das Overlay billiger zu machen, oder blende es mit **Alt + R** aus, um ein Spiel ganz ohne Zeichenkosten zu messen (Aufzeichnung und Statistik arbeiten weiter, und während der Aufzeichnung wird nur die Anzeige `REC` gezeichnet).

Die Kosten hängen auch von der Szene ab: In aufwendigen Szenen stieg die Zeit für das Zeichnen des Overlays auf mehrere Millisekunden, wahrscheinlich weil die Karte hinterherhinkt. Prüfe dein eigenes Spiel mit dem A/B-Modus.

Testsystem (eine Maschine, zwei Spiele: Nimm die Zahlen als Anhaltspunkt, nicht als Garantie):

| | |
|---|---|
| Mainboard | Gigabyte GA-8IPE1000-G (Rev. 4.x), BIOS F5 |
| CPU | Intel Pentium 4 3.0E (Prescott) |
| Speicher | 2 x 512 MB Kingston DDR400, Dual Channel |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 MB PCI im SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 MB AGP 8x |
| Sound | Sound Blaster Live! CT4830 |
| System | Windows 98 SE (4.10.2222 A) |
| Spiele | Unreal Gold und Driver, VSync aus, Entwicklungsversionen nach 0.2.0 |

Die Durchläufe wurden von Hand gespielt, nicht aus einer Demo wiedergegeben, die Unterschiede sind also ungefähr. Ein langsamerer Prozessor sollte mehr Millisekunden zahlen; das wurde nicht gemessen. Um dein eigenes System zu messen, verwende den [A/B-Modus](#die-kosten-des-overlays-messen).

## Sitzungsstatistik

Gemessen ab `[stats] skip_seconds` (standardmäßig 20) nach dem ersten Frame, um Logos und Intros auszulassen. `glideovl.log` erhält bei jedem Schließen eines Fensters (der letzte Block ist die ganze Sitzung):

- mittlere FPS und Frametime, schlechtester Frame;
- **1 % Low** und **0,1 % Low**: die mittleren FPS der langsamsten 1 % (0,1 %) der Frames. Andere Tools definieren sie womöglich als Perzentile, vergleiche also Gleiches mit Gleichem;
- **beste** und **schlechteste Sekunde**: FPS über aufeinanderfolgende Ein-Sekunden-Abschnitte.

Frames von einer Sekunde oder mehr (Level-Ladevorgänge, Alt+Tab) werden ausgelassen. Frametimes werden in einem Histogramm fester Größe gehalten (Schritte von 0,02 ms unter 20 ms, 0,1 ms unter 100 ms, 2 ms darüber), was die Genauigkeit der Lows begrenzt. Eine Sitzung, die kürzer als `skip_seconds` ist, schreibt keine Statistik. Menüs und Ladebildschirme zählen wie der Rest: Um einen bestimmten Abschnitt eines Spiels zu messen, ist eine [Benchmark-Aufzeichnung](#benchmark-aufzeichnung) das richtige Werkzeug.

`[stats] show` (standardmäßig an) zeigt `1% LOW` und `0.1%` im Overlay.

## Benchmark-Aufzeichnung

Drücke **Alt + F11**: `REC IN 2` zählt herunter (damit der Tastendruck selbst nicht gemessen wird), dann zeigt `REC 0:12` die verstrichene Zeit. Drücke erneut zum Beenden; auch das Schließen des Spiels beendet. Ein Druck während des Countdowns bricht ab. Die Anzeige erscheint auch bei ausgeblendetem Overlay.

Zwei Dateien erscheinen im [Benchmark-Ordner](#ausgabeordner), danach `BENCH SAVED` (oder `BENCH NOT SAVED`; `glideovl.log` nennt den Grund):

- `<game>_<date>_<time>_frametimes.csv`, im Format von Fraps: `Frame, Time (ms)`, mit der seit dem Start aufsummierten Zeit;
- `<game>_<date>_<time>_summary.txt`: Spiel, Glide, Karte, Auflösung, Prozessor, Windows-Version, Dauer, Frames, Mittelwerte, 1 % und 0,1 % Low, beste und schlechteste Sekunde.

Frametimes werden während der Aufzeichnung im Speicher gehalten und am Ende geschrieben, damit die Festplatte den Durchlauf nicht stört; das Spiel hält beim Schreiben kurz an. Frames von einer Sekunde oder mehr (Ladevorgänge) bleiben in der CSV, werden aber aus den Mittelwerten und Lows ausgelassen.

**Die CSV auswerten:** Die Zeit jedes Frames ist die Differenz aufeinanderfolgender Zeilen. Füge in einer Tabellenkalkulation eine Spalte `=B3-B2` hinzu und zeichne sie als Diagramm oder bilde ihren Mittelwert. Programme, die Fraps-Frametime-Dateien lesen, wie FRAFS Bench Viewer, sollten sie unverändert öffnen können (noch nicht überprüft).

## Screenshots und Gamma

**Alt + F1** speichert das nächste Frame im [Screenshot-Ordner](#ausgabeordner) als `<game>_<date>_<time>.bmp` (oder `.png`), danach erscheint `SHOT SAVED`. Diese Meldung ist nie im Bild, und standardmäßig auch das Overlay nicht (`include_overlay=1` behält es). Die Taste Druck wird nicht verwendet: Windows 9x meldet sie nicht zuverlässig. Das Spiel erhält die Taste ebenfalls: Wenn sie sich mit einer deiner Tasten überschneidet, wähle mit `[screenshot] key` eine andere.

Das Spiel hält nur an, während der Framebuffer in den Speicher gelesen wird; Umwandeln und Schreiben laufen in einem zweiten Thread. Immer nur ein Bild: Ein Tastendruck, während das vorherige noch geschrieben wird, wird ignoriert.

**Warum Gamma wichtig ist.** Eine 3dfx-Karte hält die Farben im Framebuffer ohne Gamma-Korrektur und wendet sie auf dem Weg zum Monitor an, eine rohe Kopie sieht also dunkler aus als das, was du gesehen hast. Das Bild bekommt dieselbe Korrektur:

| `[screenshot] gamma` | Angewendet |
|---|---|
| `auto` (Standard) | Was das Spiel zuletzt gesetzt hat (`grGammaCorrectionValue`; Glide 3: `guGammaCorrectionRGB` oder eine geladene Tabelle). Sonst die Treibereinstellung (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, aus der Umgebung oder der Registry). Sonst 1,3 |
| `1.0` | Nichts: der Framebuffer unverändert |
| `1.0` bis `3.0` | Dieser Wert |

Bei Voodoo2 skaliert der Treiber den Wert des Spiels mit deiner Einstellung geteilt durch 1,3, und bei Voodoo Graphics ersetzt deine Einstellung ihn; `auto` macht dasselbe. `glideovl.log` nennt, welchen Wert jedes Bild bekam. Gamma oder Helligkeit, die außerhalb von Glide eingestellt wurden (Monitor, Desktop), sind nicht im Bild.

Grenzen: Bei 16 Bit Farbtiefe werden die 5- und 6-Bit-Kanäle auf 8 Bit erweitert; die zusätzliche Filterung, die die Voodoo auf ihren Videoausgang anwendet, wird nicht nachgebildet. 32 bpp (Voodoo4/5) wird mit einer Framebuffer-Sperre gelesen. Bilder wurden auf echter Hardware mit einem Voodoo2-Paar im SLI bei 16 Bit Farbtiefe aufgenommen (Unreal Gold und Driver), wo das Lesen des Framebuffers eine kurze, spürbare Pause verursacht. Voodoo4/5, 32 bpp und Antialiasing (FSAA) wurden nicht auf echten Karten getestet. Ein Spiel, das geschlossen wird, während ein Bild geschrieben wird, ohne Glide ordnungsgemäß zu beenden, kann es unvollständig hinterlassen.

## Wie das Overlay gezeichnet wird

Bis v0.1.0 wurde der Text mit `grLfbLock` direkt in den Back-Buffer geschrieben. Eine Sperre wartet, bis die Karte ihre Warteschlange abgearbeitet hat, **in jedem Frame**, sodass das Overlay genau die Framerate störte, die es messen sollte; außerdem ist der LFB bei 32 bpp und FSAA auf VSA-100-Platinen (Voodoo4/5) problematisch.

Jetzt zeichnet der Standard-Renderer (`renderer=glide`) den Text als untexturierte Dreiecke mit iterierter Farbe:

- Es wird kein Texturspeicher benutzt und nichts hochgeladen: Die Texturen des Spiels bleiben unberührt.
- Der gesamte Glide-Zustand wird mit `grGlideGetState` gesichert und mit `grGlideSetState` rund um das Zeichnen wiederhergestellt. Das Overlay setzt außerdem seinen eigenen Koordinatenursprung, sodass es in derselben Ecke landet, egal was das Spiel mit `grSstOrigin` gewählt hat.
- Benachbarte Schriftpixel werden zu Rechtecken zusammengefasst, die nur gebaut werden, wenn sich der Text ändert (zweimal pro Sekunde). Höchstens 1536 Textrechtecke pro Frame, also **nie mehr als 6144 Dreiecke**: Ohne Hintergrund wird jedes Rechteck zweimal gezeichnet (Schatten und Text), mit Hintergrund einmal, plus zwei Dreiecke für den Kasten. Es wird kein Speicher angefordert.
- Glide verlangt die Eckpunktkoordinaten als `float`; der Proxy baut sie mit Integer-Code, sodass er nie das Kontrollwort oder den Stack der FPU berührt.

`renderer=lfb` behält die alte Methode bei. Vergleiche beide mit dem [A/B-Modus](#die-kosten-des-overlays-messen) weiter unten. Fehlt der echten `glide2x.dll` etwas, das der Glide-Renderer braucht, wird der LFB-Renderer benutzt und `glideovl.log` sagt es; wenn keiner von beiden funktionieren kann, leitet der Proxy nur weiter.

## Die Kosten des Overlays messen

**Shift + 1** wechselt zwischen *Overlay gezeichnet* und *nur messen*: Frames werden weiterhin gezählt und zeitgemessen, aber es wird nichts gezeichnet (es gibt keine Anzeige auf dem Bildschirm, denn sie zu zeichnen würde das kosten, was gemessen wird). Nachdem du ihn benutzt hast, bekommt `glideovl.log` eine Zeile pro Abschnitt und, wenn das Spiel geschlossen wird, den Vergleich. Ein Beispiel für das Format (Zahlen zur Veranschaulichung):

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

Der Prozentsatz ist die zusätzliche Frametime im Verhältnis zu *nur messen*.

Für verlässliche Zahlen:

- **Schalte VSync aus** (für Glide: `SET FX_GLIDE_SWAPINTERVAL=0` in `C:\AUTOEXEC.BAT`, dann neu starten; außerdem die eigene Option des Spiels). Mit VSync bewegt sich die Frametime in Bildwiederholschritten, die Kosten sehen also wie null oder wie ein ganzer Schritt aus. Das Log fügt einen Hinweis hinzu, wenn das Spiel selbst darum bittet zu warten.
- Verwende etwas **Wiederholbares** (ein Timedemo oder eine Aufzeichnung zum Abspielen). Lass dieselbe Demo einmal mit Zeichnen und einmal im Modus „nur messen“ laufen und drücke Shift + 1 zwischen den Durchläufen, nicht mitten in einem.
- Das Log misst auch, was zwischen den Durchläufen passiert (Menüs, Konsole), und diese Frames sind viel billiger oder teurer als die der Demo. Wenn das Spiel seine eigenen Timedemo-FPS meldet, **vergleiche diese beiden Werte**; sonst wechsle den Modus direkt vor und direkt nach dem Abschnitt, den du wiederholst, und vergleiche die `ab segment`-Zeilen.
- Lücken von 1 Sekunde oder mehr (Level-Ladevorgänge, Alt+Tab) werden ausgelassen.
- Es misst die Kosten des **Zeichnens**. Der Proxy zählt und leitet in beiden Modi weiter; um mit gar keinem Proxy zu vergleichen, entferne die DLL und verwende den Timedemo-Wert des Spiels selbst.
- Der Vergleich gilt für ein Glide-Fenster: Ein Spiel, das es neu öffnet (Auflösungswechsel), beginnt ein neues. Das Ausblenden des Overlays mit Alt + R zählt ebenfalls als *nicht gezeichnet*.

## Konfiguration (`glideovl.ini`)

Alle Schlüssel sind optional. Die Datei wird einmal gelesen, wenn das Spiel startet. Das [Konfigurationstool](#konfigurationstool) bearbeitet sie für dich; hier ist die vollständige Liste.

| Abschnitt / Schlüssel | Standard | Bedeutung |
|---------------|---------|---------|
| `[general] log` | `1` | `glideovl.log` schreiben (nie größer als 32 KiB) |
| `[general] real_dll` | *(Systemordner)* | Absoluter Pfad der echten `glide2x.dll`. Geprüft: `X:\…\*.dll`, kein `..` |
| `[general] real_dll3` | *(Systemordner)* | Dasselbe für die echte `glide3x.dll` |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Wohin Benchmarks gespeichert werden ([Regeln](#ausgabeordner)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Wohin Screenshots gespeichert werden |
| `[stats] skip_seconds` | `20` | Sekunden, die die [Sitzungsstatistik](#sitzungsstatistik) am Anfang ignoriert, 0–600 |
| `[stats] show` | `1` | Overlay-Zeilen `1% LOW` und `0.1%` |
| `[benchmark] key` · `alt` | `F11` · `1` | Tastenkürzel der [Aufzeichnung](#benchmark-aufzeichnung), wie `hotkey_key` und `hotkey_alt`; `none` schaltet es ab |
| `[benchmark] max_frames` | `100000` | Größe des Aufzeichnungspuffers, 1000–500000 |
| `[benchmark] max_files` | `100` | Aufzeichnungen, die im Ordner behalten werden, bevor neue abgelehnt werden, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | Tastenkürzel für [Screenshots](#screenshots-und-gamma); `none` schaltet es ab |
| `[screenshot] format` | `bmp` | `bmp` oder `png` |
| `[screenshot] gamma` | `auto` | `auto` oder `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = das Overlay im Bild behalten |
| `[overlay] enabled` | `1` | `0` = reines Pass-through, nichts wird eingehängt oder gezeichnet |
| `[overlay] renderer` | `auto` | `glide` (Dreiecke), `lfb` (Framebuffer-Sperre) oder `auto` = `glide` ([Details](#wie-das-overlay-gezeichnet-wird)) |
| `[overlay] size` | `0` | Textgröße in Prozent der 5×7-Schrift, 100–400. `0` = automatisch nach Bildschirmhöhe: 100 bis 719 Zeilen, 200 ab 720, 300 ab 1080. Ganzzahlige Vielfache (100, 200, 300, 400) sind die scharfen Größen |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br`: oben/unten, links/rechts |
| `[overlay] margin` | `2` | Pixel zwischen dem Overlay und den beiden Bildschirmrändern, 0–64 |
| `[overlay] color` | `white` | Farbe der Werte: `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Farbe der Namen: `3dfx` (das Orange des Logos) oder eine der obigen |
| `[overlay] background` | `1` | Halbtransparenter schwarzer Kasten hinter dem Text (`lfb` dunkelt jedes zweite Pixel ab); `0` = stattdessen Text mit Schatten |
| `[overlay] start_visible` | `1` | `0` = versteckt starten (zum Anzeigen das Tastenkürzel verwenden) |
| `[overlay] hotkey_key` | `R` | Ein Buchstabe, eine Ziffer, `F1`…`F12` oder `none`, um das Tastenkürzel abzuschalten |
| `[overlay] hotkey_alt` | `1` | `1` = jede der beiden Alt-Tasten, `2` = nur die linke Alt-Taste (Windows 9x unterscheidet sie womöglich nicht), `0` = die Taste allein |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | Tastenkürzel des A/B-Modus: Taste (wie `hotkey_key`), Shift verlangen, Alt verlangen (wie `hotkey_alt`). Das Spiel erhält die Tasten ebenfalls |
| `[overlay] fps` · `info` · `memory` | `1` | FPS; Glide-Version und Karte; Textur- und Framebuffer-Speicher |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Optionale Zeilen; jede [kostet Zeichenzeit](#auswirkung-auf-die-leistung) |

### Ausgabeordner

Benchmarks und Screenshots werden in zwei Ordnern gespeichert, standardmäßig in `voodoo-osd\` neben der DLL. Sie werden beim Start des Spiels angelegt, außer bei `enabled=0`.

Ein eigener Ordner muss sein:

- ein vollständiger Pfad auf einem lokalen Laufwerk, unterhalb seiner Wurzel (`C:\3dfx\Shots`, nicht `C:\`);
- kein Netzwerkpfad (`\\server\share`) und kein verbundenes Netzlaufwerk;
- reines ASCII, höchstens 179 Zeichen, ohne `..`, ohne Gerätenamen (`CON`, `NUL`, `COM1`…) oder Namen, die auf einen Punkt oder ein Leerzeichen enden;
- außerhalb der Windows- und Systemordner;
- vorhanden oder anlegbar und beschreibbar.

Andernfalls wird der Standard verwendet, und `glideovl.log` nennt den Grund. Abgesehen von seinem Log schreibt der Proxy nirgendwo sonst hin. Dateinamen wählt das Programm, eine vorhandene Datei wird nie überschrieben, und es wird nichts geschrieben, wenn die Festplatte fast voll ist.

## Einen Download überprüfen

Jedes Release enthält `SHA256SUMS` und eine signierte Build-Provenienz-Attestierung, erstellt von GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Releases sind unveränderlich: Sobald sie veröffentlicht sind, können weder ihre Dateien noch ihr Tag geändert werden. `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` prüft das ebenfalls.

### Fehlalarme von Virenscannern

Eine Proxy-DLL, die von einem Spiel geladen wird und Aufrufe an eine andere DLL weiterleitet, ist von der Konstruktion her dieselbe Technik, die manche Schadsoftware verwendet. Virenscanner können sie heuristisch melden. Dieses Projekt ist Open Source, baut keine Netzwerkverbindungen auf und schreibt nur sein Log neben die DLL und seine Dateien in die [Ausgabeordner](#ausgabeordner). **Wegen dieser Mehrdeutigkeit solltest du nur Dateien verwenden, die du von der Releases-Seite dieses Repositorys heruntergeladen und wie oben beschrieben überprüft hast.** Vertraue keinen Kopien von anderen Seiten.

## Kompatibilität

| Spiel | Karte(n) | Windows | Funktioniert? | Hinweise |
|------|---------|---------|--------|-------|
| Driver | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ✅ Funktioniert | Getestet in 800×600 und 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funktioniert | Getestet in 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funktioniert | Getestet in 800×600 und 1024×768, 60 Hz |
| Need for Speed IV: Road Challenge / High Stakes | 2× Voodoo2 12 MB, SLI | Windows 98 | ❌ Noch nicht | — |
| Quake II (Glide-Renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funktioniert | Getestet in 800×600 und 1024×768, 75 Hz |
| Unreal Gold (Glide-Renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funktioniert | Getestet in 800×600 und 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funktioniert | Getestet in 800×600, 60 Hz |
| Turok | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ❌ Noch nicht | — |

Melde Ergebnisse mit dem Issue-Formular *Game compatibility*.

## Kompilieren

Siehe [CONTRIBUTING.md](CONTRIBUTING.md) (auf Englisch): Open Watcom 2.0 unter Linux/WSL, `make CPU=6r all dist` (i686) oder `CPU=5r` (i586; die beiden Proxys und `voodoo-osd.exe`), `make test` für die Unit-Tests auf dem Host; `tools/selftest.sh` führt die Proxys und das Tool unter Wine aus. Releases sind in [docs/RELEASING.md](docs/RELEASING.md) beschrieben (auf Englisch).

## Sicherheit

Die DLL lebt im Prozess eines Spiels und ist deshalb defensiv geschrieben (begrenzte Strings, geprüfte Konfiguration, absolute DLL-Pfade, kein Netzwerk). Das Konfigurationstool folgt eigenen [Regeln](CLAUDE.md): Es berührt nur die oben genannten Dateien, prüft eine DLL anhand ihrer Versionsressource, bevor es sie ersetzt oder löscht, prüft jeden Pfad (auch die, die es aus seiner eigenen Liste zurückliest), liest die ausführbaren Dateien der Spiele mit geprüften Grenzen und hat keinen Netzwerkcode. Die CI führt CodeQL, `cppcheck`, eine OpenSSF-Scorecard-Analyse und die Prüfung der Workflows aus; jede GitHub Action ist per Commit-Hash festgelegt und wird von Dependabot aktuell gehalten. Um eine Sicherheitslücke zu melden, **eröffne kein öffentliches Issue**: siehe [SECURITY.md](SECURITY.md).

## Lizenz

[MIT](LICENSE). Hinweise zu Drittanbietern: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo und Glide sind Marken ihrer jeweiligen Inhaber. Dies ist ein unabhängiges, inoffizielles Projekt, weder mit ihnen verbunden noch von ihnen gebilligt; die Namen werden nur verwendet, um anzugeben, mit welcher Hardware und API es funktioniert.*
