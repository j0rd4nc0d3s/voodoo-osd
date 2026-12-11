<!-- translated-from: README.md sha256:08718f56025d1abff66c91a099138feac31ca93483b46662fac1d2c57d656967 -->
<p align="center"><a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a></p>

> **Traducción del [README en inglés](README.md), hecha con ayuda de IA.** Si hay diferencias, manda el inglés. Se agradecen las correcciones: abre un [aviso de corrección de traducción](https://github.com/j0rd4nc0d3s/voodoo-osd/issues/new?template=translation_fix.yml).

<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd: overlay de estadísticas en pantalla para juegos 3dfx Glide en Windows 9x" width="100%">
</h1>

<p align="center">
  <b>Overlay de estadísticas en pantalla, benchmarks y capturas para juegos 3dfx Glide 2.x y 3.x en Windows 9x/ME</b><br>
  FPS · 1 % low · memoria · versión de Glide · tarjeta y SLI — como <code>glide2x.dll</code> / <code>glide3x.dll</code> de sustitución directa, sin cambiar los drivers.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Última release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="Licencia: MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Plataforma: Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="Tarjetas 3dfx, Glide 2.x y 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Versión 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Análisis de workflows" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Política de seguridad" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot: GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions fijadas por hash de commit" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Releases con atestación de procedencia e inmutables" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **Estado: 1.0.** La última versión está en la [página de Releases](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). Las pruebas en hardware real cubren Windows 98 SE con una pareja de Voodoo2 de 12 MB en SLI y `glide2x.dll`, con seis juegos, y uno de ellos (Driver) también en una Voodoo3 3000 PCI; otros dos juegos todavía no funcionan; consulta [Compatibilidad](#compatibilidad). La herramienta de configuración se ha usado en Windows 98 SE con esos juegos y abre en Windows 11; Windows 95, ME, 2000 y XP no están probados. `glide3x.dll` y el resto de familias de tarjetas solo se han probado con un Glide simulado; consulta [Tarjetas compatibles](#tarjetas-compatibles). Los resultados con otros juegos y tarjetas son bienvenidos.

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="El overlay en Unreal Gold: FPS, 1 % y 0,1 % low, memoria de texturas y de framebuffer, versión de Glide y tarjeta, en la esquina superior izquierda" width="100%">
  <br>
  <i>Unreal Gold a 1024x768 con una pareja de Voodoo2 en SLI, guardada con la tecla de captura y <code>include_overlay=1</code>. Los lows muestran <code>--</code> durante los primeros 20 segundos.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II con un overlay mínimo en la esquina superior derecha: FPS, versión de Glide y tarjeta" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc con todas las líneas del overlay en la esquina superior izquierda: FPS, lows, memoria, resolución, RAM, versión de Glide y tarjeta" width="49%">
  <br>
  <i>Izquierda: Quake II (800x600), solo con las líneas de FPS e información, en la esquina superior derecha (<code>corner=tr</code>). Derecha: Croc (800x600) con todas las líneas activadas. Misma pareja de Voodoo2 en SLI, misma tecla de captura.</i>
</p>

## Contenido

[Características](#características) · [Tarjetas](#tarjetas-compatibles) · [Instalación](#instalación) · [Herramienta de configuración](#herramienta-de-configuración) · [Uso](#uso) · [Rendimiento](#impacto-en-el-rendimiento) · [Estadísticas](#estadísticas-de-la-sesión) · [Benchmarks](#grabación-de-benchmarks) · [Capturas](#capturas-y-gamma) · [Dibujado](#cómo-se-dibuja-el-overlay) · [Coste](#medir-el-coste-del-overlay) · [Configuración](#configuración-glideovlini) · [Verificar una descarga](#verificar-una-descarga) · [Compatibilidad](#compatibilidad) · [Compilación](#compilación) · [Seguridad](#seguridad)

## Características

- **Pequeño:** proxies que reenvían cada llamada de Glide a la DLL real y dibujan texto de mapa de bits de 5×7 en una esquina de la pantalla justo antes de cada intercambio de buffers, con los propios triángulos de Glide. Sin runtime de C, sin instrucciones FPU en el proxy, sin texturas y sin bloquear el framebuffer para el overlay. Dibujar tiene un [coste medido](#impacto-en-el-rendimiento).
- **Herramienta de configuración:** `voodoo-osd.exe` instala los proxies en la carpeta de un juego y edita `glideovl.ini` con una vista previa en vivo del overlay. Ventana Win32 clásica, sin instalador, nada se queda en ejecución. Consulta [más abajo](#herramienta-de-configuración).
- **Segura por diseño:** carga la DLL real de Glide solo por ruta absoluta, nunca toca la red, solo escribe su log de tamaño limitado junto a la DLL y sus propios ficheros en las [carpetas de salida](#carpetas-de-salida), valida cada valor de su INI y, si le falta algo que necesita, vuelve a un pass-through puro.
- **Qué muestra:** FPS, 1 % y 0,1 % low, memoria de texturas y de framebuffer, versión real de Glide, tarjeta con su memoria, estado de SLI o número de chips y la placa en uso. Opcionalmente, tiempo de frame, resolución y RAM del sistema.
- **Benchmarks:** una tecla graba el tiempo de cada frame en un CSV al estilo de Fraps, con un resumen en texto.
- **Capturas:** una tecla guarda el frame como BMP o PNG, con la gamma de la tarjeta aplicada para que la imagen no salga más oscura que lo que mostraba el monitor.
- **Releases verificables:** empaquetado zip determinista, `SHA256SUMS`, atestación de procedencia de la compilación de GitHub y releases inmutables de GitHub.

Cómo funciona:

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Tarjetas compatibles

| Tarjeta | Glide 2.x | Glide 3.x | Probada |
|---------|-----------|-----------|---------|
| Voodoo Graphics | sí | sí | solo con Glide simulado |
| Voodoo Rush | sí | no hay DLL de driver con la que comprobarlo | solo con Glide simulado |
| Voodoo2, una | sí | sí | solo con Glide simulado |
| Voodoo2, SLI | sí | sí | **hardware real** con `glide2x.dll`; `glide3x.dll` solo con Glide simulado |
| Dos Voodoo2 sin SLI | sí | sí | solo con Glide simulado |
| Banshee | sí | sí | solo con Glide simulado |
| Voodoo3 | sí | sí | **hardware real** con `glide2x.dll` (un juego); `glide3x.dll` solo con Glide simulado |
| Voodoo4 / Voodoo5 | sí | sí | solo con Glide simulado |

Glide 1.x (`glide.dll`) no es compatible. Los detalles, los casos especiales (32 bpp, FSAA, juegos OpenGL, Windows 2000/XP) y la matriz de pruebas están en [docs/HARDWARE.md](docs/HARDWARE.md) (en inglés).

### Limitaciones

- **32 bpp (Voodoo4/5):** `renderer=lfb` no dibuja nada; solo escribe RGB565 de 16 bpp. Usa el renderer por defecto.
- **FSAA (Voodoo4/5):** `renderer=lfb` se desactiva cuando `FX_GLIDE_AA_SAMPLE` es mayor que 1. El FSAA activado solo desde el panel de control del driver **no se detecta**: no uses `lfb` con él.
- **Banshee y posteriores con Glide 2.x:** no se muestra el tamaño de memoria ni el número de chips (el driver no informa de los reales).

## Requisitos

- Windows 95/98/ME (2000/XP pueden funcionar si el driver de 3dfx incluye Glide; no probado)
- Una tarjeta 3dfx con su driver de Glide instalado
- Un juego que use Glide 2.x (`glide2x.dll`) o Glide 3.x (`glide3x.dll`)

## Instalación

1. Descarga el zip de la release y **verifícalo** (consulta [más abajo](#verificar-una-descarga)).
2. Instálalo **con la [herramienta de configuración](#herramienta-de-configuración)** (recomendado) o **a mano**:

   **Con la herramienta.** Descomprime la carpeta entera en un sitio tuyo, por ejemplo `C:\Software\voodoo-osd` (no en `C:\WINDOWS`), abre `voodoo-osd.exe`, ve a la pestaña *Install*, elige el `.exe` del juego y pulsa *Install*. La herramienta lee qué DLL de Glide usa el juego, muestra lo que hará con cada fichero antes de que pulses el botón y copia `glide2x.dll` y/o `glide3x.dll` y un `glideovl.ini` a la carpeta del juego.

   **A mano.** Copia `glideovl.ini` en la **carpeta propia del juego**, junto al `.exe` del juego (en algunos juegos es una subcarpeta `System`, p. ej. Unreal Gold), más la DLL que use el juego:
   - `glide2x.dll` para los juegos con Glide 2.x (la mayoría de los juegos Glide);
   - `glide3x.dll` para los juegos con Glide 3.x.

   Si no sabes cuál, copia las dos: la que el juego no cargue no hace nada.
3. Inicia el juego. El overlay aparece en la esquina que hayas elegido (arriba a la izquierda por defecto; consulta `corner` [más abajo](#configuración-glideovlini)). `glideovl.log` indica qué API está activa (`api: glide2x` o `api: glide3x`).

> **No sustituyas nunca las DLL de `C:\WINDOWS\SYSTEM`.** Son el runtime real del driver y los proxies lo necesitan. Coloca los proxies solo en la carpeta del juego. La herramienta se niega a hacer otra cosa.

> **Un juego que ya trae su propia `glide2x.dll` en su carpeta** (algunos la traen): la herramienta se detiene y te lo dice, porque ese fichero no es voodoo-osd y nunca sustituye ni borra un fichero que no sea suyo. Aparta a mano la DLL del juego; después, si quieres que el proxy use esa en lugar de la de `C:\WINDOWS\SYSTEM`, indica su ruta en `real_dll` (o `real_dll3`) de `glideovl.ini`.

### Desinstalación

Con la herramienta: pestaña *Install*, *Uninstall* (pregunta antes de borrar `glideovl.ini` y `glideovl.log`, y nunca toca tus benchmarks ni tus capturas). A mano: borra `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` y la carpeta `voodoo-osd` de la carpeta del juego (y tus propias [carpetas de salida](#carpetas-de-salida), si has definido alguna). No se modifica nada más.

## Herramienta de configuración

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, pestaña Overlay: las opciones a la izquierda y una vista previa en vivo del overlay a la derecha" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, pestaña Capture: grabación de benchmarks, capturas con una muestra de gamma y las carpetas" width="49%">
  <br>
  <i>Las pestañas Overlay y Capture (con Wine; la ventana mide unos 600x430 píxeles y tiene el aspecto clásico de Windows).</i>
</p>

`voodoo-osd.exe` es un programa normal: cópialo junto a las DLL, ábrelo, cambia lo que quieras y ciérralo. **No se queda nada en ejecución**, y los proxies siguen leyendo solo `glideovl.ini`. No necesita instalador, ni otros ficheros, ni red; está escrito para Windows 95, 98, ME, 2000 y XP (solo las funciones Win32 ANSI de Windows 95; **probado en Windows 98 SE, donde se usó para preparar los juegos de la [tabla de compatibilidad](#compatibilidad), y abre en Windows 11; las demás versiones no están probadas**) y cabe en una pantalla de 640x480; todo se puede hacer con el teclado.

- **Profile** (arriba): una entrada por juego, como en dgVoodoo, más el *Template* (el `glideovl.ini` junto a la herramienta, que se usa para los juegos nuevos). Cada entrada muestra el juego, cuáles de nuestras DLL están instaladas en su carpeta y la carpeta; al elegirla se carga **el `glideovl.ini` propio de ese juego**. Un juego entra en la lista cuando lo instalas con la herramienta o con *Add game...* (elige su `glideovl.ini`, para los juegos que instalaste a mano). La herramienta recuerda el juego que estabas editando; la lista se guarda en `voodoo-osd.ini` junto a la herramienta, así que puedes tenerla en una sola carpeta (por ejemplo `C:\Soft\voodoo-osd`) y gestionar todos tus juegos desde ahí. Solo se puede editar un fichero llamado `glideovl.ini`.
- **Overlay:** activado, visible al inicio, renderer, tamaño, esquina, margen, colores, fondo, las teclas de mostrar/ocultar y de A/B y las líneas que se muestran, con una **vista previa en vivo** dibujada por el mismo código que dibuja el overlay en el juego, con números de ejemplo realistas, a 640x480, 800x600, 1024x768...
- **Capture:** grabación de benchmarks (tecla, buffer, ficheros que se conservan), estadísticas que se descartan al inicio, capturas (tecla, formato, gamma automática o fija con un deslizador y una franja que muestra el framebuffer antes y después de la gamma) y las carpetas donde van los benchmarks y las capturas. Una carpeta se comprueba con las reglas del propio proxy (disco local; sin red, CD-ROM, `..`, nombres de dispositivo ni carpetas de Windows).
- **Install:** el `.exe` del juego indica qué DLL usa; una tabla muestra lo que *Install* hará con cada fichero antes de pulsarlo (copiar, sustituir una DLL de voodoo-osd anterior, conservar o bloqueado); *Uninstall*; los juegos en los que lo ha instalado; las tarjetas 3dfx que hay en el sistema; los ajustes avanzados (`log`, `real_dll`, `real_dll3`) y botones para abrir `glideovl.log` y las carpetas de salida.
- **About:** versión, licencia, avisos y la dirección de este proyecto.

**Benchmarks y capturas, una carpeta por juego.** Cuando la herramienta instala un juego, escribe las rutas completas `benchmarks_dir` y `screenshots_dir` en el `glideovl.ini` de ese juego: `Benchmarks\<game>` y `Screenshots\<game>` dentro de la propia carpeta de la herramienta (`<game>` es el nombre de la carpeta del juego; para una carpeta llamada `System`, `Bin`... se añade también la de encima, p. ej. `Unreal_Gold_System`, para que dos juegos no compartan carpeta). Todo lo que grabes acaba en un solo sitio, organizado por juego, en vez de en muchas carpetas `voodoo-osd`. Si mueves la herramienta, edita las rutas en la pestaña *Capture*. Sin la herramienta, los ficheros van a `voodoo-osd\` dentro de la carpeta del juego, como antes.

**Qué toca y qué no hace nunca.** Escribe el `glideovl.ini` que hayas elegido (solo las claves que cambies, con `WritePrivateProfileStringA`, así que tus comentarios y las claves desconocidas se conservan; hace un `glideovl.ini.bak` antes de la primera escritura y comprueba que el fichero se lee de vuelta tal como lo dejó), su propio `voodoo-osd.ini` (la lista de juegos) y, cuando pulsas *Install*, las DLL y un `glideovl.ini` nuevo en la carpeta del juego. Una DLL es "nuestra" solo si su recurso de versión lo dice; nunca sobrescribe ni borra ningún otro fichero, nunca toca `C:\WINDOWS` ni su carpeta `SYSTEM` y nunca sobrescribe un `glideovl.ini` existente. Si hay en medio un fichero que no es nuestro, se detiene y no se cambia nada en absoluto. Las reglas están en [CLAUDE.md](CLAUDE.md) y [SECURITY.md](SECURITY.md); cómo funciona, en [docs/TOOL.md](docs/TOOL.md) (en inglés).

## Uso

| Tecla | Acción |
|-------|--------|
| **Alt + R** | Mostrar / ocultar el overlay (cualquier tecla Alt; configurable) |
| **Alt + F11** | Iniciar / detener una [grabación de benchmark](#grabación-de-benchmarks) |
| **Alt + F1** | Guardar una [captura](#capturas-y-gamma) |
| **Shift + 1** | Modo A/B: alterna entre *overlay dibujado* y *solo medir* ([coste](#medir-el-coste-del-overlay)) |

Los juegos también reciben estas teclas. Un overlay oculto no dibuja nada, salvo los breves indicadores `REC` y `SHOT SAVED`.

Lo que hay en pantalla por defecto, con los nombres en naranja y los valores en blanco:

```
FPS      78.0               fotogramas por segundo, se actualiza cada medio segundo
1% LOW   60.8               el 1 % más lento de los frames, desde que empezó la sesión
0.1%     44.2               el 0,1 % más lento
MEM 1.2/4 0.5/4MB FB 3.0/4MB   memoria de texturas usada / total de cada TMU, framebuffer usado / total (por placa)
GLIDE 2.56.0.2105           versión de la DLL real de Glide
2X VOODOO2 12MB SLI         tarjeta, memoria de UNA placa, SLI sí/no ("2X" = dos placas en SLI)
```

Líneas opcionales: `FRAME 11.06 MS` (tiempo de frame medio), la resolución (`1024X768 60HZ`) y la `RAM` del sistema. Las medias y los extremos no se dibujan: están en el log y en los resúmenes de los benchmarks.

Notas:

- **SLI:** las texturas se duplican en las dos placas, así que el total de texturas es el de una placa (8 MB en una Voodoo2 de 12 MB). El framebuffer se reparte entre las placas, de modo que cada una guarda la mitad.
- **Textura "usada"** es la memoria en la que el juego ha escrito desde que se abrió la ventana, siguiendo cada descarga y su rango de direcciones, por TMU. Glide no tiene ninguna llamada para liberar memoria de texturas, así que la cifra no baja cuando un juego la reutiliza. Las texturas cargadas con las funciones de utilidad `gu` de Glide no se ven. Las paletas y las tablas NCC (`grTexDownloadTable`) no ocupan memoria de texturas. En las tarjetas con memoria unificada solo se muestra el total usado. **El framebuffer usado es exacto** (buffers × ancho × alto × 2 bytes).
- El modelo del procesador y su velocidad aproximada van a `glideovl.log` y a los resúmenes de los benchmarks.
- Los tiempos salen de `QueryPerformanceCounter`, en microsegundos. Sin él, los tiempos de frame pasan a ser medias contadas en milisegundos, y los lows, el modo A/B y la grabación de benchmarks no están disponibles.
- `1% LOW` y `0.1%` muestran `--` durante los primeros `skip_seconds` (20) de la [sesión](#estadísticas-de-la-sesión).
- Las estadísticas de la sesión se escriben en `glideovl.log` al cerrar el juego ([detalles](#estadísticas-de-la-sesión)).

Si algo parece ir mal, abre `glideovl.log` (junto a la DLL). Un inicio sano tiene este aspecto:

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

Una exportación "missing" es una que el driver de tu tarjeta no tiene y otra familia sí. El proxy proporciona un stub que devuelve 0 y el log la nombra; es normal.

## Impacto en el rendimiento

**Dibujar el overlay no es gratis, y el coste crece con la cantidad de texto.** Contar y medir frames no cuesta casi nada; lo que cuesta es dibujar los caracteres, en cada frame.

**Con la pantalla por defecto, cuenta con unos 0,6 a 0,7 ms por frame (3 a 4 %)** en un sistema como el de abajo:

| Juego | Overlay en pantalla | Tiempo de frame, comparado con no dibujar |
|---|---|---|
| Unreal Gold, 1024x768 | por defecto, 6 líneas (unos 800 triángulos) | +0,63 ms (+4,0 %) |
| Driver, 800x600 | por defecto, 6 líneas | +0,70 ms (+3,3 %) |
| Unreal Gold, 1024x768 | 3 líneas (disposición anterior, unos 440 triángulos) | unos +0,3 ms (+2 %) |
| Unreal Gold, 1024x768 | 9 líneas (disposición anterior, unos 1500 triángulos) | unos +1,4 ms (+10 %) |
| cualquiera | nada (solo medir, u oculto con Alt + R) | referencia |

Son estimaciones: dentro de una misma sesión, unos tramos de juego se diferencian entre sí más que el coste que se mide. Desactiva líneas en `glideovl.ini` para que el overlay cueste menos, u ocúltalo con **Alt + R** para medir un juego sin ningún coste de dibujado (la grabación y las estadísticas siguen funcionando, y mientras se graba solo se dibuja el indicador `REC`).

El coste también depende de la escena: en las pesadas se ha visto que el tiempo dedicado a dibujar el overlay sube hasta varios milisegundos, probablemente porque la tarjeta va por detrás. Comprueba tu propio juego con el modo A/B.

Sistema de pruebas (una máquina, dos juegos: toma las cifras como orientación, no como garantía):

| | |
|---|---|
| Placa base | Gigabyte GA-8IPE1000-G (rev. 4.x), BIOS F5 |
| CPU | Intel Pentium 4 3.0E (Prescott) |
| Memoria | 2 x 512 MB Kingston DDR400, doble canal |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 MB PCI en SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 MB AGP 8x |
| Sonido | Sound Blaster Live! CT4830 |
| Sistema | Windows 98 SE (4.10.2222 A) |
| Juegos | Unreal Gold y Driver, vsync desactivado, versiones de desarrollo posteriores a la 0.2.0 |

Las pruebas se jugaron a mano, no se reprodujeron desde una demo, así que las diferencias son aproximadas. Un procesador más lento debería pagar más milisegundos; no se ha medido. Para medir tu propio sistema, usa el [modo A/B](#medir-el-coste-del-overlay).

## Estadísticas de la sesión

Se miden desde `[stats] skip_seconds` (20 por defecto) después del primer frame, para dejar fuera logotipos e intros. `glideovl.log` recibe, cada vez que se cierra una ventana (el último bloque es la sesión entera):

- FPS y tiempo de frame medios, peor frame;
- **1 % low** y **0,1 % low**: los FPS medios del 1 % (0,1 %) más lento de los frames. Otras herramientas pueden definirlos como percentiles, así que compara cosas comparables;
- **mejor** y **peor segundo**: FPS en tramos consecutivos de un segundo.

Los frames de un segundo o más (cargas de nivel, Alt+Tab) se dejan fuera. Los tiempos de frame se guardan en un histograma de tamaño fijo (pasos de 0,02 ms por debajo de 20 ms, 0,1 ms por debajo de 100 ms, 2 ms por encima), lo que limita la precisión de los lows. Una sesión más corta que `skip_seconds` no escribe estadísticas. Los menús y las pantallas de carga cuentan como el resto: para medir un tramo concreto de un juego, la herramienta adecuada es una [grabación de benchmark](#grabación-de-benchmarks).

`[stats] show` (activado por defecto) pone `1% LOW` y `0.1%` en el overlay.

## Grabación de benchmarks

Pulsa **Alt + F11**: `REC IN 2` cuenta atrás (para que la propia pulsación no se mida) y después `REC 0:12` muestra el tiempo transcurrido. Púlsala otra vez para parar; cerrar el juego también para. Una pulsación durante la cuenta atrás la cancela. El indicador se muestra incluso con el overlay oculto.

Aparecen dos ficheros en la [carpeta de benchmarks](#carpetas-de-salida), y luego `BENCH SAVED` (o `BENCH NOT SAVED`; `glideovl.log` dice por qué):

- `<game>_<date>_<time>_frametimes.csv`, en el formato de Fraps: `Frame, Time (ms)`, con el tiempo acumulado desde el inicio;
- `<game>_<date>_<time>_summary.txt`: juego, Glide, tarjeta, resolución, procesador, versión de Windows, duración, frames, medias, 1 % y 0,1 % low, mejor y peor segundo.

Los tiempos de frame se guardan en memoria mientras se graba y se escriben al final, para que el disco no moleste a la prueba; el juego se detiene un momento mientras se escriben. Los frames de un segundo o más (cargas) se quedan en el CSV pero se dejan fuera de las medias y los lows.

**Analizar el CSV:** el tiempo de cada frame es la diferencia entre filas consecutivas. En una hoja de cálculo, añade una columna `=B3-B2`, y luego represéntala o calcula su media. Se espera que los programas que leen ficheros de frametimes de Fraps, como FRAFS Bench Viewer, lo abran tal cual (aún sin verificar).

## Capturas y gamma

**Alt + F1** guarda el siguiente frame en la [carpeta de capturas](#carpetas-de-salida) como `<game>_<date>_<time>.bmp` (o `.png`), y después aparece `SHOT SAVED`. Ese aviso no sale nunca en la imagen, y por defecto tampoco el overlay (`include_overlay=1` lo conserva). No se usa Impr Pant: Windows 9x no la comunica de forma fiable. El juego también recibe la tecla: si choca con una tuya, elige otra con `[screenshot] key`.

El juego solo se detiene mientras el framebuffer se lee a memoria; la conversión y la escritura ocurren en un segundo hilo. Una imagen a la vez: se ignora una pulsación mientras se está escribiendo la anterior.

**Por qué importa la gamma.** Una tarjeta 3dfx guarda los colores en el framebuffer sin corrección de gamma y la aplica de camino al monitor, así que una copia directa se ve más oscura que lo que viste. La imagen recibe la misma corrección:

| `[screenshot] gamma` | Se aplica |
|---|---|
| `auto` (por defecto) | Lo último que fijó el juego (`grGammaCorrectionValue`; en Glide 3: `guGammaCorrectionRGB` o una tabla cargada). Si no, el ajuste del driver (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, del entorno o del registro). Si no, 1,3 |
| `1.0` | Nada: el framebuffer tal cual |
| `1.0` a `3.0` | Ese valor |

En Voodoo2 el driver escala el valor del juego por tu ajuste dividido entre 1,3, y en Voodoo Graphics tu ajuste lo sustituye; `auto` hace lo mismo. `glideovl.log` dice qué valor recibió cada imagen. La gamma o el brillo fijados fuera de Glide (monitor, escritorio) no salen en la imagen.

Límites: con color de 16 bits, los canales de 5 y 6 bits se expanden a 8 bits; no se reproduce el filtrado extra que aplica la Voodoo a su salida de vídeo. El 32 bpp (Voodoo4/5) se lee con un bloqueo del framebuffer. Se han tomado imágenes en hardware real con una pareja de Voodoo2 en SLI a color de 16 bits (Unreal Gold y Driver), donde leer el framebuffer causa una pausa corta y perceptible. Voodoo4/5, 32 bpp y antialiasing (FSAA) no se han probado en tarjetas reales. Un juego que se cierre mientras se escribe una imagen sin apagar Glide puede dejarla incompleta.

## Cómo se dibuja el overlay

Hasta la v0.1.0 el texto se escribía directamente en el back buffer con `grLfbLock`. Un bloqueo espera a que la tarjeta termine su cola, **en cada frame**, así que el overlay perturbaba la misma tasa de frames que medía; además, el LFB da problemas con 32 bpp y FSAA en las placas VSA-100 (Voodoo4/5).

Ahora el renderer por defecto (`renderer=glide`) dibuja el texto como triángulos sin textura con color iterado:

- No se usa memoria de texturas y no se sube nada: no se tocan las texturas del juego.
- Todo el estado de Glide se guarda con `grGlideGetState` y se restaura con `grGlideSetState` alrededor del dibujado. El overlay también fija su propio origen de coordenadas, de modo que cae en la misma esquina sea cual sea el que eligió el juego con `grSstOrigin`.
- Los píxeles vecinos de la fuente se fusionan en rectángulos, que se construyen solo cuando cambia el texto (dos veces por segundo). Como máximo 1536 rectángulos de texto por frame, así que **nunca más de 6144 triángulos**: sin fondo cada rectángulo se dibuja dos veces (sombra y texto), con fondo una vez, más dos triángulos para la caja. No se reserva memoria.
- Glide quiere las coordenadas de los vértices como `float`; el proxy las construye con código entero, así que nunca toca la palabra de control ni la pila de la FPU.

`renderer=lfb` conserva el método antiguo. Compáralos con el [modo A/B](#medir-el-coste-del-overlay) de más abajo. Si a la `glide2x.dll` real le falta algo que necesita el renderer de Glide, se usa el LFB y `glideovl.log` lo dice; si ninguno puede funcionar, el proxy solo reenvía.

## Medir el coste del overlay

**Shift + 1** alterna entre *overlay dibujado* y *solo medir*: los frames se siguen contando y midiendo, pero no se dibuja nada (no hay indicador en pantalla, porque dibujarlo costaría lo que se está midiendo). Una vez que lo has usado, `glideovl.log` recibe una línea por tramo y, al cerrar el juego, la comparación. Un ejemplo del formato (números ilustrativos):

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

El porcentaje es el tiempo de frame extra relativo a *solo medir*.

Para obtener números fiables:

- **Desactiva el vsync** (en Glide: `SET FX_GLIDE_SWAPINTERVAL=0` en `C:\AUTOEXEC.BAT`, y reinicia; también la opción del propio juego). Con vsync el tiempo de frame se mueve por escalones del refresco, así que el coste parece cero o un escalón entero. El log añade una nota cuando el propio juego pide esperar.
- Usa algo **repetible** (un timedemo o una repetición). Ejecuta la misma demo una vez dibujando y otra en modo solo medir, pulsando Shift + 1 entre ejecuciones, no en mitad de una.
- El log también mide lo que ocurre entre ejecuciones (menús, consola), y esos frames son mucho más baratos o más caros que los de la demo. Si el juego informa de sus propios FPS del timedemo, **compara esas dos cifras**; si no, cambia de modo justo antes y justo después del tramo que repites y compara las líneas `ab segment`.
- Los huecos de 1 segundo o más (cargas de nivel, Alt+Tab) se dejan fuera.
- Mide el coste de **dibujar**. El proxy sigue contando y reenviando en los dos modos; para comparar con la ausencia total de proxy, quita la DLL y usa la cifra del timedemo del propio juego.
- La comparación cubre una ventana de Glide: un juego que la reabre (cambio de resolución) empieza una nueva. Ocultar el overlay con Alt + R también cuenta como *no dibujado*.

## Configuración (`glideovl.ini`)

Todas las claves son opcionales. El fichero se lee una vez, cuando arranca el juego. La [herramienta de configuración](#herramienta-de-configuración) lo edita por ti; esta es la lista completa.

| Sección / clave | Por defecto | Significado |
|---------------|---------|---------|
| `[general] log` | `1` | Escribe `glideovl.log` (nunca mayor de 32 KiB) |
| `[general] real_dll` | *(carpeta del sistema)* | Ruta absoluta de la `glide2x.dll` real. Validada: `X:\…\*.dll`, sin `..` |
| `[general] real_dll3` | *(carpeta del sistema)* | Lo mismo para la `glide3x.dll` real |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Dónde se guardan los benchmarks ([reglas](#carpetas-de-salida)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Dónde se guardan las capturas |
| `[stats] skip_seconds` | `20` | Segundos que ignoran al inicio las [estadísticas de la sesión](#estadísticas-de-la-sesión), 0–600 |
| `[stats] show` | `1` | Líneas `1% LOW` y `0.1%` del overlay |
| `[benchmark] key` · `alt` | `F11` · `1` | Atajo de la [grabación](#grabación-de-benchmarks), como `hotkey_key` y `hotkey_alt`; `none` lo desactiva |
| `[benchmark] max_frames` | `100000` | Tamaño del búfer de grabación, 1000–500000 |
| `[benchmark] max_files` | `100` | Grabaciones que se conservan en la carpeta antes de rechazar las nuevas, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | Atajo de la [captura](#capturas-y-gamma); `none` lo desactiva |
| `[screenshot] format` | `bmp` | `bmp` o `png` |
| `[screenshot] gamma` | `auto` | `auto` o `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = conserva el overlay en la imagen |
| `[overlay] enabled` | `1` | `0` = pass-through puro, no se engancha ni se dibuja nada |
| `[overlay] renderer` | `auto` | `glide` (triángulos), `lfb` (bloqueo del framebuffer) o `auto` = `glide` ([detalles](#cómo-se-dibuja-el-overlay)) |
| `[overlay] size` | `0` | Tamaño del texto en porcentaje de la fuente de 5×7, 100–400. `0` = automático según la altura de pantalla: 100 hasta 719 líneas, 200 desde 720, 300 desde 1080. Los múltiplos enteros (100, 200, 300, 400) son los tamaños nítidos |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br`: arriba/abajo, izquierda/derecha |
| `[overlay] margin` | `2` | Píxeles entre el overlay y los dos bordes de la pantalla, 0–64 |
| `[overlay] color` | `white` | Color de los valores: `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Color de los nombres: `3dfx` (el naranja del logotipo) o uno de los anteriores |
| `[overlay] background` | `1` | Caja negra semitransparente detrás del texto (`lfb` oscurece un píxel de cada dos); `0` = texto con sombra en su lugar |
| `[overlay] start_visible` | `1` | `0` = empieza oculto (usa el atajo para mostrarlo) |
| `[overlay] hotkey_key` | `R` | Una letra, un dígito, `F1`…`F12`, o `none` para desactivar el atajo |
| `[overlay] hotkey_alt` | `1` | `1` = cualquiera de las dos teclas Alt, `2` = solo la Alt izquierda (Windows 9x puede no distinguirlas), `0` = la tecla sola |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | Atajo del modo A/B: tecla (como `hotkey_key`), exigir Shift, exigir Alt (como `hotkey_alt`). El juego también recibe las teclas |
| `[overlay] fps` · `info` · `memory` | `1` | FPS; versión de Glide y tarjeta; memoria de texturas y de framebuffer |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Líneas opcionales; cada una [cuesta tiempo de dibujado](#impacto-en-el-rendimiento) |

### Carpetas de salida

Los benchmarks y las capturas se guardan en dos carpetas, por defecto dentro de `voodoo-osd\` junto a la DLL. Se crean al arrancar el juego, salvo con `enabled=0`.

Una carpeta propia debe ser:

- una ruta completa en un disco local, por debajo de su raíz (`C:\3dfx\Shots`, no `C:\`);
- no una ruta de red (`\\server\share`) ni una unidad de red asignada;
- ASCII sin acentos, de 179 caracteres como máximo, sin `..`, sin nombres de dispositivo (`CON`, `NUL`, `COM1`…) ni nombres que acaben en punto o espacio;
- fuera de las carpetas de Windows y del sistema;
- existente o que se pueda crear, y con permiso de escritura.

Si no, se usa la de por defecto y `glideovl.log` dice por qué. Aparte de su log, el proxy no escribe en ningún otro sitio. Los nombres de fichero los elige el programa, nunca se sobrescribe un fichero existente y no se escribe nada si el disco está casi lleno.

## Verificar una descarga

Cada release incluye `SHA256SUMS` y una atestación firmada de procedencia de la compilación generada por GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Las releases son inmutables: una vez publicadas, no se pueden cambiar ni sus ficheros ni su etiqueta. `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` también lo comprueba.

### Falsos positivos del antivirus

Una DLL proxy que carga un juego y reenvía las llamadas a otra DLL es, por diseño, la misma técnica que usan algunos programas maliciosos. Los antivirus pueden marcarla de forma heurística. Este proyecto es de código abierto, no hace conexiones de red y solo escribe su log junto a la DLL y sus ficheros en las [carpetas de salida](#carpetas-de-salida). **Por esa ambigüedad, usa solo ficheros que hayas descargado de la página de Releases de este repositorio y verificado como se explica arriba.** No confíes en copias de otros sitios.

## Compatibilidad

| Juego | Tarjeta(s) | Windows | ¿Funciona? | Notas |
|------|---------|---------|--------|-------|
| Driver | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ✅ Funciona | Probado a 800×600 y 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funciona | Probado a 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funciona | Probado a 800×600 y 1024×768, 60 Hz |
| Need for Speed IV: Road Challenge / High Stakes | 2× Voodoo2 12 MB, SLI | Windows 98 | ❌ Todavía no | — |
| Quake II (renderer Glide) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funciona | Probado a 800×600 y 1024×768, 75 Hz |
| Unreal Gold (renderer Glide) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funciona | Probado a 800×600 y 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Funciona | Probado a 800×600, 60 Hz |
| Turok | 2× Voodoo2 12 MB, SLI; Voodoo3 3000 PCI | Windows 98 | ❌ Todavía no | — |

Informa de los resultados con el formulario de incidencia *Game compatibility*.

## Compilación

Consulta [CONTRIBUTING.md](CONTRIBUTING.md) (en inglés): Open Watcom 2.0 en Linux/WSL, `make CPU=6r all dist` (i686) o `CPU=5r` (i586; los dos proxies y `voodoo-osd.exe`), `make test` para las pruebas unitarias en el host; `tools/selftest.sh` ejecuta los proxies y la herramienta con Wine. Las releases se describen en [docs/RELEASING.md](docs/RELEASING.md) (en inglés).

## Seguridad

La DLL vive dentro del proceso de un juego, así que está escrita a la defensiva (cadenas acotadas, configuración validada, rutas absolutas de DLL, sin red). La herramienta de configuración sigue sus propias [reglas](CLAUDE.md): solo toca los ficheros indicados arriba, verifica una DLL por su recurso de versión antes de sustituirla o borrarla, valida cada ruta (también las que lee de su propia lista), lee los ejecutables de los juegos comprobando los límites y no tiene código de red. La CI ejecuta CodeQL, `cppcheck`, un análisis de OpenSSF Scorecard y el análisis de los workflows; cada GitHub Action está fijada por hash de commit y Dependabot la mantiene al día. Para informar de una vulnerabilidad, **no abras un issue público**: consulta [SECURITY.md](SECURITY.md).

## Licencia

[MIT](LICENSE). Avisos de terceros: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo y Glide son marcas comerciales de sus respectivos propietarios. Este es un proyecto independiente y no oficial, sin relación con ellos ni aprobado por ellos; los nombres se usan solo para indicar con qué hardware y API funciona.*
