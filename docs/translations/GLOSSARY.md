# Translation glossary

How `README.md` (English, the reference) is translated into Spanish (Spain), French, German, Italian and Dutch. Use it with [CONTRIBUTING.md](../../CONTRIBUTING.md#translations): the same words in every file, and the words the retro 3dfx community of each language actually uses, not the ones a dictionary would give.

The translations were drafted with the help of AI and are waiting for native speakers. Terms marked **†** are the ones we are least sure about: if you speak the language and know what people really say, open a [Translation fix](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml) issue.

## Not translated

- Code blocks, including the INI examples, shell commands and log lines.
- Option and section names of `glideovl.ini` (`[overlay] corner`), values (`tl`, `auto`), file and folder names (`glideovl.log`, `Benchmarks\<game>`), keys (**Alt + R**, **F11**), and command-line text.
- Names of cards (Voodoo2, Banshee), games (Unreal Gold), Windows versions, APIs and functions (Glide, `grBufferSwap`).
- What the program itself prints on screen: `FPS`, `1% LOW`, `REC`, `SHOT SAVED`, `BENCH SAVED`.
- Names of tabs, buttons and fields of `voodoo-osd.exe` (*Overlay*, *Capture*, *Install*, *Uninstall*, *Add game...*, *Profile*, *Template*): its interface is in English, so the text says what the user will see. Write them in italics or bold as `README.md` does, and explain them in the language if needed.
- The project name, `voodoo-osd`, and names such as 3dfx, Glide, SLI, FPS, BMP, PNG, CSV, RAM.

Translated: prose, table text (headers and cells, except what is in code), image captions, image alt texts, comments of the annotated sample of what is on screen.

Links: `#anchors` follow the translated headings (GitHub builds them from the heading text: lowercase, no punctuation, spaces as hyphens; `tools/check-translations.sh` checks them). Links to `docs/`, `CONTRIBUTING.md`, `SECURITY.md` and the other documents go to the English originals. The images are the same.

## Style per language

| | Spanish (Spain) | French | German | Italian | Dutch |
|---|---|---|---|---|---|
| File | `README.es.md` | `README.fr.md` | `README.de.md` | `README.it.md` | `README.nl.md` |
| Address | tú, imperative | vous | du | tu, imperative | je |
| Decimal separator in prose | `0,6 ms` | `0,6 ms` | `0,6 ms` | `0,6 ms` | `0,6 ms` |
| Percent | `1 %` | `1 %` (no-break space) | `1 %` | `1%` | `1%` |
| Quotes | «…» or "…" | « … » | „…“ | «…» | „…” |

The decimal separator only changes in prose and in table text. Inside code (`1.0`–`3.0`, `0.001`) and in version numbers (`2.56.0.2105`) it stays a dot. Keep the English order of the keys of a table so rows can be compared side by side.

## Terms

| English | Spanish | French | German | Italian | Dutch |
|---|---|---|---|---|---|
| overlay (the stats drawn on the game) | overlay | overlay | Overlay | overlay | overlay |
| on-screen display (OSD) | información en pantalla (OSD) | affichage à l'écran (OSD) | Bildschirmanzeige (OSD) | visualizzazione a schermo (OSD) | schermweergave (OSD) |
| frame | frame | image | Frame | frame | frame |
| frame time | tiempo de frame | frametime | Frametime | frame time | frametime |
| 1% low, 0.1% low | 1 % low, 0,1 % low | 1 % low, 0,1 % low | 1 % Low, 0,1 % Low | 1% low, 0,1% low | 1% low, 0,1% low |
| benchmark | benchmark | benchmark | Benchmark | benchmark | benchmark |
| benchmark recording | grabación de benchmark | enregistrement de benchmark | Benchmark-Aufzeichnung | registrazione del benchmark | benchmark-opname |
| screenshot | captura (de pantalla) | capture d'écran | Screenshot | screenshot | screenshot |
| card (3dfx accelerator) | tarjeta | carte | Karte | scheda | kaart |
| frame buffer, back buffer | framebuffer, back buffer | framebuffer, back buffer | Framebuffer, Back-Buffer | framebuffer, back buffer | framebuffer, backbuffer |
| texture memory | memoria de texturas | mémoire de textures | Texturspeicher | memoria texture | texturegeheugen |
| proxy (DLL) | DLL proxy | DLL proxy | Proxy-DLL | DLL proxy | proxy-DLL |
| the real DLL | la DLL real | la DLL d'origine | die Original-DLL | la DLL originale | de originele DLL |
| driver | driver | pilote | Treiber | driver | driver |
| forward (a call) | reenviar | transmettre | weiterleiten | inoltrare | doorsturen |
| pass-through † | pass-through | pass-through | Pass-through | pass-through | pass-through |
| draw (the overlay) | dibujar | dessiner | zeichnen | disegnare | tekenen |
| hotkey | atajo de teclado | raccourci clavier | Tastenkürzel | scorciatoia da tastiera | sneltoets |
| key | tecla | touche | Taste | tasto | toets |
| corner (of the screen) | esquina | coin | Ecke | angolo | hoek |
| gamma | gamma | gamma | Gamma | gamma | gamma |
| vsync | sincronización vertical (vsync) | synchronisation verticale (V-Sync) | vertikale Synchronisation (VSync) | sincronizzazione verticale (vsync) | verticale synchronisatie (vsync) |
| configuration tool | herramienta de configuración | outil de configuration | Konfigurationstool | strumento di configurazione | configuratietool |
| game | juego | jeu | Spiel | gioco | game |
| game folder / folder | carpeta del juego / carpeta | dossier du jeu / dossier | Spielordner / Ordner | cartella del gioco / cartella | gamemap / map |
| session statistics | estadísticas de la sesión | statistiques de session | Sitzungsstatistik | statistiche della sessione | sessiestatistieken |
| log (`glideovl.log`) † | log | journal | Log | log | log |
| real hardware | hardware real | matériel réel | echte Hardware | hardware reale | echte hardware |
| simulated Glide (the self-test's "fake Glide") † | Glide simulado | Glide simulé | simuliertes Glide | Glide simulato | gesimuleerde Glide |
| release (published version) | release | release | Release | release | release |
| version | versión | version | Version | versione | versie |
| checksum | suma de comprobación | somme de contrôle | Prüfsumme | checksum | controlesom |
| build provenance attestation † | atestación de procedencia de la compilación | attestation de provenance de la compilation | Build-Provenienz-Attestierung | attestazione di provenienza della build | build-herkomstattestatie |
| immutable release † | release inmutable | release immuable | unveränderliche Release | release immutabile | onveranderlijke release |
| antivirus false positive | falso positivo del antivirus | faux positif de l'antivirus | Fehlalarm des Virenscanners | falso positivo dell'antivirus | valse melding van de virusscanner |
| to build (from source) | compilar | compiler | kompilieren | compilare | compileren |
| compatibility | compatibilidad | compatibilité | Kompatibilität | compatibilità | compatibiliteit |

Notes:

- **Frame, French:** *image* is what French speakers say for a frame in "images par seconde". A picture saved by the screenshot key is always a *capture*, so the two do not mix. Compounds (*frametime*) keep the English word.
- **Driver:** French uses *pilote* everywhere; Spanish, Italian and Dutch retro communities say *driver*; German says *Treiber*. The Dutch Windows word *stuurprogramma* sounds official and is not used.
- **Card:** in running text this is always the 3dfx accelerator, so *tarjeta*, *carte*, *Karte*, *scheda*, *kaart* are enough; *tarjeta gráfica*, *carte graphique*, *Grafikkarte*, *scheda video*, *videokaart* are used only where the sentence would be ambiguous. Voodoo, Voodoo2... are cards, not "graphics cards", in the way people write about them.
- **Screenshot:** German, Italian and Dutch keep the English word; Spanish and French have an established one.
- **Hotkey / key:** *hotkey* is the key combination that triggers an action; *key* is a single key (`F11`).
- **Pass-through:** explain it once in each file (the proxy forwards everything and draws nothing) and keep the English word afterwards.
- **Log:** the French *journal* is the usual IT word, the others use *log* as the community does.
- **"1% low":** the on-screen label is `1% LOW` in every language (program output); the term in prose follows the table.
