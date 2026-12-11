<!-- translated-from: README.md sha256:08718f56025d1abff66c91a099138feac31ca93483b46662fac1d2c57d656967 -->
<p align="center"><a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a></p>

> **Traduction du [README en anglais](README.md), réalisée avec l'aide d'une IA.** En cas de différence, c'est la version anglaise qui fait foi. Les corrections sont les bienvenues : ouvrez un [signalement de correction de traduction](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml).

<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd : overlay de statistiques à l'écran pour les jeux 3dfx Glide sous Windows 9x" width="100%">
</h1>

<p align="center">
  <b>Overlay de statistiques à l'écran, benchmarks et captures d'écran pour les jeux 3dfx Glide 2.x et 3.x sous Windows 9x/ME</b><br>
  FPS · 1 % low · mémoire · version de Glide · carte et SLI — sous forme de <code>glide2x.dll</code> / <code>glide3x.dll</code> à copier telles quelles, sans toucher aux pilotes.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Dernière release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="Licence : MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Plateforme : Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="Cartes 3dfx, Glide 2.x et 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Version 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Analyse des workflows" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Politique de sécurité" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot : GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions épinglées par hash de commit" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Releases attestées et immuables" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **État : 1.0.** La dernière version se trouve sur la [page des Releases](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). Les essais sur matériel réel portent sur Windows 98 SE avec une paire de Voodoo2 12 Mo en SLI et `glide2x.dll`, avec six jeux, dont un (Driver) aussi sur une Voodoo3 3000 PCI ; deux autres jeux ne fonctionnent pas encore ; voir [Compatibilité](#compatibilité). L'outil de configuration a été utilisé sous Windows 98 SE avec ces jeux et s'ouvre sous Windows 11 ; Windows 95, ME, 2000 et XP n'ont pas été testés. `glide3x.dll` et les familles de cartes restantes n'ont été essayées qu'avec un Glide simulé ; voir [Cartes prises en charge](#cartes-prises-en-charge). Les résultats avec d'autres jeux et d'autres cartes sont les bienvenus.

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="L'overlay dans Unreal Gold : FPS, 1 % et 0,1 % low, mémoire de textures et de framebuffer, version de Glide et carte, dans le coin supérieur gauche" width="100%">
  <br>
  <i>Unreal Gold en 1024x768 sur une paire de Voodoo2 en SLI, enregistrée avec la touche de capture et <code>include_overlay=1</code>. Les lows affichent <code>--</code> pendant les 20 premières secondes.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II avec un overlay minimal dans le coin supérieur droit : FPS, version de Glide et carte" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc avec toutes les lignes de l'overlay dans le coin supérieur gauche : FPS, lows, mémoire, résolution, RAM, version de Glide et carte" width="49%">
  <br>
  <i>À gauche : Quake II (800x600), avec seulement les lignes FPS et info, dans le coin supérieur droit (<code>corner=tr</code>). À droite : Croc (800x600) avec toutes les lignes activées. Même paire de Voodoo2 en SLI, même touche de capture.</i>
</p>

## Sommaire

[Fonctionnalités](#fonctionnalités) · [Cartes](#cartes-prises-en-charge) · [Installation](#installation) · [Outil de configuration](#outil-de-configuration) · [Utilisation](#utilisation) · [Performances](#impact-sur-les-performances) · [Statistiques](#statistiques-de-session) · [Benchmarks](#enregistrement-de-benchmark) · [Captures](#captures-décran-et-gamma) · [Dessin](#comment-loverlay-est-dessiné) · [Coût](#mesurer-le-coût-de-loverlay) · [Configuration](#configuration-glideovlini) · [Vérifier un téléchargement](#vérifier-un-téléchargement) · [Compatibilité](#compatibilité) · [Compilation](#compilation) · [Sécurité](#sécurité)

## Fonctionnalités

- **Petit :** des proxys qui transmettent chaque appel Glide à la DLL d'origine et dessinent du texte en bitmap 5×7 dans un coin de l'écran juste avant chaque échange de tampons, avec les propres triangles de Glide. Pas de bibliothèque d'exécution C, pas d'instruction FPU dans le proxy, pas de textures et pas de verrouillage du framebuffer pour l'overlay. Le dessin a un [coût mesuré](#impact-sur-les-performances).
- **Outil de configuration :** `voodoo-osd.exe` installe les proxys dans le dossier d'un jeu et modifie `glideovl.ini` avec un aperçu en direct de l'overlay. Fenêtre Win32 classique, sans installateur, rien ne reste en cours d'exécution. Voir [ci-dessous](#outil-de-configuration).
- **Sûr par conception :** ne charge la DLL Glide d'origine que par son chemin absolu, n'utilise jamais le réseau, n'écrit que son journal de taille limitée à côté de la DLL et ses propres fichiers dans les [dossiers de sortie](#dossiers-de-sortie), valide chaque valeur de son INI et, s'il lui manque quoi que ce soit, retombe sur un pass-through pur.
- **Ce qu'il affiche :** FPS, 1 % et 0,1 % low, mémoire de textures et de framebuffer, version réelle de Glide, carte avec sa mémoire, état du SLI ou nombre de puces et carte utilisée. En option : frametime, résolution et RAM système.
- **Benchmarks :** une touche enregistre le temps de chaque image dans un CSV de type Fraps, avec un résumé en texte.
- **Captures d'écran :** une touche enregistre l'image en BMP ou en PNG, avec la gamma de la carte appliquée pour que la capture ne soit pas plus sombre que ce que montrait le moniteur.
- **Releases vérifiables :** archive zip déterministe, `SHA256SUMS`, attestation de provenance de la compilation de GitHub, releases GitHub immuables.

Comment ça marche :

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Cartes prises en charge

| Carte | Glide 2.x | Glide 3.x | Testée |
|-------|-----------|-----------|--------|
| Voodoo Graphics | oui | oui | Glide simulé seulement |
| Voodoo Rush | oui | pas de DLL de pilote pour vérifier | Glide simulé seulement |
| Voodoo2, seule | oui | oui | Glide simulé seulement |
| Voodoo2, SLI | oui | oui | **matériel réel** avec `glide2x.dll` ; `glide3x.dll` avec Glide simulé seulement |
| Deux Voodoo2 sans SLI | oui | oui | Glide simulé seulement |
| Banshee | oui | oui | Glide simulé seulement |
| Voodoo3 | oui | oui | **matériel réel** avec `glide2x.dll` (un jeu) ; `glide3x.dll` Glide simulé seulement |
| Voodoo4 / Voodoo5 | oui | oui | Glide simulé seulement |

Glide 1.x (`glide.dll`) n'est pas pris en charge. Les détails, les cas particuliers (32 bpp, FSAA, jeux OpenGL, Windows 2000/XP) et la matrice de tests se trouvent dans [docs/HARDWARE.md](docs/HARDWARE.md) (en anglais).

### Limitations

- **32 bpp (Voodoo4/5) :** `renderer=lfb` ne dessine rien ; il n'écrit qu'en RGB565 16 bpp. Utilisez le moteur de rendu par défaut.
- **FSAA (Voodoo4/5) :** `renderer=lfb` est désactivé lorsque `FX_GLIDE_AA_SAMPLE` est supérieur à 1. Un FSAA activé uniquement depuis le panneau de configuration du pilote **n'est pas détecté** : n'utilisez pas `lfb` dans ce cas.
- **Banshee et suivantes avec Glide 2.x :** ni la taille de la mémoire ni le nombre de puces ne sont affichés (le pilote ne donne pas les vraies valeurs).

## Prérequis

- Windows 95/98/ME (2000/XP peuvent fonctionner si le pilote 3dfx fournit Glide ; non testé)
- Une carte 3dfx avec son pilote Glide installé
- Un jeu qui utilise Glide 2.x (`glide2x.dll`) ou Glide 3.x (`glide3x.dll`)

## Installation

1. Téléchargez le zip de la release et **vérifiez-le** (voir [ci-dessous](#vérifier-un-téléchargement)).
2. Installez-le **avec l'[outil de configuration](#outil-de-configuration)** (recommandé) ou **à la main** :

   **Avec l'outil.** Décompressez le dossier entier à un endroit qui vous appartient, par exemple `C:\Software\voodoo-osd` (pas `C:\WINDOWS`), ouvrez `voodoo-osd.exe`, allez dans l'onglet *Install*, choisissez le `.exe` du jeu et appuyez sur *Install*. L'outil lit quelle DLL Glide le jeu utilise, montre ce qu'il fera de chaque fichier avant que vous appuyiez sur le bouton, et copie `glide2x.dll` et/ou `glide3x.dll` ainsi qu'un `glideovl.ini` dans le dossier du jeu.

   **À la main.** Copiez `glideovl.ini` dans le **dossier du jeu lui-même**, à côté du `.exe` du jeu (pour certains jeux, c'est un sous-dossier `System`, p. ex. Unreal Gold), avec la DLL que le jeu utilise :
   - `glide2x.dll` pour les jeux Glide 2.x (la plupart des jeux Glide) ;
   - `glide3x.dll` pour les jeux Glide 3.x.

   Si vous ne savez pas laquelle, copiez les deux : celle que le jeu ne charge pas ne fait rien.
3. Lancez le jeu. L'overlay apparaît dans le coin que vous avez choisi (en haut à gauche par défaut ; voir `corner` [plus bas](#configuration-glideovlini)). `glideovl.log` indique quelle API est active (`api: glide2x` ou `api: glide3x`).

> **Ne remplacez jamais les DLL de `C:\WINDOWS\SYSTEM`.** Ce sont l'environnement d'exécution réel du pilote, dont les proxys ont besoin. Ne placez les proxys que dans le dossier du jeu. L'outil refuse de faire autrement.

> **Un jeu qui a déjà sa propre `glide2x.dll` dans son dossier** (certains en ont une) : l'outil s'arrête et vous le dit, car ce fichier n'est pas voodoo-osd et l'outil ne remplace ni ne supprime jamais un fichier qui n'est pas le sien. Écartez d'abord à la main la DLL du jeu ; ensuite, si vous voulez que le proxy utilise celle-là plutôt que celle de `C:\WINDOWS\SYSTEM`, indiquez son chemin dans `real_dll` (ou `real_dll3`) de `glideovl.ini`.

### Désinstallation

Avec l'outil : onglet *Install*, *Uninstall* (il demande avant de supprimer `glideovl.ini` et `glideovl.log`, et ne touche jamais à vos benchmarks ni à vos captures). À la main : supprimez `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` et le dossier `voodoo-osd` du dossier du jeu (ainsi que vos propres [dossiers de sortie](#dossiers-de-sortie), si vous en avez défini). Rien d'autre n'est modifié.

## Outil de configuration

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, onglet Overlay : les options à gauche et un aperçu en direct de l'overlay à droite" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, onglet Capture : enregistrement de benchmark, captures d'écran avec un échantillon de gamma, et les dossiers" width="49%">
  <br>
  <i>Les onglets Overlay et Capture (sous Wine ; la fenêtre fait environ 600x430 pixels et a l'aspect classique de Windows).</i>
</p>

`voodoo-osd.exe` est un programme ordinaire : copiez-le à côté des DLL, ouvrez-le, changez ce que vous voulez, fermez-le. **Rien ne reste en cours d'exécution**, et les proxys ne lisent toujours que `glideovl.ini`. Il n'a besoin ni d'installateur, ni d'autres fichiers, ni du réseau ; il est écrit pour Windows 95, 98, ME, 2000 et XP (uniquement les fonctions Win32 ANSI de Windows 95 ; **testé sous Windows 98 SE, où il a servi à préparer les jeux du [tableau de compatibilité](#compatibilité), et il s'ouvre sous Windows 11 ; les autres versions ne sont pas testées**), tient dans un écran de 640x480 et tout peut se faire au clavier.

- **Profile** (en haut) : une entrée par jeu, comme dans dgVoodoo, plus le *Template* (le `glideovl.ini` à côté de l'outil, utilisé pour les nouveaux jeux). Chaque entrée montre le jeu, lesquelles de nos DLL sont installées dans son dossier, et le dossier ; la choisir charge **le `glideovl.ini` propre à ce jeu**. Un jeu rejoint la liste lorsque vous l'installez avec l'outil, ou avec *Add game...* (choisissez son `glideovl.ini`, pour les jeux installés à la main). L'outil se souvient du jeu que vous éditiez ; la liste est conservée dans `voodoo-osd.ini` à côté de l'outil, vous pouvez donc le garder dans un seul dossier (par exemple `C:\Soft\voodoo-osd`) et gérer tous vos jeux à partir de là. Seul un fichier nommé `glideovl.ini` peut être modifié.
- **Overlay :** activé, visible au démarrage, moteur de rendu, taille, coin, marge, couleurs, fond, les touches d'affichage/masquage et A/B, et les lignes à afficher, avec un **aperçu en direct** dessiné par le même code que celui qui dessine l'overlay dans le jeu, avec des chiffres d'exemple réalistes, en 640x480, 800x600, 1024x768...
- **Capture :** enregistrement de benchmark (touche, tampon, fichiers conservés), statistiques ignorées au début, captures d'écran (touche, format, gamma automatique ou fixe avec un curseur et une bande montrant le framebuffer avant et après la gamma) et les dossiers où vont les benchmarks et les captures. Un dossier est vérifié avec les règles du proxy lui-même (disque local ; ni réseau, ni CD-ROM, ni `..`, ni noms de périphériques, ni dossiers Windows).
- **Install :** le `.exe` du jeu indique quelle DLL il utilise ; un tableau montre ce qu'*Install* fera de chaque fichier avant que vous appuyiez dessus (copier, remplacer une ancienne DLL voodoo-osd, conserver, ou bloqué) ; *Uninstall* ; les jeux dans lesquels il a installé ; les cartes 3dfx trouvées dans le système ; les réglages avancés (`log`, `real_dll`, `real_dll3`) et des boutons pour ouvrir `glideovl.log` et les dossiers de sortie.
- **About :** version, licence, mentions légales et adresse de ce projet.

**Benchmarks et captures d'écran, un dossier par jeu.** Quand l'outil installe un jeu, il écrit les chemins complets `benchmarks_dir` et `screenshots_dir` dans le `glideovl.ini` de ce jeu : `Benchmarks\<game>` et `Screenshots\<game>` dans le dossier de l'outil lui-même (`<game>` est le nom du dossier du jeu ; pour un dossier nommé `System`, `Bin`..., celui du dessus est ajouté aussi, p. ex. `Unreal_Gold_System`, pour que deux jeux ne partagent pas un dossier). Tout ce que vous enregistrez se retrouve au même endroit, classé par jeu, au lieu de nombreux dossiers `voodoo-osd`. Si vous déplacez l'outil, modifiez les chemins dans l'onglet *Capture*. Sans l'outil, les fichiers vont dans `voodoo-osd\` à l'intérieur du dossier du jeu, comme avant.

**Ce qu'il touche, et ce qu'il ne fait jamais.** Il écrit le `glideovl.ini` que vous avez choisi (uniquement les clés que vous avez modifiées, avec `WritePrivateProfileStringA`, de sorte que vos commentaires et les clés inconnues restent ; il fait un `glideovl.ini.bak` avant la première écriture et vérifie que le fichier se relit tel qu'il l'a réglé), son propre `voodoo-osd.ini` (la liste des jeux) et, quand vous appuyez sur *Install*, les DLL et un nouveau `glideovl.ini` dans le dossier du jeu. Une DLL n'est « la nôtre » que si sa ressource de version le dit ; il n'écrase ni ne supprime jamais un autre fichier, ne touche jamais à `C:\WINDOWS` ni à son dossier `SYSTEM` et n'écrase jamais un `glideovl.ini` existant. Si un fichier qui n'est pas le nôtre se trouve sur son chemin, il s'arrête et rien du tout n'est modifié. Les règles se trouvent dans [CLAUDE.md](CLAUDE.md) et [SECURITY.md](SECURITY.md) ; son fonctionnement, dans [docs/TOOL.md](docs/TOOL.md) (en anglais).

## Utilisation

| Touche | Action |
|--------|--------|
| **Alt + R** | Afficher / masquer l'overlay (n'importe quelle touche Alt ; configurable) |
| **Alt + F11** | Démarrer / arrêter un [enregistrement de benchmark](#enregistrement-de-benchmark) |
| **Alt + F1** | Enregistrer une [capture d'écran](#captures-décran-et-gamma) |
| **Shift + 1** | Mode A/B : bascule entre *overlay dessiné* et *mesure seule* ([coût](#mesurer-le-coût-de-loverlay)) |

Les jeux reçoivent aussi ces touches. Un overlay masqué ne dessine rien, hormis les courts indicateurs `REC` et `SHOT SAVED`.

Ce qui est à l'écran par défaut, avec les noms en orange et les valeurs en blanc :

```
FPS      78.0               images par seconde, mis à jour toutes les demi-secondes
1% LOW   60.8               le 1 % d'images les plus lentes, depuis le début de la session
0.1%     44.2               le 0,1 % les plus lentes
MEM 1.2/4 0.5/4MB FB 3.0/4MB   mémoire de textures utilisée / totale de chaque TMU, framebuffer utilisé / total (par carte)
GLIDE 2.56.0.2105           version de la DLL Glide d'origine
2X VOODOO2 12MB SLI         carte, mémoire d'UNE carte, SLI oui/non (« 2X » = deux cartes en SLI)
```

Lignes facultatives : `FRAME 11.06 MS` (frametime moyen), la résolution (`1024X768 60HZ`) et la `RAM` du système. Les moyennes et les extrêmes ne sont pas dessinés : ils sont dans le journal et dans les résumés de benchmark.

Remarques :

- **SLI :** les textures sont dupliquées sur les deux cartes, le total de textures est donc celui d'une carte (8 Mo sur une Voodoo2 de 12 Mo). Le framebuffer est réparti entre les cartes, chacune en détient donc la moitié.
- **Texture « utilisée »** est la mémoire dans laquelle le jeu a écrit depuis l'ouverture de la fenêtre, en suivant chaque téléchargement et sa plage d'adresses, par TMU. Glide n'a aucun appel pour libérer la mémoire de textures, le chiffre ne baisse donc pas quand un jeu la réutilise. Les textures chargées par les fonctions utilitaires `gu` de Glide ne sont pas vues. Les palettes et les tables NCC (`grTexDownloadTable`) ne prennent pas de mémoire de textures. Sur les cartes à mémoire unifiée, seul le total utilisé est affiché. **Le framebuffer utilisé est exact** (tampons × largeur × hauteur × 2 octets).
- Le modèle du processeur et sa vitesse approximative vont dans `glideovl.log` et dans les résumés de benchmark.
- Les temps viennent de `QueryPerformanceCounter`, en microsecondes. Sans lui, les frametimes retombent sur des moyennes comptées en millisecondes, et les lows, le mode A/B et l'enregistrement de benchmark ne sont pas disponibles.
- `1% LOW` et `0.1%` affichent `--` pendant les `skip_seconds` (20) premières secondes de la [session](#statistiques-de-session).
- Les statistiques de session sont écrites dans `glideovl.log` à la fermeture du jeu ([détails](#statistiques-de-session)).

Si quelque chose semble anormal, ouvrez `glideovl.log` (à côté de la DLL). Un démarrage sain ressemble à ceci :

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

Une exportation « missing » est une exportation que le pilote de votre carte n'a pas et qu'une autre famille possède. Le proxy fournit un stub qui renvoie 0 et le journal la nomme ; c'est normal.

## Impact sur les performances

**Dessiner l'overlay n'est pas gratuit, et le coût augmente avec la quantité de texte.** Compter et chronométrer les images ne coûte presque rien ; le prix, c'est le dessin des caractères, à chaque image.

**Avec l'affichage par défaut, comptez environ 0,6 à 0,7 ms par image (3 à 4 %)** sur un système comme celui ci-dessous :

| Jeu | Overlay à l'écran | Frametime, comparé à l'absence de dessin |
|---|---|---|
| Unreal Gold, 1024x768 | par défaut, 6 lignes (environ 800 triangles) | +0,63 ms (+4,0 %) |
| Driver, 800x600 | par défaut, 6 lignes | +0,70 ms (+3,3 %) |
| Unreal Gold, 1024x768 | 3 lignes (ancienne disposition, environ 440 triangles) | environ +0,3 ms (+2 %) |
| Unreal Gold, 1024x768 | 9 lignes (ancienne disposition, environ 1500 triangles) | environ +1,4 ms (+10 %) |
| n'importe lequel | rien (mesure seule, ou masqué avec Alt + R) | référence |

Ce sont des estimations : au sein d'une même session, des passages de jeu diffèrent entre eux de plus que le coût mesuré. Désactivez des lignes dans `glideovl.ini` pour rendre l'overlay moins coûteux, ou masquez-le avec **Alt + R** pour mesurer un jeu sans aucun coût de dessin (l'enregistrement et les statistiques continuent de fonctionner, et seul l'indicateur `REC` est dessiné pendant l'enregistrement).

Le coût dépend aussi de la scène : dans les scènes lourdes, le temps passé à dessiner l'overlay a été vu montant à plusieurs millisecondes, probablement parce que la carte est en retard. Vérifiez votre propre jeu avec le mode A/B.

Système de test (une machine, deux jeux : prenez les chiffres comme une indication, pas comme une garantie) :

| | |
|---|---|
| Carte mère | Gigabyte GA-8IPE1000-G (rév. 4.x), BIOS F5 |
| Processeur | Intel Pentium 4 3.0E (Prescott) |
| Mémoire | 2 x 512 Mo Kingston DDR400, double canal |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 Mo PCI en SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 Mo AGP 8x |
| Son | Sound Blaster Live! CT4830 |
| Système | Windows 98 SE (4.10.2222 A) |
| Jeux | Unreal Gold et Driver, vsync désactivée, versions de développement postérieures à la 0.2.0 |

Les essais ont été joués à la main, non rejoués depuis une démo, les écarts sont donc approximatifs. Un processeur plus lent devrait payer plus de millisecondes ; cela n'a pas été mesuré. Pour mesurer votre propre système, utilisez le [mode A/B](#mesurer-le-coût-de-loverlay).

## Statistiques de session

Mesurées à partir de `[stats] skip_seconds` (20 par défaut) après la première image, pour écarter logos et intros. `glideovl.log` reçoit, à chaque fermeture d'une fenêtre (le dernier bloc est la session entière) :

- FPS et frametime moyens, pire image ;
- **1 % low** et **0,1 % low** : les FPS moyens du 1 % (0,1 %) d'images les plus lentes. D'autres outils peuvent les définir comme des percentiles, comparez donc ce qui est comparable ;
- **meilleure** et **pire seconde** : FPS sur des périodes consécutives d'une seconde.

Les images d'une seconde ou plus (chargements de niveau, Alt+Tab) sont écartées. Les frametimes sont conservés dans un histogramme de taille fixe (pas de 0,02 ms en dessous de 20 ms, de 0,1 ms en dessous de 100 ms, de 2 ms au-dessus), ce qui borne la précision des lows. Une session plus courte que `skip_seconds` n'écrit aucune statistique. Les menus et les écrans de chargement comptent comme le reste : pour mesurer un passage précis d'un jeu, l'outil adapté est un [enregistrement de benchmark](#enregistrement-de-benchmark).

`[stats] show` (activé par défaut) place `1% LOW` et `0.1%` sur l'overlay.

## Enregistrement de benchmark

Appuyez sur **Alt + F11** : `REC IN 2` décompte (pour que l'appui sur la touche ne soit pas mesuré), puis `REC 0:12` affiche le temps écoulé. Appuyez à nouveau pour arrêter ; fermer le jeu arrête aussi. Un appui pendant le décompte l'annule. L'indicateur s'affiche même avec l'overlay masqué.

Deux fichiers apparaissent dans le [dossier des benchmarks](#dossiers-de-sortie), puis `BENCH SAVED` (ou `BENCH NOT SAVED` ; `glideovl.log` dit pourquoi) :

- `<game>_<date>_<time>_frametimes.csv`, au format de Fraps : `Frame, Time (ms)`, avec le temps cumulé depuis le début ;
- `<game>_<date>_<time>_summary.txt` : jeu, Glide, carte, résolution, processeur, version de Windows, durée, images, moyennes, 1 % et 0,1 % low, meilleure et pire seconde.

Les frametimes sont conservés en mémoire pendant l'enregistrement et écrits à la fin, afin que le disque ne perturbe pas la mesure ; le jeu se fige brièvement pendant l'écriture. Les images d'une seconde ou plus (chargements) restent dans le CSV mais sont écartées des moyennes et des lows.

**Analyser le CSV :** le temps de chaque image est la différence entre des lignes consécutives. Dans un tableur, ajoutez une colonne `=B3-B2`, puis tracez-la ou faites-en la moyenne. Les programmes qui lisent les fichiers de frametimes de Fraps, comme FRAFS Bench Viewer, devraient l'ouvrir tel quel (pas encore vérifié).

## Captures d'écran et gamma

**Alt + F1** enregistre l'image suivante dans le [dossier des captures](#dossiers-de-sortie) sous le nom `<game>_<date>_<time>.bmp` (ou `.png`), puis `SHOT SAVED` apparaît. Ce message ne figure jamais dans l'image, et par défaut l'overlay non plus (`include_overlay=1` le conserve). La touche Impr. écran n'est pas utilisée : Windows 9x ne la signale pas de façon fiable. Le jeu reçoit aussi la touche : si elle entre en conflit avec l'une des vôtres, choisissez-en une autre avec `[screenshot] key`.

Le jeu ne se fige que pendant la lecture du framebuffer en mémoire ; la conversion et l'écriture se font dans un second thread. Une image à la fois : un appui sur la touche pendant l'écriture de la précédente est ignoré.

**Pourquoi la gamma compte.** Une carte 3dfx garde les couleurs dans le framebuffer sans correction gamma et l'applique en route vers le moniteur ; une copie brute paraît donc plus sombre que ce que vous avez vu. La capture reçoit la même correction :

| `[screenshot] gamma` | Appliquée |
|---|---|
| `auto` (par défaut) | Ce que le jeu a réglé en dernier (`grGammaCorrectionValue` ; Glide 3 : `guGammaCorrectionRGB` ou une table chargée). Sinon, le réglage du pilote (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, depuis l'environnement ou le registre). Sinon, 1,3 |
| `1.0` | Rien : le framebuffer tel quel |
| `1.0` à `3.0` | Cette valeur |

Sur Voodoo2, le pilote met à l'échelle la valeur du jeu par votre réglage divisé par 1,3, et sur Voodoo Graphics votre réglage la remplace ; `auto` fait de même. `glideovl.log` indique quelle valeur chaque capture a reçue. Une gamma ou une luminosité réglée en dehors de Glide (moniteur, bureau) ne figure pas dans la capture.

Limites : en couleurs 16 bits, les canaux de 5 et 6 bits sont étendus à 8 bits ; le filtrage supplémentaire que la Voodoo applique à sa sortie vidéo n'est pas reproduit. Le 32 bpp (Voodoo4/5) est lu avec un verrouillage du framebuffer. Des captures ont été faites sur matériel réel avec une paire de Voodoo2 en SLI en couleurs 16 bits (Unreal Gold et Driver), où la lecture du framebuffer provoque une courte pause perceptible. Voodoo4/5, le 32 bpp et l'antialiasing (FSAA) n'ont pas été testés sur de vraies cartes. Un jeu fermé pendant l'écriture d'une capture sans arrêter Glide proprement peut la laisser incomplète.

## Comment l'overlay est dessiné

Jusqu'à la v0.1.0, le texte était écrit directement dans le back buffer avec `grLfbLock`. Un verrouillage attend que la carte ait fini sa file, **à chaque image**, si bien que l'overlay perturbait la cadence même qu'il mesurait ; le LFB pose aussi problème avec le 32 bpp et le FSAA sur les cartes VSA-100 (Voodoo4/5).

Désormais, le moteur de rendu par défaut (`renderer=glide`) dessine le texte sous forme de triangles sans texture à couleur itérée :

- Aucune mémoire de textures n'est utilisée et rien n'est envoyé : les textures du jeu ne sont pas touchées.
- Tout l'état de Glide est sauvegardé avec `grGlideGetState` et restauré avec `grGlideSetState` autour du dessin. L'overlay fixe aussi sa propre origine de coordonnées, de sorte qu'il se place dans le même coin quelle que soit l'origine choisie par le jeu avec `grSstOrigin`.
- Les pixels voisins de la police sont fusionnés en rectangles, construits seulement quand le texte change (deux fois par seconde). Au plus 1536 rectangles de texte par image, donc **jamais plus de 6144 triangles** : sans fond, chaque rectangle est dessiné deux fois (ombre et texte), avec fond une fois, plus deux triangles pour la boîte. Aucune mémoire n'est allouée.
- Glide veut les coordonnées des sommets en `float` ; le proxy les construit avec du code entier, il ne touche donc jamais au mot de contrôle ni à la pile de la FPU.

`renderer=lfb` conserve l'ancienne méthode. Comparez-les avec le [mode A/B](#mesurer-le-coût-de-loverlay) ci-dessous. Si la `glide2x.dll` d'origine n'a pas ce dont le moteur Glide a besoin, celui du LFB est utilisé et `glideovl.log` le dit ; si aucun des deux ne peut fonctionner, le proxy se contente de transmettre.

## Mesurer le coût de l'overlay

**Shift + 1** bascule entre *overlay dessiné* et *mesure seule* : les images sont toujours comptées et chronométrées, mais rien n'est dessiné (il n'y a pas d'indicateur à l'écran, car en dessiner un coûterait ce que l'on mesure). Une fois que vous l'avez utilisé, `glideovl.log` reçoit une ligne par période et, à la fermeture du jeu, la comparaison. Un exemple du format (chiffres illustratifs) :

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

Le pourcentage est le frametime supplémentaire rapporté à *mesure seule*.

Pour des chiffres fiables :

- **Désactivez la vsync** (pour Glide : `SET FX_GLIDE_SWAPINTERVAL=0` dans `C:\AUTOEXEC.BAT`, puis redémarrez ; ainsi que l'option du jeu lui-même). Avec la vsync, le frametime évolue par paliers de rafraîchissement, le coût paraît donc nul ou égal à un palier entier. Le journal ajoute une note quand le jeu lui-même demande d'attendre.
- Utilisez quelque chose de **reproductible** (un timedemo ou un replay). Lancez la même démo une fois avec dessin et une fois en mode mesure seule, en appuyant sur Shift + 1 entre les passages, pas au milieu de l'un d'eux.
- Le journal chronomètre aussi ce qui se passe entre les passages (menus, console), et ces images sont bien moins ou bien plus coûteuses que celles de la démo. Si le jeu indique ses propres FPS de timedemo, **comparez ces deux chiffres** ; sinon, changez de mode juste avant et juste après le passage que vous répétez et comparez les lignes `ab segment`.
- Les interruptions d'une seconde ou plus (chargements de niveau, Alt+Tab) sont écartées.
- Il mesure le coût du **dessin**. Le proxy continue de compter et de transmettre dans les deux modes ; pour comparer à l'absence totale de proxy, retirez la DLL et utilisez le chiffre de timedemo du jeu lui-même.
- La comparaison porte sur une fenêtre Glide : un jeu qui la rouvre (changement de résolution) en commence une nouvelle. Masquer l'overlay avec Alt + R compte aussi comme *non dessiné*.

## Configuration (`glideovl.ini`)

Toutes les clés sont facultatives. Le fichier est lu une fois, au démarrage du jeu. L'[outil de configuration](#outil-de-configuration) le modifie pour vous ; voici la liste complète.

| Section / clé | Défaut | Signification |
|---------------|--------|---------------|
| `[general] log` | `1` | Écrit `glideovl.log` (jamais plus de 32 Kio) |
| `[general] real_dll` | *(dossier système)* | Chemin absolu de la `glide2x.dll` d'origine. Validé : `X:\…\*.dll`, sans `..` |
| `[general] real_dll3` | *(dossier système)* | Idem pour la `glide3x.dll` d'origine |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Où les benchmarks sont enregistrés ([règles](#dossiers-de-sortie)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Où les captures d'écran sont enregistrées |
| `[stats] skip_seconds` | `20` | Secondes ignorées au début par les [statistiques de session](#statistiques-de-session), 0–600 |
| `[stats] show` | `1` | Lignes `1% LOW` et `0.1%` de l'overlay |
| `[benchmark] key` · `alt` | `F11` · `1` | Raccourci de l'[enregistrement](#enregistrement-de-benchmark), comme `hotkey_key` et `hotkey_alt` ; `none` le désactive |
| `[benchmark] max_frames` | `100000` | Taille du tampon d'enregistrement, 1000–500000 |
| `[benchmark] max_files` | `100` | Enregistrements conservés dans le dossier avant que les nouveaux soient refusés, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | Raccourci de la [capture d'écran](#captures-décran-et-gamma) ; `none` le désactive |
| `[screenshot] format` | `bmp` | `bmp` ou `png` |
| `[screenshot] gamma` | `auto` | `auto` ou `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = garde l'overlay dans la capture |
| `[overlay] enabled` | `1` | `0` = pass-through pur, rien n'est accroché ni dessiné |
| `[overlay] renderer` | `auto` | `glide` (triangles), `lfb` (verrouillage du framebuffer) ou `auto` = `glide` ([détails](#comment-loverlay-est-dessiné)) |
| `[overlay] size` | `0` | Taille du texte en pourcentage de la police 5×7, 100–400. `0` = automatique selon la hauteur de l'écran : 100 jusqu'à 719 lignes, 200 à partir de 720, 300 à partir de 1080. Les multiples entiers (100, 200, 300, 400) sont les tailles nettes |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br` : haut/bas, gauche/droite |
| `[overlay] margin` | `2` | Pixels entre l'overlay et les deux bords de l'écran, 0–64 |
| `[overlay] color` | `white` | Couleur des valeurs : `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Couleur des noms : `3dfx` (l'orange du logo) ou l'une des précédentes |
| `[overlay] background` | `1` | Boîte noire semi-transparente derrière le texte (`lfb` assombrit un pixel sur deux) ; `0` = texte avec ombre à la place |
| `[overlay] start_visible` | `1` | `0` = démarre masqué (utilisez le raccourci pour l'afficher) |
| `[overlay] hotkey_key` | `R` | Une lettre, un chiffre, `F1`…`F12`, ou `none` pour désactiver le raccourci |
| `[overlay] hotkey_alt` | `1` | `1` = l'une ou l'autre touche Alt, `2` = Alt gauche seulement (Windows 9x peut ne pas les distinguer), `0` = la touche seule |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | Raccourci du mode A/B : touche (comme `hotkey_key`), exiger Shift, exiger Alt (comme `hotkey_alt`). Le jeu reçoit aussi les touches |
| `[overlay] fps` · `info` · `memory` | `1` | FPS ; version de Glide et carte ; mémoire de textures et de framebuffer |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Lignes facultatives ; chacune [coûte du temps de dessin](#impact-sur-les-performances) |

### Dossiers de sortie

Les benchmarks et les captures d'écran sont enregistrés dans deux dossiers, par défaut dans `voodoo-osd\` à côté de la DLL. Ils sont créés au démarrage du jeu, sauf avec `enabled=0`.

Un dossier de votre choix doit être :

- un chemin complet sur un disque local, sous sa racine (`C:\3dfx\Shots`, pas `C:\`) ;
- pas un chemin réseau (`\\server\share`) ni un lecteur réseau mappé ;
- de l'ASCII simple, d'au plus 179 caractères, sans `..`, sans noms de périphériques (`CON`, `NUL`, `COM1`…) ni noms se terminant par un point ou une espace ;
- en dehors des dossiers Windows et système ;
- existant ou pouvant être créé, et accessible en écriture.

Sinon, le dossier par défaut est utilisé et `glideovl.log` dit pourquoi. En dehors de son journal, le proxy n'écrit nulle part ailleurs. Les noms de fichiers sont choisis par le programme, un fichier existant n'est jamais écrasé, et rien n'est écrit si le disque est presque plein.

## Vérifier un téléchargement

Chaque release comprend `SHA256SUMS` et une attestation signée de provenance de la compilation, produite par GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Les releases sont immuables : une fois publiées, ni leurs fichiers ni leur tag ne peuvent être modifiés. `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` le vérifie aussi.

### Faux positifs de l'antivirus

Une DLL proxy qui est chargée par un jeu et transmet les appels à une autre DLL est, par conception, la même technique que celle utilisée par certains logiciels malveillants. Les antivirus peuvent la signaler de façon heuristique. Ce projet est open source, n'établit aucune connexion réseau et n'écrit que son journal à côté de la DLL et ses fichiers dans les [dossiers de sortie](#dossiers-de-sortie). **À cause de cette ambiguïté, n'utilisez que des fichiers téléchargés depuis la page des Releases de ce dépôt et vérifiés comme ci-dessus.** Ne faites pas confiance à des copies provenant d'autres sites.

## Compatibilité

| Jeu | Carte(s) | Windows | Ça marche ? | Remarques |
|-----|----------|---------|-------------|-----------|
| Driver | 2× Voodoo2 12 Mo, SLI ; Voodoo3 3000 PCI | Windows 98 | ✅ Fonctionne | Testé en 800×600 et 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 Mo, SLI | Windows 98 | ✅ Fonctionne | Testé en 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 Mo, SLI | Windows 98 | ✅ Fonctionne | Testé en 800×600 et 1024×768, 60 Hz |
| Need for Speed IV: Road Challenge / High Stakes | 2× Voodoo2 12 Mo, SLI | Windows 98 | ❌ Pas encore | — |
| Quake II (moteur Glide) | 2× Voodoo2 12 Mo, SLI | Windows 98 | ✅ Fonctionne | Testé en 800×600 et 1024×768, 75 Hz |
| Unreal Gold (moteur Glide) | 2× Voodoo2 12 Mo, SLI | Windows 98 | ✅ Fonctionne | Testé en 800×600 et 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 Mo, SLI | Windows 98 | ✅ Fonctionne | Testé en 800×600, 60 Hz |
| Turok | 2× Voodoo2 12 Mo, SLI ; Voodoo3 3000 PCI | Windows 98 | ❌ Pas encore | — |

Signalez vos résultats avec le formulaire de ticket *Game compatibility*.

## Compilation

Voir [CONTRIBUTING.md](CONTRIBUTING.md) (en anglais) : Open Watcom 2.0 sous Linux/WSL, `make CPU=6r all dist` (i686) ou `CPU=5r` (i586 ; les deux proxys et `voodoo-osd.exe`), `make test` pour les tests unitaires côté hôte ; `tools/selftest.sh` exécute les proxys et l'outil sous Wine. Les releases sont décrites dans [docs/RELEASING.md](docs/RELEASING.md) (en anglais).

## Sécurité

La DLL vit dans le processus d'un jeu ; elle est donc écrite de façon défensive (chaînes bornées, configuration validée, chemins de DLL absolus, aucun réseau). L'outil de configuration suit ses propres [règles](CLAUDE.md) : il ne touche qu'aux fichiers cités plus haut, vérifie une DLL par sa ressource de version avant de la remplacer ou de la supprimer, valide chaque chemin (y compris ceux qu'il relit dans sa propre liste), lit les exécutables des jeux avec des bornes vérifiées et n'a aucun code réseau. La CI exécute CodeQL, `cppcheck`, une analyse OpenSSF Scorecard et l'analyse des workflows ; chaque GitHub Action est épinglée par hash de commit et tenue à jour par Dependabot. Pour signaler une vulnérabilité, **n'ouvrez pas de ticket public** : voir [SECURITY.md](SECURITY.md).

## Licence

[MIT](LICENSE). Mentions des tiers : [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo et Glide sont des marques de leurs détenteurs respectifs. Ceci est un projet indépendant et non officiel, sans lien avec eux ni approuvé par eux ; les noms servent uniquement à indiquer avec quel matériel et quelle API il fonctionne.*
