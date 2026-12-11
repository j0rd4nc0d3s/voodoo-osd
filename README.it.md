<!-- translated-from: README.md sha256:08718f56025d1abff66c91a099138feac31ca93483b46662fac1d2c57d656967 -->
<p align="center"><a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a></p>

> **Traduzione del [README in inglese](README.md), realizzata con l'aiuto dell'IA.** In caso di differenze, fa fede la versione inglese. Le correzioni sono benvenute: apri una [segnalazione di correzione della traduzione](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml).

<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd: overlay di statistiche a schermo per i giochi 3dfx Glide su Windows 9x" width="100%">
</h1>

<p align="center">
  <b>Overlay di statistiche a schermo, benchmark e screenshot per i giochi 3dfx Glide 2.x e 3.x su Windows 9x/ME</b><br>
  FPS · 1% low · memoria · versione di Glide · scheda e SLI — come <code>glide2x.dll</code> / <code>glide3x.dll</code> da copiare così come sono, senza toccare i driver.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Ultima release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="Licenza: MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Piattaforma: Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="Schede 3dfx, Glide 2.x e 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Versione 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Analisi dei workflow" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Politica di sicurezza" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot: GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions fissate tramite hash del commit" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Release attestate e immutabili" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **Stato: 1.0.** L'ultima versione si trova nella [pagina delle Release](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). I test su hardware reale riguardano Windows 98 SE con una coppia di Voodoo2 da 12 MB in SLI e `glide2x.dll`, con sei giochi, uno dei quali (Driver) anche su una Voodoo3 3000 PCI; altri due giochi non funzionano ancora; vedi [Compatibilità](#compatibilità). Lo strumento di configurazione è stato usato su Windows 98 SE con quei giochi e si apre su Windows 11; Windows 95, ME, 2000 e XP non sono stati provati. `glide3x.dll` e le restanti famiglie di schede sono state provate solo con un Glide simulato; vedi [Schede supportate](#schede-supportate). I risultati con altri giochi e altre schede sono benvenuti.

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="L'overlay in Unreal Gold: FPS, 1% e 0,1% low, memoria texture e framebuffer, versione di Glide e scheda, nell'angolo in alto a sinistra" width="100%">
  <br>
  <i>Unreal Gold a 1024x768 su una coppia di Voodoo2 in SLI, salvato con il tasto degli screenshot e <code>include_overlay=1</code>. I low mostrano <code>--</code> durante i primi 20 secondi.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II con un overlay minimo nell'angolo in alto a destra: FPS, versione di Glide e scheda" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc con tutte le righe dell'overlay nell'angolo in alto a sinistra: FPS, low, memoria, risoluzione, RAM, versione di Glide e scheda" width="49%">
  <br>
  <i>A sinistra: Quake II (800x600), con solo le righe FPS e info, nell'angolo in alto a destra (<code>corner=tr</code>). A destra: Croc (800x600) con tutte le righe attive. Stessa coppia di Voodoo2 in SLI, stesso tasto degli screenshot.</i>
</p>

## Indice

