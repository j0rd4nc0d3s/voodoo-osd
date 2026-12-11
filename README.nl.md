<!-- translated-from: README.md sha256:08718f56025d1abff66c91a099138feac31ca93483b46662fac1d2c57d656967 -->
<p align="center"><a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a></p>

> **Vertaling van de [Engelse README](README.md), gemaakt met hulp van AI.** Bij verschillen geldt de Engelse versie. Correcties zijn welkom: open een [melding voor een vertaalcorrectie](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml).

<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd: overlay met statistieken op het scherm voor 3dfx Glide-games op Windows 9x" width="100%">
</h1>

<p align="center">
  <b>Overlay met statistieken op het scherm, benchmarks en screenshots voor 3dfx Glide 2.x- en 3.x-games op Windows 9x/ME</b><br>
  FPS · 1% low · geheugen · Glide-versie · kaart en SLI — als <code>glide2x.dll</code> / <code>glide3x.dll</code> om gewoon neer te zetten, zonder driverwijzigingen.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Nieuwste release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="Licentie: MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Platform: Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="3dfx-kaarten, Glide 2.x en 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Versie 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Controle van workflows" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Beveiligingsbeleid" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot: GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions vastgezet met commit-hash" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Releases met attestatie en onveranderlijk" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **Status: 1.0.** De nieuwste versie staat op de [Releases-pagina](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). De tests op echte hardware betreffen Windows 98 SE met een paar Voodoo2-kaarten van 12 MB in SLI en `glide2x.dll`, met zes games, waarvan één (Driver) ook op een Voodoo3 3000 PCI; twee andere games werken nog niet; zie [Compatibiliteit](#compatibiliteit). De configuratietool is gebruikt op Windows 98 SE met die games en opent op Windows 11; Windows 95, ME, 2000 en XP zijn niet getest. `glide3x.dll` en de overige kaartfamilies zijn alleen getest met een gesimuleerde Glide; zie [Ondersteunde kaarten](#ondersteunde-kaarten). Resultaten met andere games en kaarten zijn welkom.

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="De overlay in Unreal Gold: FPS, 1% en 0,1% low, texture- en framebuffergeheugen, Glide-versie en kaart, in de linkerbovenhoek" width="100%">
  <br>
  <i>Unreal Gold op 1024x768 op een paar Voodoo2-kaarten in SLI, opgeslagen met de screenshottoets en <code>include_overlay=1</code>. De lows tonen <code>--</code> tijdens de eerste 20 seconden.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II met een minimale overlay in de rechterbovenhoek: FPS, Glide-versie en kaart" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc met alle regels van de overlay in de linkerbovenhoek: FPS, lows, geheugen, resolutie, RAM, Glide-versie en kaart" width="49%">
  <br>
  <i>Links: Quake II (800x600), met alleen de regels FPS en info, in de rechterbovenhoek (<code>corner=tr</code>). Rechts: Croc (800x600) met alle regels aan. Hetzelfde paar Voodoo2-kaarten in SLI, dezelfde screenshottoets.</i>
</p>

## Inhoud

[Functies](#functies) · [Kaarten](#ondersteunde-kaarten) · [Installatie](#installatie) · [Configuratietool](#configuratietool) · [Gebruik](#gebruik) · [Prestaties](#invloed-op-de-prestaties) · [Statistieken](#sessiestatistieken) · [Benchmarks](#benchmark-opname) · [Screenshots](#screenshots-en-gamma) · [Tekenen](#hoe-de-overlay-wordt-getekend) · [Kosten](#de-kosten-van-de-overlay-meten) · [Configuratie](#configuratie-glideovlini) · [Een download controleren](#een-download-controleren) · [Compatibiliteit](#compatibiliteit) · [Compileren](#compileren) · [Beveiliging](#beveiliging)

## Functies

- **Klein:** proxy's die elke Glide-aanroep doorsturen naar de originele DLL en 5×7-bitmaptekst in een hoek van het scherm tekenen vlak vóór elke bufferwissel, met de eigen driehoeken van Glide. Geen C-runtime, geen FPU-instructies in de proxy, geen textures en geen framebuffer-lock voor de overlay. Tekenen heeft een [gemeten prijs](#invloed-op-de-prestaties).
- **Configuratietool:** `voodoo-osd.exe` installeert de proxy's in de map van een game en bewerkt `glideovl.ini` met een live voorbeeld van de overlay. Klassiek Win32-venster, geen installatieprogramma, niets blijft draaien. Zie [hieronder](#configuratietool).
- **Veilig door ontwerp:** laadt de echte Glide-DLL alleen via een absoluut pad, raakt het netwerk nooit aan, schrijft alleen zijn in grootte beperkte log naast de DLL en zijn eigen bestanden in de [uitvoermappen](#uitvoermappen), controleert elke waarde van zijn INI en valt terug op pure pass-through als iets wat het nodig heeft ontbreekt.
- **Wat het toont:** FPS, 1% en 0,1% low, texture- en framebuffergeheugen, de echte Glide-versie, de kaart met zijn geheugen, SLI-status of aantal chips en de gebruikte kaart. Optioneel frametime, resolutie en systeem-RAM.
- **Benchmarks:** een toets legt elke frametime vast in een csv in Fraps-stijl, met een tekstsamenvatting.
- **Screenshots:** een toets slaat het frame op als BMP of PNG, met de gamma van de kaart toegepast zodat het beeld niet donkerder is dan wat de monitor liet zien.
- **Controleerbare releases:** deterministisch gepakte zip, `SHA256SUMS`, GitHub-attestatie van de herkomst van de build, onveranderlijke GitHub-releases.

Hoe het werkt:

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Ondersteunde kaarten

| Kaart | Glide 2.x | Glide 3.x | Getest |
|-------|-----------|-----------|--------|
| Voodoo Graphics | ja | ja | alleen gesimuleerde Glide |
| Voodoo Rush | ja | geen driver-DLL om mee te vergelijken | alleen gesimuleerde Glide |
| Voodoo2, enkel | ja | ja | alleen gesimuleerde Glide |
| Voodoo2, SLI | ja | ja | **echte hardware** met `glide2x.dll`; `glide3x.dll` alleen gesimuleerde Glide |
| Twee Voodoo2 zonder SLI | ja | ja | alleen gesimuleerde Glide |
| Banshee | ja | ja | alleen gesimuleerde Glide |
| Voodoo3 | ja | ja | **echte hardware** met `glide2x.dll` (één game); `glide3x.dll` alleen gesimuleerde Glide |
| Voodoo4 / Voodoo5 | ja | ja | alleen gesimuleerde Glide |

Glide 1.x (`glide.dll`) wordt niet ondersteund. Details, bijzondere gevallen (32 bpp, FSAA, OpenGL-games, Windows 2000/XP) en de testmatrix staan in [docs/HARDWARE.md](docs/HARDWARE.md) (in het Engels).

### Beperkingen

- **32 bpp (Voodoo4/5):** `renderer=lfb` tekent niets; hij schrijft alleen 16-bpp RGB565. Gebruik de standaardrenderer.
- **FSAA (Voodoo4/5):** `renderer=lfb` wordt uitgeschakeld wanneer `FX_GLIDE_AA_SAMPLE` groter is dan 1. FSAA dat alleen in het configuratiescherm van de driver is ingeschakeld wordt **niet gedetecteerd**: gebruik dan geen `lfb`.
- **Banshee en nieuwer met Glide 2.x:** er worden geen geheugengrootte en geen aantal chips getoond (de driver meldt geen echte waarden).

## Vereisten

- Windows 95/98/ME (2000/XP werkt mogelijk als de 3dfx-driver Glide levert; niet getest)
- Een 3dfx-kaart met zijn Glide-driver geïnstalleerd
- Een game die Glide 2.x (`glide2x.dll`) of Glide 3.x (`glide3x.dll`) gebruikt

## Installatie

1. Download de release-zip en **controleer hem** (zie [hieronder](#een-download-controleren)).
2. Installeer hem **met de [configuratietool](#configuratietool)** (aanbevolen) of **met de hand**:

   **Met de tool.** Pak de hele map uit op een plek van jezelf, bijvoorbeeld `C:\Software\voodoo-osd` (niet `C:\WINDOWS`), open `voodoo-osd.exe`, ga naar het tabblad *Install*, kies de `.exe` van de game en druk op *Install*. De tool leest welke Glide-DLL de game gebruikt, laat zien wat hij met elk bestand gaat doen voordat je op de knop drukt, en kopieert `glide2x.dll` en/of `glide3x.dll` en een `glideovl.ini` naar de map van de game.

   **Met de hand.** Kopieer `glideovl.ini` naar de **eigen map van de game**, naast de `.exe` van de game (bij sommige games is dat een submap `System`, bijv. Unreal Gold), plus de DLL die de game gebruikt:
   - `glide2x.dll` voor Glide 2.x-games (de meeste Glide-games);
   - `glide3x.dll` voor Glide 3.x-games.

   Als je niet weet welke, kopieer dan beide: degene die de game niet laadt doet niets.
3. Start de game. De overlay verschijnt in de hoek die je hebt gekozen (standaard linksboven; zie `corner` [hieronder](#configuratie-glideovlini)). `glideovl.log` laat zien welke API actief is (`api: glide2x` of `api: glide3x`).

> **Vervang nooit de DLL's in `C:\WINDOWS\SYSTEM`.** Dat is de echte runtime van de driver en de proxy's hebben die nodig. Zet de proxy's alleen in de map van de game. De tool weigert iets anders te doen.

> **Een game die al een eigen `glide2x.dll` in zijn map heeft** (sommige hebben er een): de tool stopt en meldt het, omdat dat bestand niet voodoo-osd is en de tool een bestand dat niet van hemzelf is nooit vervangt of verwijdert. Verplaats de DLL van de game eerst met de hand; geef daarna, als je wilt dat de proxy die gebruikt in plaats van die in `C:\WINDOWS\SYSTEM`, het pad op in `real_dll` (of `real_dll3`) van `glideovl.ini`.

### Verwijderen

Met de tool: tabblad *Install*, *Uninstall* (hij vraagt toestemming voordat hij `glideovl.ini` en `glideovl.log` verwijdert en raakt je benchmarks en screenshots nooit aan). Met de hand: verwijder `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` en de map `voodoo-osd` uit de map van de game (en je eigen [uitvoermappen](#uitvoermappen), als je die hebt ingesteld). Verder wordt niets gewijzigd.

## Configuratietool

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, tabblad Overlay: de opties links en een live voorbeeld van de overlay rechts" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, tabblad Capture: benchmark-opname, screenshots met een gammavoorbeeld en de mappen" width="49%">
  <br>
  <i>De tabbladen Overlay en Capture (onder Wine; het venster is ongeveer 600x430 pixels en heeft het klassieke Windows-uiterlijk).</i>
</p>

`voodoo-osd.exe` is een gewoon programma: kopieer het naast de DLL's, open het, verander wat je wilt en sluit het. **Er blijft niets draaien**, en de proxy's lezen nog steeds alleen `glideovl.ini`. Het heeft geen installatieprogramma, geen andere bestanden en geen netwerk nodig; het is geschreven voor Windows 95, 98, ME, 2000 en XP (alleen de Win32-ANSI-functies van Windows 95; **getest op Windows 98 SE, waar het is gebruikt om de games uit de [compatibiliteitstabel](#compatibiliteit) in te stellen, en het opent op Windows 11; de andere versies zijn niet getest**), past op een scherm van 640x480 en alles kan met het toetsenbord.

- **Profile** (bovenaan): één item per game, zoals in dgVoodoo, plus het *Template* (de `glideovl.ini` naast de tool, gebruikt voor nieuwe games). Elk item toont de game, welke van onze DLL's in zijn map staan en de map; als je het kiest, wordt **de eigen `glideovl.ini` van die game** geladen. Een game komt in de lijst als je hem met de tool installeert of met *Add game...* (kies zijn `glideovl.ini`, voor games die je met de hand hebt geïnstalleerd). De tool onthoudt de game die je het laatst bewerkte; de lijst staat in `voodoo-osd.ini` naast de tool, dus je kunt hem in één map bewaren (bijvoorbeeld `C:\Soft\voodoo-osd`) en al je games van daaruit beheren. Alleen een bestand met de naam `glideovl.ini` kan worden bewerkt.
- **Overlay:** ingeschakeld, aan het begin zichtbaar, renderer, grootte, hoek, marge, kleuren, achtergrond, de toetsen voor tonen/verbergen en A/B en de regels die worden getoond, met een **live voorbeeld** getekend door dezelfde code die de overlay in de game tekent, met realistische voorbeeldgetallen, op 640x480, 800x600, 1024x768...
- **Capture:** benchmark-opname (toets, buffer, bewaarde bestanden), aan het begin weggelaten statistieken, screenshots (toets, formaat, gamma automatisch of vast met een schuifregelaar en een strook die de framebuffer vóór en na de gamma toont) en de mappen waar benchmarks en screenshots naartoe gaan. Een map wordt gecontroleerd met de regels van de proxy zelf (lokale schijf; geen netwerk, cd-rom, `..`, apparaatnamen of Windows-mappen).
- **Install:** de `.exe` van de game geeft aan welke DLL hij gebruikt; een tabel toont wat *Install* met elk bestand gaat doen voordat je erop drukt (kopiëren, een oudere voodoo-osd-DLL vervangen, behouden of geblokkeerd); *Uninstall*; de games waarin hij heeft geïnstalleerd; de 3dfx-kaarten die in het systeem zijn gevonden; geavanceerde instellingen (`log`, `real_dll`, `real_dll3`) en knoppen om `glideovl.log` en de uitvoermappen te openen.
- **About:** versie, licentie, vermeldingen en het adres van dit project.

**Benchmarks en screenshots, één map per game.** Wanneer de tool een game installeert, schrijft hij de volledige paden `benchmarks_dir` en `screenshots_dir` in de `glideovl.ini` van die game: `Benchmarks\<game>` en `Screenshots\<game>` onder de eigen map van de tool (`<game>` is de naam van de map van de game; voor een map met de naam `System`, `Bin`... wordt ook de map erboven toegevoegd, bijv. `Unreal_Gold_System`, zodat twee games geen map delen). Alles wat je opneemt komt op één plek terecht, per game geordend, in plaats van in veel `voodoo-osd`-mappen. Als je de tool verplaatst, pas dan de paden aan op het tabblad *Capture*. Zonder de tool gaan de bestanden naar `voodoo-osd\` in de map van de game, zoals voorheen.

**Wat hij aanraakt en wat hij nooit doet.** Hij schrijft de `glideovl.ini` die je hebt gekozen (alleen de sleutels die je hebt gewijzigd, met `WritePrivateProfileStringA`, zodat je commentaar en onbekende sleutels blijven staan; hij maakt een `glideovl.ini.bak` vóór de eerste schrijfactie en controleert of het bestand wordt teruggelezen zoals ingesteld), zijn eigen `voodoo-osd.ini` (de lijst met games) en, als je op *Install* drukt, de DLL's en een nieuwe `glideovl.ini` in de map van de game. Een DLL is alleen "van ons" als zijn versieresource dat zegt; hij overschrijft of verwijdert nooit een ander bestand, raakt `C:\WINDOWS` of de map `SYSTEM` daarin nooit aan en overschrijft nooit een bestaande `glideovl.ini`. Als er een bestand in de weg zit dat niet van ons is, stopt hij en wordt er helemaal niets gewijzigd. De regels staan in [CLAUDE.md](CLAUDE.md) en [SECURITY.md](SECURITY.md); hoe het werkt, in [docs/TOOL.md](docs/TOOL.md) (in het Engels).

## Gebruik

| Toets | Actie |
|-------|-------|
| **Alt + R** | Overlay tonen / verbergen (elke Alt-toets; instelbaar) |
| **Alt + F11** | Een [benchmark-opname](#benchmark-opname) starten / stoppen |
| **Alt + F1** | Een [screenshot](#screenshots-en-gamma) opslaan |
| **Shift + 1** | A/B-modus: wisselt tussen *overlay getekend* en *alleen meten* ([kosten](#de-kosten-van-de-overlay-meten)) |

De games ontvangen deze toetsen ook. Een verborgen overlay tekent niets, behalve de korte indicatoren `REC` en `SHOT SAVED`.

Wat er standaard op het scherm staat, met de namen in oranje en de waarden in wit:

```
FPS      78.0               frames per seconde, elke halve seconde bijgewerkt
1% LOW   60.8               de langzaamste 1% van de frames, sinds het begin van de sessie
0.1%     44.2               de langzaamste 0,1%
MEM 1.2/4 0.5/4MB FB 3.0/4MB   gebruikt / totaal texturegeheugen van elke TMU, gebruikt / totaal framebuffer (per kaart)
GLIDE 2.56.0.2105           versie van de originele Glide-DLL
2X VOODOO2 12MB SLI         kaart, geheugen van ÉÉN kaart, SLI aan/uit ("2X" = twee kaarten in SLI)
```

Optionele regels: `FRAME 11.06 MS` (gemiddelde frametime), de resolutie (`1024X768 60HZ`) en het systeem-`RAM`. Gemiddelden en uitersten worden niet getekend: ze staan in de log en in de benchmarksamenvattingen.

Opmerkingen:

- **SLI:** textures worden op beide kaarten gedupliceerd, dus het totaal aan textures is dat van één kaart (8 MB op een Voodoo2 van 12 MB). De framebuffer is verdeeld over de kaarten, dus elke kaart houdt de helft vast.
- **Texture "gebruikt"** is het geheugen waarin de game heeft geschreven sinds het venster werd geopend, door elke download en zijn adresbereik te volgen, per TMU. Glide heeft geen aanroep om texturegeheugen vrij te geven, dus het getal daalt niet wanneer een game het hergebruikt. Textures die via de `gu`-hulpfuncties van Glide worden geladen, zijn niet te zien. Paletten en NCC-tabellen (`grTexDownloadTable`) nemen geen texturegeheugen in beslag. Bij kaarten met uniform geheugen wordt alleen het gebruikte totaal getoond. **De gebruikte framebuffer is exact** (buffers × breedte × hoogte × 2 bytes).
- Het processormodel en zijn bij benadering snelheid gaan naar `glideovl.log` en naar de benchmarksamenvattingen.
- De tijden komen van `QueryPerformanceCounter`, in microseconden. Zonder deze vallen de frametimes terug op in milliseconden getelde gemiddelden, en zijn de lows, de A/B-modus en de benchmark-opname niet beschikbaar.
- `1% LOW` en `0.1%` tonen `--` tijdens de eerste `skip_seconds` (20) van de [sessie](#sessiestatistieken).
- De sessiestatistieken worden naar `glideovl.log` geschreven wanneer de game sluit ([details](#sessiestatistieken)).

Als er iets niet goed lijkt, open dan `glideovl.log` (naast de DLL). Een gezonde start ziet er zo uit:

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

Een "missing" export is een export die de driver van je kaart niet heeft en een andere familie wel. De proxy levert een stub die 0 teruggeeft en de log noemt hem; dit is normaal.

## Invloed op de prestaties

**De overlay tekenen is niet gratis, en de kosten nemen toe met de hoeveelheid tekst.** Frames tellen en timen kost bijna niets; de prijs is het tekenen van de tekens, elk frame.

**Met het standaardscherm kun je rekenen op ongeveer 0,6 tot 0,7 ms per frame (3 tot 4%)** op een systeem zoals hieronder:

| Game | Overlay op het scherm | Frametime, vergeleken met niet tekenen |
|---|---|---|
| Unreal Gold, 1024x768 | standaard, 6 regels (ongeveer 800 driehoeken) | +0,63 ms (+4,0%) |
| Driver, 800x600 | standaard, 6 regels | +0,70 ms (+3,3%) |
| Unreal Gold, 1024x768 | 3 regels (eerdere indeling, ongeveer 440 driehoeken) | ongeveer +0,3 ms (+2%) |
| Unreal Gold, 1024x768 | 9 regels (eerdere indeling, ongeveer 1500 driehoeken) | ongeveer +1,4 ms (+10%) |
| elke | niets (alleen meten, of verborgen met Alt + R) | referentie |

Dit zijn schattingen: binnen één sessie verschillen stukken gameplay meer van elkaar dan de gemeten kosten. Zet regels uit in `glideovl.ini` om de overlay goedkoper te maken, of verberg hem met **Alt + R** om een game zonder tekenkosten te meten (opname en statistieken blijven werken, en tijdens het opnemen wordt alleen de indicator `REC` getekend).

De kosten hangen ook af van de scène: in zware scènes is gezien dat de tijd die aan het tekenen van de overlay wordt besteed oploopt tot enkele milliseconden, waarschijnlijk omdat de kaart achterloopt. Controleer je eigen game met de A/B-modus.

Testsysteem (één machine, twee games: neem de cijfers als richtlijn, niet als garantie):

| | |
|---|---|
| Moederbord | Gigabyte GA-8IPE1000-G (rev. 4.x), BIOS F5 |
| CPU | Intel Pentium 4 3.0E (Prescott) |
| Geheugen | 2 x 512 MB Kingston DDR400, dual channel |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 MB PCI in SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 MB AGP 8x |
| Geluid | Sound Blaster Live! CT4830 |
| Systeem | Windows 98 SE (4.10.2222 A) |
| Games | Unreal Gold en Driver, vsync uit, ontwikkelversies na 0.2.0 |

De runs zijn met de hand gespeeld, niet afgespeeld vanaf een demo, dus de verschillen zijn bij benadering. Een langzamere processor zou meer milliseconden moeten betalen; dat is niet gemeten. Gebruik de [A/B-modus](#de-kosten-van-de-overlay-meten) om je eigen systeem te meten.

## Sessiestatistieken

Gemeten vanaf `[stats] skip_seconds` (standaard 20) na het eerste frame, om logo's en intro's weg te laten. `glideovl.log` krijgt, telkens wanneer een venster sluit (het laatste blok is de hele sessie):

- gemiddelde FPS en frametime, slechtste frame;
- **1% low** en **0,1% low**: de gemiddelde FPS van de langzaamste 1% (0,1%) van de frames. Andere tools kunnen ze als percentielen definiëren, dus vergelijk gelijke met gelijke;
- **beste** en **slechtste seconde**: FPS over opeenvolgende stukken van één seconde.

Frames van een seconde of meer (levelladingen, Alt+Tab) worden weggelaten. Frametimes worden bewaard in een histogram van vaste grootte (stappen van 0,02 ms onder 20 ms, 0,1 ms onder 100 ms, 2 ms erboven), wat de nauwkeurigheid van de lows begrenst. Een sessie die korter is dan `skip_seconds` schrijft geen statistieken. Menu's en laadschermen tellen mee zoals de rest: om één stuk van een game te meten, is een [benchmark-opname](#benchmark-opname) het juiste gereedschap.

`[stats] show` (standaard aan) zet `1% LOW` en `0.1%` op de overlay.

## Benchmark-opname

Druk op **Alt + F11**: `REC IN 2` telt af (zodat de toetsaanslag zelf niet wordt gemeten), daarna toont `REC 0:12` de verstreken tijd. Druk nogmaals om te stoppen; het sluiten van de game stopt ook. Een aanslag tijdens het aftellen annuleert. De indicator verschijnt ook met een verborgen overlay.

Twee bestanden verschijnen in de [benchmarkmap](#uitvoermappen), daarna `BENCH SAVED` (of `BENCH NOT SAVED`; `glideovl.log` zegt waarom):

- `<game>_<date>_<time>_frametimes.csv`, in het formaat van Fraps: `Frame, Time (ms)`, met de sinds het begin opgetelde tijd;
- `<game>_<date>_<time>_summary.txt`: game, Glide, kaart, resolutie, processor, Windows-versie, duur, frames, gemiddelden, 1% en 0,1% low, beste en slechtste seconde.

Frametimes worden tijdens de opname in het geheugen bewaard en aan het eind geschreven, zodat de schijf de run niet verstoort; de game pauzeert kort terwijl ze worden geschreven. Frames van een seconde of meer (levelladingen) blijven in de csv, maar worden weggelaten uit de gemiddelden en lows.

**De csv analyseren:** de tijd van elk frame is het verschil tussen opeenvolgende rijen. Voeg in een spreadsheet een kolom `=B3-B2` toe en maak er een grafiek van of bereken het gemiddelde. Programma's die Fraps-frametimebestanden lezen, zoals FRAFS Bench Viewer, zouden hem ongewijzigd moeten kunnen openen (nog niet geverifieerd).

## Screenshots en gamma

**Alt + F1** slaat het volgende frame op in de [screenshotmap](#uitvoermappen) als `<game>_<date>_<time>.bmp` (of `.png`), waarna `SHOT SAVED` verschijnt. Die melding staat nooit in het beeld, en standaard de overlay ook niet (`include_overlay=1` behoudt hem). Print Screen wordt niet gebruikt: Windows 9x meldt die toets niet betrouwbaar. De game ontvangt de toets ook: als hij botst met een van de jouwe, kies dan een andere met `[screenshot] key`.

De game pauzeert alleen terwijl de framebuffer in het geheugen wordt gelezen; converteren en schrijven gebeurt in een tweede thread. Eén beeld tegelijk: een toetsaanslag terwijl het vorige nog wordt geschreven, wordt genegeerd.

**Waarom gamma ertoe doet.** Een 3dfx-kaart bewaart kleuren in de framebuffer zonder gammacorrectie en past die toe op weg naar de monitor, dus een ruwe kopie ziet er donkerder uit dan wat je zag. Het beeld krijgt dezelfde correctie:

| `[screenshot] gamma` | Toegepast |
|---|---|
| `auto` (standaard) | Wat de game het laatst instelde (`grGammaCorrectionValue`; Glide 3: `guGammaCorrectionRGB` of een geladen tabel). Anders de instelling van de driver (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, uit de omgeving of het register). Anders 1,3 |
| `1.0` | Niets: de framebuffer zoals hij is |
| `1.0` tot `3.0` | Die waarde |

Op Voodoo2 schaalt de driver de waarde van de game met jouw instelling gedeeld door 1,3, en op Voodoo Graphics vervangt jouw instelling die; `auto` doet hetzelfde. `glideovl.log` zegt welke waarde elk beeld kreeg. Gamma of helderheid die buiten Glide zijn ingesteld (monitor, bureaublad) staan niet in het beeld.

Beperkingen: bij 16-bits kleur worden de kanalen van 5 en 6 bits uitgebreid tot 8 bits; de extra filtering die de Voodoo op zijn video-uitgang toepast, wordt niet nagebootst. 32 bpp (Voodoo4/5) wordt gelezen met een framebuffer-lock. Er zijn beelden gemaakt op echte hardware met een paar Voodoo2-kaarten in SLI bij 16-bits kleur (Unreal Gold en Driver), waar het lezen van de framebuffer een korte, merkbare pauze veroorzaakt. Voodoo4/5, 32 bpp en antialiasing (FSAA) zijn niet getest op echte kaarten. Een game die wordt gesloten terwijl een beeld wordt geschreven zonder Glide netjes af te sluiten, kan het onvolledig achterlaten.

## Hoe de overlay wordt getekend

Tot en met v0.1.0 werd de tekst met `grLfbLock` rechtstreeks in de backbuffer geschreven. Een lock wacht tot de kaart zijn wachtrij heeft afgewerkt, **elk frame**, dus de overlay verstoorde juist de framerate die hij mat; de LFB is bovendien lastig met 32 bpp en FSAA op VSA-100-kaarten (Voodoo4/5).

Nu tekent de standaardrenderer (`renderer=glide`) de tekst als ongetextureerde driehoeken met geïtereerde kleur:

- Er wordt geen texturegeheugen gebruikt en niets geüpload: de textures van de game blijven onaangeroerd.
- De hele Glide-status wordt opgeslagen met `grGlideGetState` en hersteld met `grGlideSetState` rond het tekenen. De overlay stelt ook zijn eigen coördinatenoorsprong in, zodat hij in dezelfde hoek terechtkomt, welke oorsprong de game ook koos met `grSstOrigin`.
- Naburige letterpixels worden samengevoegd tot rechthoeken, die alleen worden opgebouwd wanneer de tekst verandert (twee keer per seconde). Hooguit 1536 tekstrechthoeken per frame, dus **nooit meer dan 6144 driehoeken**: zonder achtergrond wordt elke rechthoek twee keer getekend (schaduw en tekst), met achtergrond één keer, plus twee driehoeken voor het vak. Er wordt geen geheugen gealloceerd.
- Glide wil de hoekpuntcoördinaten als `float`; de proxy bouwt ze met integercode, dus hij raakt het controlewoord en de stack van de FPU nooit aan.

`renderer=lfb` behoudt de oude methode. Vergelijk ze met de [A/B-modus](#de-kosten-van-de-overlay-meten) hieronder. Als de echte `glide2x.dll` iets mist wat de Glide-renderer nodig heeft, wordt de LFB-renderer gebruikt en `glideovl.log` meldt dat; als geen van beide kan werken, stuurt de proxy alleen door.

## De kosten van de overlay meten

**Shift + 1** wisselt tussen *overlay getekend* en *alleen meten*: frames worden nog steeds geteld en getimed, maar er wordt niets getekend (er is geen indicator op het scherm, want die tekenen zou kosten wat je meet). Nadat je hem hebt gebruikt, krijgt `glideovl.log` één regel per stuk en, wanneer de game sluit, de vergelijking. Een voorbeeld van het formaat (illustratieve getallen):

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

Het percentage is de extra frametime ten opzichte van *alleen meten*.

Voor getallen die je kunt vertrouwen:

- **Zet vsync uit** (voor Glide: `SET FX_GLIDE_SWAPINTERVAL=0` in `C:\AUTOEXEC.BAT`, en herstart; ook de eigen optie van de game). Met vsync beweegt de frametime in verversingsstappen, dus de kosten lijken nul of een hele stap. De log voegt een opmerking toe wanneer de game zelf vraagt te wachten.
- Gebruik iets **herhaalbaars** (een timedemo of een replay). Draai dezelfde demo één keer met tekenen en één keer in de modus alleen meten, en druk op Shift + 1 tussen de runs, niet midden in een run.
- De log timet ook wat er tussen de runs gebeurt (menu's, console), en die frames zijn veel goedkoper of duurder dan die van de demo. Als de game zijn eigen timedemo-FPS meldt, **vergelijk dan die twee getallen**; wissel anders van modus vlak vóór en vlak na het stuk dat je herhaalt en vergelijk de `ab segment`-regels.
- Gaten van 1 seconde of meer (levelladingen, Alt+Tab) worden weggelaten.
- Het meet de kosten van het **tekenen**. De proxy blijft in beide modi tellen en doorsturen; om te vergelijken met helemaal geen proxy, verwijder je de DLL en gebruik je het timedemo-getal van de game zelf.
- De vergelijking geldt voor één Glide-venster: een game die het heropent (resolutiewissel) begint een nieuwe. Het verbergen van de overlay met Alt + R telt ook als *niet getekend*.

## Configuratie (`glideovl.ini`)

Alle sleutels zijn optioneel. Het bestand wordt één keer gelezen, wanneer de game start. De [configuratietool](#configuratietool) bewerkt het voor je; dit is de volledige lijst.

| Sectie / sleutel | Standaard | Betekenis |
|---------------|---------|---------|
| `[general] log` | `1` | Schrijf `glideovl.log` (nooit groter dan 32 KiB) |
| `[general] real_dll` | *(systeemmap)* | Absoluut pad naar de echte `glide2x.dll`. Gecontroleerd: `X:\…\*.dll`, geen `..` |
| `[general] real_dll3` | *(systeemmap)* | Hetzelfde voor de echte `glide3x.dll` |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Waar benchmarks worden opgeslagen ([regels](#uitvoermappen)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Waar screenshots worden opgeslagen |
| `[stats] skip_seconds` | `20` | Seconden die de [sessiestatistieken](#sessiestatistieken) aan het begin negeren, 0–600 |
| `[stats] show` | `1` | Overlayregels `1% LOW` en `0.1%` |
| `[benchmark] key` · `alt` | `F11` · `1` | Sneltoets van de [opname](#benchmark-opname), als `hotkey_key` en `hotkey_alt`; `none` schakelt hem uit |
| `[benchmark] max_frames` | `100000` | Grootte van de opnamebuffer, 1000–500000 |
| `[benchmark] max_files` | `100` | Opnamen die in de map worden bewaard voordat nieuwe worden geweigerd, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | Sneltoets voor [screenshots](#screenshots-en-gamma); `none` schakelt hem uit |
| `[screenshot] format` | `bmp` | `bmp` of `png` |
| `[screenshot] gamma` | `auto` | `auto` of `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = houd de overlay in het beeld |
| `[overlay] enabled` | `1` | `0` = pure pass-through, er wordt niets gehooked of getekend |
| `[overlay] renderer` | `auto` | `glide` (driehoeken), `lfb` (framebuffer-lock) of `auto` = `glide` ([details](#hoe-de-overlay-wordt-getekend)) |
| `[overlay] size` | `0` | Tekstgrootte in procenten van het 5×7-lettertype, 100–400. `0` = automatisch naar schermhoogte: 100 tot 719 regels, 200 vanaf 720, 300 vanaf 1080. Gehele veelvouden (100, 200, 300, 400) zijn de scherpe formaten |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br`: boven/onder, links/rechts |
| `[overlay] margin` | `2` | Pixels tussen de overlay en de twee schermranden, 0–64 |
| `[overlay] color` | `white` | Kleur van de waarden: `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Kleur van de namen: `3dfx` (het oranje van het logo) of een van de bovenstaande |
| `[overlay] background` | `1` | Halfdoorzichtig zwart vak achter de tekst (`lfb` verduistert om de andere pixel); `0` = in plaats daarvan tekst met schaduw |
| `[overlay] start_visible` | `1` | `0` = begin verborgen (gebruik de sneltoets om hem te tonen) |
| `[overlay] hotkey_key` | `R` | Een letter, een cijfer, `F1`…`F12`, of `none` om de sneltoets uit te schakelen |
| `[overlay] hotkey_alt` | `1` | `1` = een van beide Alt-toetsen, `2` = alleen de linker Alt (Windows 9x maakt mogelijk geen onderscheid), `0` = de toets alleen |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | Sneltoets van de A/B-modus: toets (als `hotkey_key`), Shift vereisen, Alt vereisen (als `hotkey_alt`). De game ontvangt de toetsen ook |
| `[overlay] fps` · `info` · `memory` | `1` | FPS; Glide-versie en kaart; texture- en framebuffergeheugen |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Optionele regels; elke regel [kost tekentijd](#invloed-op-de-prestaties) |

### Uitvoermappen

Benchmarks en screenshots worden in twee mappen opgeslagen, standaard in `voodoo-osd\` naast de DLL. Ze worden aangemaakt wanneer de game start, tenzij `enabled=0`.

Een eigen map moet zijn:

- een volledig pad op een lokale schijf, onder de hoofdmap ervan (`C:\3dfx\Shots`, niet `C:\`);
- geen netwerkpad (`\\server\share`) en geen gekoppelde netwerkschijf;
- gewone ASCII, hoogstens 179 tekens, zonder `..`, apparaatnamen (`CON`, `NUL`, `COM1`…) of namen die op een punt of een spatie eindigen;
- buiten de Windows- en systeemmappen;
- bestaand of aan te maken, en beschrijfbaar.

Anders wordt de standaard gebruikt en `glideovl.log` zegt waarom. Afgezien van zijn log schrijft de proxy nergens anders. Bestandsnamen worden door het programma gekozen, een bestaand bestand wordt nooit overschreven en er wordt niets geschreven als de schijf bijna vol is.

## Een download controleren

Elke release bevat `SHA256SUMS` en een ondertekende attestatie van de herkomst van de build, gemaakt door GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Releases zijn onveranderlijk: eenmaal gepubliceerd kunnen hun bestanden en tag niet meer worden gewijzigd. `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` controleert dat ook.

### Valse meldingen van virusscanners

Een proxy-DLL die door een game wordt geladen en aanroepen doorstuurt naar een andere DLL is, door zijn ontwerp, dezelfde techniek die sommige malware gebruikt. Virusscanners kunnen hem heuristisch markeren. Dit project is open source, maakt geen netwerkverbindingen en schrijft alleen zijn log naast de DLL en zijn bestanden in de [uitvoermappen](#uitvoermappen). **Vanwege die dubbelzinnigheid moet je alleen bestanden gebruiken die je van de Releases-pagina van deze repository hebt gedownload en hebt gecontroleerd zoals hierboven.** Vertrouw geen kopieën van andere sites.

## Compatibiliteit

| Game | Kaart(en) | Windows | Werkt het? | Opmerkingen |
|------|---------|---------|--------|-------|
| Driver | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ✅ Werkt | Getest op 800×600 en 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Werkt | Getest op 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Werkt | Getest op 800×600 en 1024×768, 60 Hz |
| Need for Speed IV: Road Challenge / High Stakes | 2× Voodoo2 12 MB, SLI | Windows 98 | ❌ Nog niet | — |
| Quake II (Glide-renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Werkt | Getest op 800×600 en 1024×768, 75 Hz |
| Unreal Gold (Glide-renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Werkt | Getest op 800×600 en 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Werkt | Getest op 800×600, 60 Hz |
| Turok | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ❌ Nog niet | — |

Meld resultaten met het meldingsformulier *Game compatibility*.

## Compileren

Zie [CONTRIBUTING.md](CONTRIBUTING.md) (in het Engels): Open Watcom 2.0 op Linux/WSL, `make CPU=6r all dist` (i686) of `CPU=5r` (i586; de twee proxy's en `voodoo-osd.exe`), `make test` voor de unittests op de host; `tools/selftest.sh` draait de proxy's en de tool onder Wine. Releases worden beschreven in [docs/RELEASING.md](docs/RELEASING.md) (in het Engels).

## Beveiliging

De DLL leeft in het proces van een game en is daarom defensief geschreven (begrensde strings, gecontroleerde configuratie, absolute DLL-paden, geen netwerk). De configuratietool volgt zijn eigen [regels](CLAUDE.md): hij raakt alleen de hierboven genoemde bestanden aan, controleert een DLL aan de hand van zijn versieresource voordat hij hem vervangt of verwijdert, controleert elk pad (ook die hij uit zijn eigen lijst terugleest), leest uitvoerbare bestanden van games met gecontroleerde grenzen en heeft geen netwerkcode. De CI draait CodeQL, `cppcheck`, een OpenSSF Scorecard-analyse en de controle van de workflows; elke GitHub Action is vastgezet met een commit-hash en wordt door Dependabot bijgehouden. Om een kwetsbaarheid te melden, **open geen openbaar issue**: zie [SECURITY.md](SECURITY.md).

## Licentie

[MIT](LICENSE). Vermeldingen van derden: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo en Glide zijn handelsmerken van hun respectieve eigenaren. Dit is een onafhankelijk, onofficieel project, niet verbonden aan of goedgekeurd door hen; de namen worden alleen gebruikt om aan te geven met welke hardware en API het werkt.*
