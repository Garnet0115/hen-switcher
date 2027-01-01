# hen-switcher

[English](README.md) | [日本語](README.md#日本語) | [中文](README.zh.md) | [한국어](README.ko.md) | **Español**

> Este documento es una traducción automática; en caso de discrepancia, prevalecen las versiones en inglés y japonés.

Una herramienta para cambiar con un solo botón entre perfiles de kaiHEN / fork de SeanHeuc / okaihen / HEN modificado de nx2-flow en Switch 2 (entorno kaiHEN). La gestión de plugins y la descarga de HEN (guardados como perfiles) también se pueden hacer por completo dentro de la herramienta.
Autor: Muse feat.Garnet

*Un selector de perfiles + gestor de plugins para kaiHEN / okaihen / HEN modificado de nx2-flow en Switch 2 (23.0.1, Civ7 autoloader). Hace una instantánea del conjunto actual `/kaihen`, cambia entre perfiles guardados con verificación de hash e intercambio por renombrado, activa/desactiva plugins y puede descargar compilaciones de HEN desde GitHub a perfiles guardados, sin tocar nunca el conjunto actual.*

> **Advertencia**: v0.1.x es un prototipo. El cambio y la restauración están protegidos por verificación de hash y reversión, pero las pruebas en hardware aún no son suficientes. Haz siempre primero una instantánea de tu entorno funcional actual y asegúrate de entender los pasos de recuperación en PC (abajo) antes de usarlo. Úsalo bajo tu propio riesgo.

## Funciones

- **Lista de perfiles y cambio**: Cambia a un perfil guardado con un botón. El cambio funciona como «copiar a staging → verificación de hash → intercambio por renombrado», y el entorno anterior se conserva como `/kaihen.prev-<timestamp>` (junto con `/hbmenu.prev-<timestamp>.nro`). Tras cambiar, reinicia y vuelve a entrar mediante Civ7 Load Game o, en un HEN compatible, actívalo tal cual con una recarga (ver abajo) (cambiar por sí solo no cambia el HEN en ejecución)
- **Desplazamiento de listas y colores por familia** (v0.1.6): Aunque haya más perfiles de los que caben en pantalla, puedes desplazarte y seleccionar con cruceta arriba/abajo (con repetición al mantener) y stick arriba/abajo. Aparece una barra de desplazamiento en el borde derecho y un indicador de posición como «3/12» arriba a la derecha. Lo mismo se aplica a la lista de plugins, la lista de copias prev y la selección de destino de guardado de plugins. Los perfiles se codifican por colores y se agrupan por familia (kaiHEN oficial = azul, okaihen = naranja, fork de SeanHeuc = morado, nx2-flow modificado = verde, otros = gris). Se distinguen por la barra de color en el borde izquierdo de cada fila y la pequeña etiqueta a la derecha, y se ordenan oficial → okaihen → SeanHeuc → nx2-flow → otros. La pantalla de descarga y la selección de ranura de guardado usan los mismos colores. El perfil que coincide con el entorno actual lleva la insignia habitual de «igual que el actual», y esa fila ya está seleccionada al abrir la lista
- **Instantánea obligatoria**: Mientras el entorno actual no coincida con ningún perfil, no se puede cambiar ni restaurar prev. Es una salvaguarda contra la pérdida de un entorno importante. Activar/desactivar un plugin también rompe la coincidencia, así que haz otra instantánea antes de cambiar
- **Ajustes de plugins**: Lista los actuales `/kaihen/plugins/` (tanto la forma plana `*.nso` como la forma de carpeta `<name>/<name>.nso`) y `plugins-disabled/`, y A activa/desactiva moviéndolos. Los cambios surten efecto desde el siguiente arranque. Los plugins desconocidos o residuales pueden detener el arranque (pueden ser la causa de que el autoloader se atasque). Pulsar X en la lista de perfiles muestra los plugins dentro de ese perfil en modo de solo lectura
- **Descargar HEN**: Obtiene desde GitHub y guarda como perfil (no toca el `/kaihen` actual). Las descargas van a perfiles `*-dl`, así que nunca sobrescriben ni desplazan las ranuras de instantánea (`okaihen` / `official` / `nx2flow`)
  - kaiHEN oficial 20261201.1: conjunto completo de la versión por fecha de ouncebrew/kaihen → `official-dl` (fijado a esta versión)
  - kaiHEN oficial 1.0.0: conjunto completo de ouncebrew/kaihen 1.0.0 → `official100-dl` (una opción separada de `official-dl`) ※ **Advertencia**: Según las notas de la versión 1.0.0, la mayoría de autoloaders necesitan actualizaciones y puede que no arranque mediante Civ VII o Minecraft Bedrock (solo SmileBASIC 4 tiene soporte oficial). Descargar solo guarda un perfil, pero cambiar es bajo tu propio riesgo. Conserva siempre un perfil funcional antes de probarlo. No se incluyen hpak / OunceShell (un perfil es solo `kaihen/` + `hbmenu.nro`)
  - Fork de kaiHEN de SeanHeuc: conjunto completo de SeanHeuc/kaihen → `seanheuc-dl`. Es un fork adelantado que incorpora cambios no publicados del main original (forma de carpeta de plugins, corrección de congelamiento al lanzar manteniendo R, correcciones de lanzamiento con R para Switch 1 / Switch 2 Edition, etc.). También es la base del perfil de HEN modificado de nx2-flow. ※ No se incluye OunceShell (un perfil es solo `kaihen/` + `hbmenu.nro`)
  - okaihen: conjunto con okaihen (hen/ro/attach/bootstrap) superpuesto sobre la base oficial 20261201.1 → `okaihen-dl` (la base está fijada a la versión por fecha, no a 1.0.0) ※ No se incluyen plugins como nupvfs. Copia manualmente los plugins que necesites desde un entorno guardado
  - HEN modificado de nx2-flow: conjunto con el hen/ro modificado de nx2-flow superpuesto sobre la base SeanHeuc/kaihen → `nx2flow-dl` (porque el README del fork requiere la versión basada en SeanHeuc)
  - Si ya existe un perfil `*-dl` con el mismo nombre, el antiguo se aparta a `profiles/<id>.old-<timestamp>` antes de guardar (no se elimina)
- **Descargar plugins**: Obtiene plugins individuales desde GitHub y los pone en el perfil seleccionado (por defecto, un perfil guardado. También se pueden poner directamente en el entorno actual, pero en ese caso se requiere una nueva instantánea antes de cambiar). Un plugin con el mismo nombre aparta el antiguo. Los plugins se colocan según la forma del perfil de destino (plana / carpeta), y se verifican y registran el magic NSO y el hash
  - ftpd: NerdsMcGee/kaihen-ftpd-plugin (servidor FTP)
  - ouncerpc: WeWaffles/ouncerpc (Discord Rich Presence. Se requiere por separado un companion en PC)
  - kai-menu-music: WeWaffles/kai-menu-music (música de menú. Se requieren por separado un selector y archivos WAV)
  - seedswap-sig: sin distribución independiente. SeedSwap lo coloca él mismo al añadir por primera vez a HOME (tratado como colocación manual)
  - nupvfs: sin distribución independiente. Conserva a salvo tu `nupvfs.nso` actual
  - Ultrahand / libinject: integrados en okaihen. Sin distribución independiente
- **Recarga de kaiHEN** (v0.1.7, Issue #3): En un HEN con soporte de recarga en caliente (kaiHEN oficial 1.0.0 y posteriores, y forks de esa línea), puedes cambiar al `/kaihen` (hen/ro) de la tarjeta SD y reiniciar los plugins sin reiniciar. También se puede elegir desde la pantalla de cambio completado. El soporte se determina consultando al HEN al inicio, y en un HEN no compatible (como la versión por fecha 20261201.1) se muestra el motivo y no se intenta. Cuando termina la recarga, esta app se cierra al HOME Menu (no vuelve a hbmenu). Si falla, el HEN actual sigue funcionando
- **Eliminación y límite de retención** (v0.1.7, Issue #4): En la lista de perfiles y la lista prev, el botón − elimina (con pantalla de confirmación). El perfil que coincide con el entorno actual y la copia prev más reciente no se pueden eliminar. Cambiar el «límite de retención de copias antiguas» del menú principal entre ilimitado / 3 / 5 / 10 conserva las copias prev y los perfiles antiguos apartados (`<id>.old-<timestamp>`) hasta el límite por familia de HEN, de más reciente a más antiguo, y elimina automáticamente los más antiguos (cambiado a por familia en v0.1.8. Por ejemplo, con un límite de 3 se conservan 3 oficiales, 3 SeanHeuc y 3 okaihen. La copia que coincide con el entorno actual y la prev más reciente siempre se excluyen). El valor por defecto es ilimitado y no se elimina nada automáticamente. El ajuste se guarda como `snapshot_cap=` en `config.txt`
- **Gestor de archivos** (v0.1.8): Explora la tarjeta SD y renombra, copia, mueve, elimina y crea carpetas nuevas (A: abrir carpeta, X: operaciones, Y: carpeta nueva, B: subir). Las carpetas van primero, luego orden por nombre, y se muestran tamaños, fechas y espacio libre. Copiar/mover usa un selector de carpeta de destino, las sobrescrituras siempre piden confirmación y el espacio libre se comprueba antes de copiar. El entorno actual (`/kaihen`, `/hbmenu.nro`) y la carpeta de esta herramienta (`/switch/hen-switcher`) están protegidos, y mientras la protección esté activada (por defecto) no se pueden eliminar, mover ni renombrar. Se puede desactivar desde «Protección del gestor de archivos» del menú principal, pero aun así cada operación muestra una confirmación fuerte con la ruta de destino (el ajuste es `filer_protect=on/off` en `config.txt`). Los lugares relacionados con otras apps homebrew o la recuperación, como bajo `/switch` y las copias prev, siempre muestran una advertencia
- **Desplazamiento horizontal de filas largas** (v0.1.9): Cuando el texto de la fila seleccionada en una lista no cabe en la fila, tras esperar unos 0.8 segundos se desplaza lateralmente para mostrar el final, pausa brevemente, vuelve y repite (tanto la línea de título como la de descripción inferior). Las filas no seleccionadas se muestran truncadas con «…» como antes. Se aplica a nombres de perfiles, nombres de plugins, nombres de archivo del gestor, entradas de descarga, copias prev, selección de descarga/destino de plugins, menú principal, etc. El texto nunca se desliza bajo las barras/etiquetas de color de familia ni las insignias de estado
- **Copias prev**: Vuelve al entorno anterior desde la lista `/kaihen.prev-*` (el entorno actual se aparta como una nueva prev)
- **Idioma**: Cambio japonés / English (guardado en `/switch/hen-switcher/config.txt`)
- Controles: cruceta arriba/abajo (mantener para desplazamiento continuo) o stick arriba/abajo para seleccionar, A confirmar, B volver, + salir. También se admite selección táctil

## Instalación

1. Descarga `hen-switcher.nro` desde las versiones y cópialo a `/switch/hen-switcher/hen-switcher.nro` en la tarjeta SD
2. Arranca kaiHEN y abre HEN Switcher desde hbmenu

## Lo primero que hay que hacer (importante)

1. Al iniciar se muestran el entorno actual (si parece okaihen) y «si se ha guardado»
2. **Primero, usa «Guardar entorno actual» para guardar el entorno actual en una ranura (p. ej. `okaihen`).** El `/kaihen` + `hbmenu.nro` actuales se copian enteros a `/switch/hen-switcher/profiles/okaihen/`, y los hashes por archivo (FNV-1a 64) se registran en `profile.txt`
3. Hasta que se guarde, no se puede cambiar ni restaurar prev (ver «Funciones» arriba)

## Requisito previo (conexión de red)

La conexión de red solo se requiere al usar las funciones de descarga. Antes de conectar la consola a Wi-Fi, configura 90DNS.

- DNS primario: `163.172.141.219`
- DNS secundario: `207.246.121.77` (para Asia/Oceanía)
- Desactiva IPv6, o bloquéalo poniendo `::` en ambos campos DNS de IPv6

Los únicos destinos de conexión son github.com / api.github.com y el CDN de GitHub. La red (socket/SSL) solo se inicializa al abrir la pantalla de descarga. Sin embargo, el riesgo de conectar la consola a la red en sí (actualizaciones / baneos) permanece. Úsalo bajo tu propio riesgo.

## Distribución en la tarjeta SD

```
/kaihen/                              current environment (read by the autoloader)
/hbmenu.nro                           current hbmenu
/kaihen.prev-YYYYMMDD-HHMMSS/         environment just before switching (older ones auto-deleted only when a cap is set)
/hbmenu.prev-YYYYMMDD-HHMMSS.nro      hbmenu just before switching
/switch/hen-switcher/hen-switcher.nro this tool
/switch/hen-switcher/config.txt       language / retention cap / file-manager protection settings
/switch/hen-switcher/hen-switcher.log log (check this if something fails)
/switch/hen-switcher/profiles/<id>/   profile (kaihen/ + hbmenu.nro + profile.txt)
/kaihen/plugins/                      enabled plugins
/kaihen/plugins-disabled/             disabled plugins
```

Para crear un perfil manualmente, basta con colocar una carpeta `kaihen/` y `hbmenu.nro` dentro de `profiles/<cualquier nombre>/` y aparecerá en la lista (si no hay `profile.txt`, los hashes se calculan al inicio). Los archivos requeridos son `kaihen/bootstrap.bin`, `kaihen/bin/hen/main`, `kaihen/bin/ro/main` y `kaihen/bin/game/main`.

## Diseño de seguridad

- Los destinos de escritura de cambio, guardado y descarga son solo bajo `/switch/hen-switcher/`, más el intercambio por renombrado de `/kaihen` y `/hbmenu.nro`
- La eliminación está estrictamente limitada en alcance. La eliminación manual (botón −, con confirmación) cubre solo perfiles directamente bajo `profiles/` y `kaihen.prev-<timestamp>`, y rechaza el perfil que coincide con el entorno actual y la prev más reciente. La eliminación automática por el límite de retención (por defecto: ilimitado, por familia) también apunta solo a copias prev antiguas y perfiles antiguos apartados
- El gestor de archivos maneja solo el interior de la tarjeta SD (`sdmc:/`). El entorno actual y la carpeta de esta herramienta están protegidos, y mientras la protección esté activada se rechazan la eliminación, el movimiento y el renombrado. Incluso si la protección se desactiva, aparece una confirmación fuerte cada vez. Las sobrescrituras también siempre piden confirmación
- Antes de cambiar se realizan una comprobación de espacio libre y la verificación de hash del conjunto en staging, y si fallan, no se cambia
- Si ocurre un fallo a mitad del renombrado, se revierte en orden inverso. Tras cambiar, los hashes se verifican una vez más
- Las descargas solo guardan perfiles y nunca escriben en el entorno actual. Se rechazan las rutas zip peligrosas (rutas absolutas, `..`)
- Los destinos de descarga están separados en perfiles `*-dl` y nunca sobrescriben ranuras de instantánea

## Pasos de recuperación en PC

Si deja de arrancar tras cambiar, inserta la tarjeta SD en un PC y:

1. Renombra `/kaihen` a algo como `/kaihen.bad` (no lo elimines)
2. Renombra el `/kaihen.prev-<timestamp>` más reciente a `/kaihen`
3. Si también restauras hbmenu, aparta `/hbmenu.nro` y renombra `/hbmenu.prev-<timestamp>.nro` a `/hbmenu.nro`
4. Vuelve a ponerla en la consola, reinicia y entra mediante Civ7 Load Game

Para restaurar desde un perfil guardado, copia (o renombra) `profiles/<id>/kaihen` a `/kaihen`.

## Notas

- Es un prototipo v0.1.x. Algunos elementos siguen sin verificarse en hardware
- El okaihen descargable se combina con la base oficial 20261201.1 y la compatibilidad de versiones no está verificada. Guarda siempre primero tu entorno funcional actual
- No se garantiza que kaiHEN oficial 1.0.0 (`official100-dl`) arranque con el autoloader de Civ VII (ver la advertencia arriba). Antes de cambiar, prepara un perfil funcional y los pasos de recuperación en PC

## Compilación

Se requieren devkitPro + ounce-devkit (para Switch 2).

```sh
export DEVKITPRO=/opt/devkitpro
make
```

Configuración usada durante el desarrollo:

- devkitA64 r29.2, switch-tools, switch-zlib (con minizip incluido)
- libounce 20261127 / libkaihen 20261201.1 (paquetes oficiales de ouncebrew)

El icono (`icon.jpg`) es un binario y no está incluido en el repositorio. Regénéralo antes de compilar (si falta, la compilación usa el icono por defecto de libnx):

```sh
python3 tools/make_icon.py
```

La fuente es Noto Sans CJK JP (OFL, ver `tools/licenses/`), incluida en el repositorio como encabezados pregenerados (`source/font_noto*.h`) horneados exactamente en los tamaños usados en la UI (26/30/34/38/44/48px). Comprobación de coherencia cadena/glifo:

```sh
python3 tools/check_strings.py
```

Pruebas en el host (hashes, manifiestos, comprobaciones de seguridad, etc.):

```sh
cd tests && cc -I../source -o host_test host_test.c && ./host_test
```

## Historial

v0.1.0 fue la primera versión (la más reciente es v0.1.9). Ver [CHANGELOG.md](CHANGELOG.md).

## Créditos

- ouncebrew (kaiHEN / libounce / ounce-devkit / kaihen-updater. El método de recarga está modelado en kaihen-updater)
- MarioMasta64 (propuestas en Issue #3 / #4)
- Doofenshmirtz-Homebrew-Incorporated (okaihen)
- Olmectron (nx2-flow), SeanHeuc (kaiHEN fork)
- Fuente incluida: Noto Sans CJK JP (SIL Open Font License 1.1, ver `tools/licenses/`)

## Sobre el autor

Vivo en Japón y me llamo a mí mismo un hombre de ideas. Creo que tengo curiosidad e imaginación, pero no sé programar en absoluto, así que dejo esa parte a mi fiable compañero. Respeto a los pioneros de todo el mundo. Y por favor, enviadme vuestras opiniones y cualquier caso límite que notéis: cuantos más, mejor.

## Licencia

GPL-3.0-or-later ([LICENSE](LICENSE)).