[Funzionalità](#funzionalità) · [Schede](#schede-supportate) · [Installazione](#installazione) · [Strumento di configurazione](#strumento-di-configurazione) · [Uso](#uso) · [Prestazioni](#impatto-sulle-prestazioni) · [Statistiche](#statistiche-di-sessione) · [Benchmark](#registrazione-dei-benchmark) · [Screenshot](#screenshot-e-gamma) · [Disegno](#come-viene-disegnato-loverlay) · [Costo](#misurare-il-costo-delloverlay) · [Configurazione](#configurazione-glideovlini) · [Verificare un download](#verificare-un-download) · [Compatibilità](#compatibilità) · [Compilazione](#compilazione) · [Sicurezza](#sicurezza)

## Funzionalità

- **Piccolo:** proxy che inoltrano ogni chiamata Glide alla DLL originale e disegnano testo bitmap 5×7 in un angolo dello schermo subito prima di ogni scambio dei buffer, con i triangoli di Glide stesso. Nessun runtime C, nessuna istruzione FPU nel proxy, nessuna texture e nessun blocco del framebuffer per l'overlay. Il disegno ha un [costo misurato](#impatto-sulle-prestazioni).
- **Strumento di configurazione:** `voodoo-osd.exe` installa i proxy nella cartella di un gioco e modifica `glideovl.ini` con un'anteprima dal vivo dell'overlay. Finestra Win32 classica, nessun installer, niente resta in esecuzione. Vedi [sotto](#strumento-di-configurazione).
- **Sicuro per progetto:** carica la DLL Glide originale solo tramite percorso assoluto, non tocca mai la rete, scrive solo il suo log di dimensione limitata accanto alla DLL e i propri file nelle [cartelle di output](#cartelle-di-output), valida ogni valore del suo INI e, se manca qualcosa di cui ha bisogno, ripiega su un puro pass-through.
- **Cosa mostra:** FPS, 1% e 0,1% low, memoria texture e framebuffer, versione reale di Glide, scheda con la sua memoria, stato dello SLI o numero di chip e la scheda in uso. Opzionalmente frame time, risoluzione e RAM di sistema.
- **Benchmark:** un tasto registra ogni frame time in un CSV in stile Fraps, con un riepilogo di testo.
- **Screenshot:** un tasto salva il frame come BMP o PNG, con la gamma della scheda applicata, in modo che l'immagine non sia più scura di quanto mostrava il monitor.
- **Release verificabili:** zip impacchettato in modo deterministico, `SHA256SUMS`, attestazione di provenienza della build di GitHub, release GitHub immutabili.

Come funziona:

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Schede supportate

| Scheda | Glide 2.x | Glide 3.x | Provata |
|--------|-----------|-----------|---------|
| Voodoo Graphics | sì | sì | solo Glide simulato |
| Voodoo Rush | sì | nessuna DLL del driver con cui confrontare | solo Glide simulato |
| Voodoo2, singola | sì | sì | solo Glide simulato |
| Voodoo2, SLI | sì | sì | **hardware reale** con `glide2x.dll`; `glide3x.dll` solo Glide simulato |
| Due Voodoo2 senza SLI | sì | sì | solo Glide simulato |
| Banshee | sì | sì | solo Glide simulato |
| Voodoo3 | sì | sì | **hardware reale** con `glide2x.dll` (un gioco); `glide3x.dll` solo Glide simulato |
| Voodoo4 / Voodoo5 | sì | sì | solo Glide simulato |

Glide 1.x (`glide.dll`) non è supportato. I dettagli, i casi particolari (32 bpp, FSAA, giochi OpenGL, Windows 2000/XP) e la matrice dei test sono in [docs/HARDWARE.md](docs/HARDWARE.md) (in inglese).

### Limitazioni

- **32 bpp (Voodoo4/5):** `renderer=lfb` non disegna nulla; scrive solo RGB565 a 16 bpp. Usa il renderer predefinito.
- **FSAA (Voodoo4/5):** `renderer=lfb` viene disattivato quando `FX_GLIDE_AA_SAMPLE` è maggiore di 1. Un FSAA attivato solo dal pannello di controllo del driver **non viene rilevato**: non usare `lfb` in quel caso.
- **Banshee e successive con Glide 2.x:** non vengono mostrati né la quantità di memoria né il numero di chip (il driver non riporta quelli reali).

## Requisiti

- Windows 95/98/ME (2000/XP possono funzionare se il driver 3dfx fornisce Glide; non provato)
- Una scheda 3dfx con il suo driver Glide installato
- Un gioco che usa Glide 2.x (`glide2x.dll`) o Glide 3.x (`glide3x.dll`)

## Installazione

1. Scarica lo zip della release e **verificalo** (vedi [sotto](#verificare-un-download)).
2. Installalo **con lo [strumento di configurazione](#strumento-di-configurazione)** (consigliato) o **a mano**:

   **Con lo strumento.** Decomprimi l'intera cartella in un posto tuo, per esempio `C:\Software\voodoo-osd` (non `C:\WINDOWS`), apri `voodoo-osd.exe`, vai alla scheda *Install*, scegli l'`.exe` del gioco e premi *Install*. Lo strumento legge quale DLL Glide usa il gioco, mostra cosa farà con ogni file prima che tu prema il pulsante e copia `glide2x.dll` e/o `glide3x.dll` e un `glideovl.ini` nella cartella del gioco.

   **A mano.** Copia `glideovl.ini` nella **cartella del gioco stesso**, accanto all'`.exe` del gioco (per alcuni giochi è una sottocartella `System`, p. es. Unreal Gold), più la DLL che il gioco usa:
   - `glide2x.dll` per i giochi Glide 2.x (la maggior parte dei giochi Glide);
   - `glide3x.dll` per i giochi Glide 3.x.

   Se non sai quale, copiale entrambe: quella che il gioco non carica non fa nulla.
3. Avvia il gioco. L'overlay appare nell'angolo che hai scelto (in alto a sinistra per impostazione predefinita; vedi `corner` [sotto](#configurazione-glideovlini)). `glideovl.log` dice quale API è attiva (`api: glide2x` o `api: glide3x`).

> **Non sostituire mai le DLL in `C:\WINDOWS\SYSTEM`.** Sono il runtime reale del driver e i proxy ne hanno bisogno. Metti i proxy solo nella cartella del gioco. Lo strumento si rifiuta di fare altrimenti.

> **Un gioco che ha già una propria `glide2x.dll` nella sua cartella** (alcuni ce l'hanno): lo strumento si ferma e te lo dice, perché quel file non è voodoo-osd e lo strumento non sostituisce né elimina mai un file che non sia suo. Sposta prima a mano la DLL del gioco; poi, se vuoi che il proxy usi quella invece di quella in `C:\WINDOWS\SYSTEM`, indica il suo percorso in `real_dll` (o `real_dll3`) di `glideovl.ini`.

### Disinstallazione

Con lo strumento: scheda *Install*, *Uninstall* (chiede conferma prima di eliminare `glideovl.ini` e `glideovl.log` e non tocca mai i tuoi benchmark e screenshot). A mano: elimina `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` e la cartella `voodoo-osd` dalla cartella del gioco (e le tue [cartelle di output](#cartelle-di-output), se ne hai impostate). Nient'altro viene modificato.

## Strumento di configurazione

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, scheda Overlay: le opzioni a sinistra e un'anteprima dal vivo dell'overlay a destra" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, scheda Capture: registrazione dei benchmark, screenshot con un campione di gamma e le cartelle" width="49%">
  <br>
  <i>Le schede Overlay e Capture (in esecuzione con Wine; la finestra è di circa 600x430 pixel e ha l'aspetto classico di Windows).</i>
</p>

`voodoo-osd.exe` è un programma normale: copialo accanto alle DLL, aprilo, cambia quello che vuoi, chiudilo. **Niente resta in esecuzione**, e i proxy continuano a leggere solo `glideovl.ini`. Non ha bisogno di installer, di altri file né della rete; è scritto per Windows 95, 98, ME, 2000 e XP (solo le funzioni Win32 ANSI di Windows 95; **provato su Windows 98 SE, dove è stato usato per preparare i giochi della [tabella di compatibilità](#compatibilità), e si apre su Windows 11; le altre versioni non sono state provate**), sta in uno schermo da 640x480 e tutto si può fare con la tastiera.

- **Profile** (in alto): una voce per gioco, come in dgVoodoo, più il *Template* (il `glideovl.ini` accanto allo strumento, usato per i giochi nuovi). Ogni voce mostra il gioco, quali delle nostre DLL sono installate nella sua cartella e la cartella; sceglierla carica **il `glideovl.ini` proprio di quel gioco**. Un gioco entra nell'elenco quando lo installi con lo strumento o con *Add game...* (scegli il suo `glideovl.ini`, per i giochi installati a mano). Lo strumento ricorda il gioco che stavi modificando; l'elenco è conservato in `voodoo-osd.ini` accanto allo strumento, quindi puoi tenerlo in un'unica cartella (per esempio `C:\Soft\voodoo-osd`) e gestire da lì tutti i tuoi giochi. Si può modificare solo un file chiamato `glideovl.ini`.
- **Overlay:** attivato, visibile all'avvio, renderer, dimensione, angolo, margine, colori, sfondo, i tasti per mostrare/nascondere e per A/B e le righe da mostrare, con un'**anteprima dal vivo** disegnata dallo stesso codice che disegna l'overlay nel gioco, con numeri di esempio realistici, a 640x480, 800x600, 1024x768...
- **Capture:** registrazione dei benchmark (tasto, buffer, file conservati), statistiche escluse all'inizio, screenshot (tasto, formato, gamma automatica o fissa con un cursore e una striscia che mostra il framebuffer prima e dopo la gamma) e le cartelle dove vanno benchmark e screenshot. Una cartella viene controllata con le regole del proxy stesso (disco locale; niente rete, CD-ROM, `..`, nomi di dispositivo né cartelle di Windows).
- **Install:** l'`.exe` del gioco indica quale DLL usa; una tabella mostra cosa farà *Install* con ogni file prima di premerlo (copiare, sostituire una DLL voodoo-osd più vecchia, mantenere o bloccato); *Uninstall*; i giochi in cui l'ha installato; le schede 3dfx trovate nel sistema; le impostazioni avanzate (`log`, `real_dll`, `real_dll3`) e pulsanti per aprire `glideovl.log` e le cartelle di output.
- **About:** versione, licenza, avvisi e indirizzo di questo progetto.

**Benchmark e screenshot, una cartella per gioco.** Quando lo strumento installa un gioco, scrive i percorsi completi `benchmarks_dir` e `screenshots_dir` nel `glideovl.ini` di quel gioco: `Benchmarks\<game>` e `Screenshots\<game>` dentro la cartella dello strumento stesso (`<game>` è il nome della cartella del gioco; per una cartella chiamata `System`, `Bin`... viene aggiunta anche quella sopra, p. es. `Unreal_Gold_System`, così due giochi non condividono una cartella). Tutto ciò che registri finisce in un unico posto, organizzato per gioco, invece che in tante cartelle `voodoo-osd`. Se sposti lo strumento, modifica i percorsi nella scheda *Capture*. Senza lo strumento i file vanno in `voodoo-osd\` dentro la cartella del gioco, come prima.

**Cosa tocca e cosa non fa mai.** Scrive il `glideovl.ini` che hai scelto (solo le chiavi che hai cambiato, con `WritePrivateProfileStringA`, così i tuoi commenti e le chiavi sconosciute restano; crea un `glideovl.ini.bak` prima della prima scrittura e controlla che il file venga riletto come impostato), il proprio `voodoo-osd.ini` (l'elenco dei giochi) e, quando premi *Install*, le DLL e un nuovo `glideovl.ini` nella cartella del gioco. Una DLL è "nostra" solo se lo dice la sua risorsa di versione; non sovrascrive né elimina mai nessun altro file, non tocca mai `C:\WINDOWS` né la sua cartella `SYSTEM` e non sovrascrive mai un `glideovl.ini` esistente. Se in mezzo c'è un file che non è nostro, si ferma e non viene modificato assolutamente nulla. Le regole sono in [CLAUDE.md](CLAUDE.md) e [SECURITY.md](SECURITY.md); come funziona, in [docs/TOOL.md](docs/TOOL.md) (in inglese).

## Uso

| Tasto | Azione |
|-------|--------|
| **Alt + R** | Mostra / nascondi l'overlay (qualsiasi tasto Alt; configurabile) |
| **Alt + F11** | Avvia / ferma una [registrazione di benchmark](#registrazione-dei-benchmark) |
| **Alt + F1** | Salva uno [screenshot](#screenshot-e-gamma) |
| **Shift + 1** | Modalità A/B: passa da *overlay disegnato* a *solo misura* ([costo](#misurare-il-costo-delloverlay)) |

Anche i giochi ricevono questi tasti. Un overlay nascosto non disegna nulla, salvo i brevi indicatori `REC` e `SHOT SAVED`.

Cosa c'è a schermo per impostazione predefinita, con i nomi in arancione e i valori in bianco:

```
FPS      78.0               fotogrammi al secondo, aggiornato ogni mezzo secondo
1% LOW   60.8               l'1% di frame più lenti, dall'inizio della sessione
0.1%     44.2               lo 0,1% più lento
MEM 1.2/4 0.5/4MB FB 3.0/4MB   memoria texture usata / totale di ogni TMU, framebuffer usato / totale (per scheda)
GLIDE 2.56.0.2105           versione della DLL Glide originale
2X VOODOO2 12MB SLI         scheda, memoria di UNA scheda, SLI sì/no ("2X" = due schede in SLI)
```

Righe opzionali: `FRAME 11.06 MS` (frame time medio), la risoluzione (`1024X768 60HZ`) e la `RAM` di sistema. Le medie e gli estremi non vengono disegnati: sono nel log e nei riepiloghi dei benchmark.

Note:

- **SLI:** le texture sono duplicate su entrambe le schede, quindi il totale texture è quello di una scheda (8 MB su una Voodoo2 da 12 MB). Il framebuffer è diviso tra le schede, quindi ognuna ne contiene metà.
- **Texture "usata"** è la memoria in cui il gioco ha scritto da quando si è aperta la finestra, seguendo ogni download e il suo intervallo di indirizzi, per TMU. Glide non ha alcuna chiamata per liberare la memoria texture, quindi il valore non scende quando un gioco la riutilizza. Le texture caricate con le funzioni di utilità `gu` di Glide non si vedono. Le palette e le tabelle NCC (`grTexDownloadTable`) non occupano memoria texture. Sulle schede con memoria unificata viene mostrato solo il totale usato. **Il framebuffer usato è esatto** (buffer × larghezza × altezza × 2 byte).
- Il modello del processore e la sua velocità approssimativa vanno in `glideovl.log` e nei riepiloghi dei benchmark.
- I tempi vengono da `QueryPerformanceCounter`, in microsecondi. Senza di esso i frame time ripiegano su medie contate in millisecondi, e i low, la modalità A/B e la registrazione dei benchmark non sono disponibili.
- `1% LOW` e `0.1%` mostrano `--` per i primi `skip_seconds` (20) della [sessione](#statistiche-di-sessione).
- Le statistiche di sessione vengono scritte in `glideovl.log` alla chiusura del gioco ([dettagli](#statistiche-di-sessione)).

Se qualcosa non sembra a posto, apri `glideovl.log` (accanto alla DLL). Un avvio regolare ha questo aspetto:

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

Un'esportazione "missing" è una che il driver della tua scheda non ha e che un'altra famiglia ha. Il proxy fornisce uno stub che restituisce 0 e il log la nomina; è normale.

## Impatto sulle prestazioni

**Disegnare l'overlay non è gratis, e il costo cresce con la quantità di testo.** Contare e cronometrare i frame non costa quasi nulla; il prezzo è disegnare i caratteri, a ogni frame.

**Con la schermata predefinita, aspettati circa 0,6–0,7 ms per frame (3–4%)** su un sistema come quello qui sotto:

| Gioco | Overlay a schermo | Frame time, rispetto al non disegnare |
|---|---|---|
| Unreal Gold, 1024x768 | predefinito, 6 righe (circa 800 triangoli) | +0,63 ms (+4,0%) |
| Driver, 800x600 | predefinito, 6 righe | +0,70 ms (+3,3%) |
| Unreal Gold, 1024x768 | 3 righe (disposizione precedente, circa 440 triangoli) | circa +0,3 ms (+2%) |
| Unreal Gold, 1024x768 | 9 righe (disposizione precedente, circa 1500 triangoli) | circa +1,4 ms (+10%) |
| qualsiasi | niente (solo misura, o nascosto con Alt + R) | riferimento |

Sono stime: all'interno di una sessione, tratti di gioco diversi differiscono tra loro più del costo che si misura. Disattiva righe in `glideovl.ini` per rendere l'overlay più economico, oppure nascondilo con **Alt + R** per misurare un gioco senza alcun costo di disegno (registrazione e statistiche continuano a funzionare, e durante la registrazione viene disegnato solo l'indicatore `REC`).

Il costo dipende anche dalla scena: in quelle pesanti il tempo speso a disegnare l'overlay è arrivato a diversi millisecondi, probabilmente perché la scheda è in ritardo. Controlla il tuo gioco con la modalità A/B.

Sistema di prova (una macchina, due giochi: prendi le cifre come indicazione, non come garanzia):

| | |
|---|---|
| Scheda madre | Gigabyte GA-8IPE1000-G (rev. 4.x), BIOS F5 |
| CPU | Intel Pentium 4 3.0E (Prescott) |
| Memoria | 2 x 512 MB Kingston DDR400, dual channel |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 MB PCI in SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 MB AGP 8x |
| Audio | Sound Blaster Live! CT4830 |
| Sistema | Windows 98 SE (4.10.2222 A) |
| Giochi | Unreal Gold e Driver, vsync disattivata, versioni di sviluppo successive alla 0.2.0 |

Le prove sono state giocate a mano, non riprodotte da una demo, quindi le differenze sono approssimative. Un processore più lento dovrebbe pagare più millisecondi; non è stato misurato. Per misurare il tuo sistema, usa la [modalità A/B](#misurare-il-costo-delloverlay).

## Statistiche di sessione

Misurate a partire da `[stats] skip_seconds` (20 per impostazione predefinita) dopo il primo frame, per escludere loghi e intro. `glideovl.log` riceve, ogni volta che si chiude una finestra (l'ultimo blocco è l'intera sessione):

- FPS e frame time medi, frame peggiore;
- **1% low** e **0,1% low**: gli FPS medi dell'1% (0,1%) di frame più lenti. Altri strumenti possono definirli come percentili, quindi confronta cose comparabili;
- **miglior** e **peggior secondo**: FPS su tratti consecutivi di un secondo.

I frame di un secondo o più (caricamenti di livello, Alt+Tab) vengono esclusi. I frame time sono conservati in un istogramma di dimensione fissa (passi di 0,02 ms sotto i 20 ms, 0,1 ms sotto i 100 ms, 2 ms sopra), il che limita la precisione dei low. Una sessione più corta di `skip_seconds` non scrive statistiche. Menu e schermate di caricamento contano come il resto: per misurare un tratto preciso di un gioco, lo strumento adatto è una [registrazione di benchmark](#registrazione-dei-benchmark).

`[stats] show` (attivo per impostazione predefinita) mette `1% LOW` e `0.1%` sull'overlay.

## Registrazione dei benchmark

Premi **Alt + F11**: `REC IN 2` fa il conto alla rovescia (così la pressione del tasto non viene misurata), poi `REC 0:12` mostra il tempo trascorso. Premilo di nuovo per fermare; anche chiudere il gioco ferma. Una pressione durante il conto alla rovescia annulla. L'indicatore compare anche con l'overlay nascosto.

Compaiono due file nella [cartella dei benchmark](#cartelle-di-output), poi `BENCH SAVED` (oppure `BENCH NOT SAVED`; `glideovl.log` dice perché):

- `<game>_<date>_<time>_frametimes.csv`, nel formato di Fraps: `Frame, Time (ms)`, con il tempo accumulato dall'inizio;
- `<game>_<date>_<time>_summary.txt`: gioco, Glide, scheda, risoluzione, processore, versione di Windows, durata, frame, medie, 1% e 0,1% low, miglior e peggior secondo.

I frame time sono tenuti in memoria durante la registrazione e scritti alla fine, così il disco non disturba la prova; il gioco si ferma brevemente mentre vengono scritti. I frame di un secondo o più (caricamenti) restano nel CSV ma sono esclusi da medie e low.

**Analizzare il CSV:** il tempo di ogni frame è la differenza tra righe consecutive. In un foglio di calcolo, aggiungi una colonna `=B3-B2`, poi tracciala in un grafico o calcolane la media. I programmi che leggono i file di frame time di Fraps, come FRAFS Bench Viewer, dovrebbero aprirlo così com'è (non ancora verificato).

## Screenshot e gamma

**Alt + F1** salva il frame successivo nella [cartella degli screenshot](#cartelle-di-output) come `<game>_<date>_<time>.bmp` (o `.png`), poi compare `SHOT SAVED`. Quell'avviso non è mai nell'immagine, e per impostazione predefinita nemmeno l'overlay (`include_overlay=1` lo mantiene). Il tasto Stamp non viene usato: Windows 9x non lo segnala in modo affidabile. Il gioco riceve anche il tasto: se è in conflitto con uno dei tuoi, scegline un altro con `[screenshot] key`.

Il gioco si ferma solo mentre il framebuffer viene letto in memoria; la conversione e la scrittura avvengono in un secondo thread. Un'immagine alla volta: la pressione del tasto mentre la precedente viene ancora scritta è ignorata.

**Perché la gamma conta.** Una scheda 3dfx tiene i colori nel framebuffer senza correzione gamma e la applica sulla via verso il monitor, quindi una copia grezza appare più scura di ciò che hai visto. L'immagine riceve la stessa correzione:

| `[screenshot] gamma` | Applicata |
|---|---|
| `auto` (predefinito) | Ciò che il gioco ha impostato per ultimo (`grGammaCorrectionValue`; Glide 3: `guGammaCorrectionRGB` o una tabella caricata). Altrimenti l'impostazione del driver (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, dall'ambiente o dal registro). Altrimenti 1,3 |
| `1.0` | Niente: il framebuffer così com'è |
| `1.0` a `3.0` | Quel valore |

Su Voodoo2 il driver scala il valore del gioco per la tua impostazione divisa per 1,3, e su Voodoo Graphics la tua impostazione lo sostituisce; `auto` fa lo stesso. `glideovl.log` dice quale valore ha ricevuto ogni immagine. La gamma o la luminosità impostate fuori da Glide (monitor, desktop) non sono nell'immagine.

Limiti: con colore a 16 bit, i canali a 5 e 6 bit vengono espansi a 8 bit; il filtraggio extra che la Voodoo applica alla sua uscita video non viene riprodotto. Il 32 bpp (Voodoo4/5) viene letto con un blocco del framebuffer. Sono state scattate immagini su hardware reale con una coppia di Voodoo2 in SLI a colore a 16 bit (Unreal Gold e Driver), dove leggere il framebuffer provoca una breve pausa percepibile. Voodoo4/5, 32 bpp e antialiasing (FSAA) non sono stati provati su schede reali. Un gioco chiuso mentre si scrive un'immagine senza spegnere Glide correttamente può lasciarla incompleta.

## Come viene disegnato l'overlay

Fino alla v0.1.0 il testo veniva scritto direttamente nel back buffer con `grLfbLock`. Un blocco aspetta che la scheda abbia finito la sua coda, **a ogni frame**, quindi l'overlay disturbava proprio il frame rate che misurava; inoltre l'LFB dà problemi con 32 bpp e FSAA sulle schede VSA-100 (Voodoo4/5).

Ora il renderer predefinito (`renderer=glide`) disegna il testo come triangoli senza texture con colore iterato:

- Non si usa memoria texture e non si carica nulla: le texture del gioco non vengono toccate.
- L'intero stato di Glide viene salvato con `grGlideGetState` e ripristinato con `grGlideSetState` attorno al disegno. L'overlay imposta anche la propria origine delle coordinate, così finisce nello stesso angolo qualunque origine il gioco abbia scelto con `grSstOrigin`.
- I pixel adiacenti del carattere vengono fusi in rettangoli, costruiti solo quando il testo cambia (due volte al secondo). Al massimo 1536 rettangoli di testo per frame, quindi **mai più di 6144 triangoli**: senza sfondo ogni rettangolo è disegnato due volte (ombra e testo), con lo sfondo una volta, più due triangoli per il riquadro. Non viene allocata memoria.
- Glide vuole le coordinate dei vertici come `float`; il proxy le costruisce con codice intero, quindi non tocca mai la parola di controllo né lo stack della FPU.

`renderer=lfb` mantiene il vecchio metodo. Confrontali con la [modalità A/B](#misurare-il-costo-delloverlay) più sotto. Se alla `glide2x.dll` originale manca qualcosa di cui il renderer Glide ha bisogno, si usa quello LFB e `glideovl.log` lo dice; se nessuno dei due può funzionare, il proxy si limita a inoltrare.

## Misurare il costo dell'overlay

**Shift + 1** passa da *overlay disegnato* a *solo misura*: i frame vengono ancora contati e cronometrati, ma non si disegna nulla (non c'è un indicatore a schermo, perché disegnarlo costerebbe ciò che si sta misurando). Dopo che l'hai usata, `glideovl.log` riceve una riga per tratto e, alla chiusura del gioco, il confronto. Un esempio del formato (numeri illustrativi):

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

La percentuale è il frame time in più rispetto a *solo misura*.

Per numeri affidabili:

- **Disattiva la vsync** (per Glide: `SET FX_GLIDE_SWAPINTERVAL=0` in `C:\AUTOEXEC.BAT`, poi riavvia; e anche l'opzione del gioco stesso). Con la vsync il frame time si muove a gradini di aggiornamento, quindi il costo sembra zero oppure un gradino intero. Il log aggiunge una nota quando è il gioco stesso a chiedere di aspettare.
- Usa qualcosa di **ripetibile** (un timedemo o una riproduzione). Esegui la stessa demo una volta con il disegno e una in modalità solo misura, premendo Shift + 1 tra una prova e l'altra, non nel mezzo di una.
- Il log cronometra anche ciò che accade tra una prova e l'altra (menu, console), e quei frame costano molto meno o molto più di quelli della demo. Se il gioco riporta i propri FPS del timedemo, **confronta quei due valori**; altrimenti cambia modalità subito prima e subito dopo il tratto che ripeti e confronta le righe `ab segment`.
- Gli intervalli di 1 secondo o più (caricamenti di livello, Alt+Tab) vengono esclusi.
- Misura il costo del **disegno**. Il proxy continua a contare e inoltrare in entrambe le modalità; per confrontare con nessun proxy, rimuovi la DLL e usa il valore del timedemo del gioco stesso.
- Il confronto riguarda una finestra Glide: un gioco che la riapre (cambio di risoluzione) ne inizia una nuova. Nascondere l'overlay con Alt + R conta anch'esso come *non disegnato*.

## Configurazione (`glideovl.ini`)

Tutte le chiavi sono facoltative. Il file viene letto una volta, all'avvio del gioco. Lo [strumento di configurazione](#strumento-di-configurazione) lo modifica per te; questo è l'elenco completo.

| Sezione / chiave | Predefinito | Significato |
|---------------|---------|---------|
| `[general] log` | `1` | Scrive `glideovl.log` (mai più grande di 32 KiB) |
| `[general] real_dll` | *(cartella di sistema)* | Percorso assoluto della `glide2x.dll` originale. Validato: `X:\…\*.dll`, senza `..` |
| `[general] real_dll3` | *(cartella di sistema)* | Lo stesso per la `glide3x.dll` originale |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Dove si salvano i benchmark ([regole](#cartelle-di-output)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Dove si salvano gli screenshot |
| `[stats] skip_seconds` | `20` | Secondi ignorati all'inizio dalle [statistiche di sessione](#statistiche-di-sessione), 0–600 |
| `[stats] show` | `1` | Righe `1% LOW` e `0.1%` dell'overlay |
| `[benchmark] key` · `alt` | `F11` · `1` | Scorciatoia della [registrazione](#registrazione-dei-benchmark), come `hotkey_key` e `hotkey_alt`; `none` la disattiva |
| `[benchmark] max_frames` | `100000` | Dimensione del buffer di registrazione, 1000–500000 |
| `[benchmark] max_files` | `100` | Registrazioni conservate nella cartella prima che le nuove vengano rifiutate, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | Scorciatoia dello [screenshot](#screenshot-e-gamma); `none` la disattiva |
| `[screenshot] format` | `bmp` | `bmp` o `png` |
| `[screenshot] gamma` | `auto` | `auto` o `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = mantiene l'overlay nell'immagine |
| `[overlay] enabled` | `1` | `0` = puro pass-through, non si aggancia né si disegna nulla |
| `[overlay] renderer` | `auto` | `glide` (triangoli), `lfb` (blocco del framebuffer) o `auto` = `glide` ([dettagli](#come-viene-disegnato-loverlay)) |
| `[overlay] size` | `0` | Dimensione del testo in percentuale del carattere 5×7, 100–400. `0` = automatica in base all'altezza dello schermo: 100 fino a 719 righe, 200 da 720, 300 da 1080. I multipli interi (100, 200, 300, 400) sono le dimensioni nitide |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br`: alto/basso, sinistra/destra |
| `[overlay] margin` | `2` | Pixel tra l'overlay e i due bordi dello schermo, 0–64 |
| `[overlay] color` | `white` | Colore dei valori: `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Colore dei nomi: `3dfx` (l'arancione del logo) o uno dei precedenti |
| `[overlay] background` | `1` | Riquadro nero semitrasparente dietro il testo (`lfb` scurisce un pixel su due); `0` = testo con ombra al suo posto |
| `[overlay] start_visible` | `1` | `0` = parte nascosto (usa la scorciatoia per mostrarlo) |
| `[overlay] hotkey_key` | `R` | Una lettera, una cifra, `F1`…`F12`, oppure `none` per disattivare la scorciatoia |
| `[overlay] hotkey_alt` | `1` | `1` = uno qualsiasi dei due tasti Alt, `2` = solo l'Alt sinistro (Windows 9x può non distinguerli), `0` = il tasto da solo |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | Scorciatoia della modalità A/B: tasto (come `hotkey_key`), richiedere Shift, richiedere Alt (come `hotkey_alt`). Anche il gioco riceve i tasti |
| `[overlay] fps` · `info` · `memory` | `1` | FPS; versione di Glide e scheda; memoria texture e framebuffer |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Righe opzionali; ognuna [costa tempo di disegno](#impatto-sulle-prestazioni) |

### Cartelle di output

Benchmark e screenshot vengono salvati in due cartelle, per impostazione predefinita dentro `voodoo-osd\` accanto alla DLL. Vengono create all'avvio del gioco, a meno di `enabled=0`.

Una cartella tua deve essere:

- un percorso completo su un disco locale, sotto la sua radice (`C:\3dfx\Shots`, non `C:\`);
- non un percorso di rete (`\\server\share`) né un'unità di rete mappata;
- ASCII semplice, al massimo 179 caratteri, senza `..`, senza nomi di dispositivo (`CON`, `NUL`, `COM1`…) né nomi che finiscono con un punto o uno spazio;
- fuori dalle cartelle di Windows e di sistema;
- esistente o creabile, e scrivibile.

Altrimenti si usa quella predefinita e `glideovl.log` dice perché. A parte il suo log, il proxy non scrive da nessun'altra parte. I nomi dei file li sceglie il programma, un file esistente non viene mai sovrascritto e non si scrive nulla se il disco è quasi pieno.

## Verificare un download

Ogni release include `SHA256SUMS` e un'attestazione firmata di provenienza della build prodotta da GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Le release sono immutabili: una volta pubblicate, né i loro file né il loro tag possono essere cambiati. Anche `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` lo controlla.

### Falsi positivi dell'antivirus

Una DLL proxy che viene caricata da un gioco e inoltra le chiamate a un'altra DLL è, per costruzione, la stessa tecnica usata da certi malware. Gli antivirus possono segnalarla in modo euristico. Questo progetto è open source, non fa connessioni di rete e scrive solo il suo log accanto alla DLL e i suoi file nelle [cartelle di output](#cartelle-di-output). **A causa di questa ambiguità, usa solo file che hai scaricato dalla pagina delle Release di questo repository e verificato come sopra.** Non fidarti di copie provenienti da altri siti.

## Compatibilità

| Gioco | Scheda/e | Windows | Funziona? | Note |
|------|---------|---------|--------|-------|
| Driver | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ✅ Funziona | Provato a 800×600 e 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funziona | Provato a 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funziona | Provato a 800×600 e 1024×768, 60 Hz |
| Need for Speed IV: Road Challenge / High Stakes | 2× Voodoo2 12 MB, SLI | Windows 98 | ❌ Non ancora | — |
| Quake II (renderer Glide) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funziona | Provato a 800×600 e 1024×768, 75 Hz |
| Unreal Gold (renderer Glide) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funziona | Provato a 800×600 e 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funziona | Provato a 800×600, 60 Hz |
| Turok | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ❌ Non ancora | — |

Segnala i risultati con il modulo di segnalazione *Game compatibility*.

## Compilazione

Vedi [CONTRIBUTING.md](CONTRIBUTING.md) (in inglese): Open Watcom 2.0 su Linux/WSL, `make CPU=6r all dist` (i686) o `CPU=5r` (i586; i due proxy e `voodoo-osd.exe`), `make test` per i test unitari sull'host; `tools/selftest.sh` esegue i proxy e lo strumento con Wine. Le release sono descritte in [docs/RELEASING.md](docs/RELEASING.md) (in inglese).

## Sicurezza

La DLL vive dentro il processo di un gioco, quindi è scritta in modo difensivo (stringhe limitate, configurazione validata, percorsi DLL assoluti, nessuna rete). Lo strumento di configurazione segue le proprie [regole](CLAUDE.md): tocca solo i file indicati sopra, verifica una DLL tramite la sua risorsa di versione prima di sostituirla o eliminarla, valida ogni percorso (anche quelli che rilegge dal proprio elenco), legge gli eseguibili dei giochi con i limiti controllati e non ha codice di rete. La CI esegue CodeQL, `cppcheck`, un'analisi OpenSSF Scorecard e l'analisi dei workflow; ogni GitHub Action è fissata tramite hash del commit e tenuta aggiornata da Dependabot. Per segnalare una vulnerabilità, **non aprire una issue pubblica**: vedi [SECURITY.md](SECURITY.md).

## Licenza

[MIT](LICENSE). Avvisi di terze parti: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo e Glide sono marchi dei rispettivi proprietari. Questo è un progetto indipendente e non ufficiale, non affiliato né approvato da loro; i nomi sono usati solo per indicare con quale hardware e API funziona.*
