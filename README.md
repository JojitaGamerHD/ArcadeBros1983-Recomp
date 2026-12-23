# Arcade Bros 1983 Recomp

**Port no oficial de Mario Bros. (NES) para Windows x64 y Android ARM64 mediante recompilación estática con NESRecomp.**

[![Estado](https://img.shields.io/badge/estado-Completo-blue)](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp)
[![Plataformas](https://img.shields.io/badge/plataformas-Windows%20x64%20%7C%20Android%20ARM64-blue)](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp)

**Windows x64 v1.1.0** · [Descargar ZIP](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp/releases/download/v1.1.0/ArcadeBros1983-Recomp-v1.1.0-Windows-x64.zip) · portable con ejecutable identificable y carpetas `assets`, `rom` y `data`.

**Windows x64 v1.0.9** · [Descargar ZIP anterior](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp/releases/download/v1.0.9/ArcadeBros1983-Recomp-v1.0.9-Windows-x64.zip)

**Android ARM64 1.0.9-android.1** · [Descargar APK](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp/releases/download/v1.0.9/ArcadeBros1983-Recomp-1.0.9-android.1-arm64-v8a.apk) · [Guía de instalación y compilación](tools/android/README.md)

El menú principal se abre con
`ArcadeBros1983Recomp.exe` en el portable de esta rama. El menú reúne los
cuatro modos de juego, Opciones, Cargar ROM y Salir. La partida y la
pausa se muestran en esa misma ventana.

El repositorio contiene fuentes, scripts y parches. En el portable v1.1.0,
`ArcadeBros1983Recomp.exe` queda en la raíz; `assets` contiene el motor y sus
herramientas, `rom` conserva la copia local de la ROM y `data` guarda ajustes,
récords y la caché de preparación. Cada jugador aporta su propia ROM compatible.
El proyecto es independiente,
sin fines comerciales y sin afiliación con Nintendo.

## Descargar y jugar

En el portable de esta rama:

1. Extrae el ZIP y abre `ArcadeBros1983Recomp.exe`.
2. Elige **Cargar ROM** y selecciona tu archivo `.nes` desde la carpeta donde lo guardas.
3. Cuando termine la primera preparación, elige jugadores y modo. Las siguientes aperturas reutilizan el módulo guardado en `data`.

La [versión publicada v1.0.9](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp/releases/tag/v1.0.9) usa el ejecutable anterior `Bin/ArcadeNativeHost.exe` y la ruta `rom/game.nes`.

Requisitos del paquete: **Windows 10 versión 1903 o posterior, o Windows 11,
x64**, componentes multimedia de Windows y un controlador gráfico compatible
con **OpenGL 3.3** para el menú. Las ediciones Windows N necesitan Media
Feature Pack para esta aplicación.

La revisión de ROM admitida se identifica por su SHA256 completo:

```text
a2a0aa437a735cd36ed29a8e7c5b3dfa10590c6203e893f1668c7995bad2b309
```

Al cargar la ROM se verifica su contenido. En aperturas posteriores se puede
reutilizar el módulo preparado. El proyecto no proporciona archivos ni enlaces
de descarga de ROMs.

El ZIP y el APK tienen su archivo `.sha256`. El ZIP también lleva
`assets/Documentacion/MANIFIESTO-SHA256.txt`, con las huellas de sus archivos originales.

Para actualizar a v1.1.0, cierra el programa, extrae el ZIP y abre el ejecutable
de la raíz. Si extraes sobre la instalación anterior, la primera apertura
conserva su carpeta `Datos`; si usas una carpeta nueva, copia allí `Datos`
antes de iniciar. Las ROM seleccionadas se guardan en `rom`. Conserva `data`
y `rom` al actualizar.

## Cambios del portable en desarrollo

En Android, la candidata ARM64 permite elegir tu archivo `.nes` y reutiliza los recursos instalados al abrir la app. [Guía de Android y variantes de compilación](tools/android/README.md)

- En Windows, el ejecutable principal está en la raíz. El paquete muestra `assets`, `rom` y `data`; los ejecutables auxiliares quedan dentro de `assets`.
- La ROM se valida y se copia a `rom` después de seleccionarla. El ZIP no contiene ROM.
- `data` conserva ajustes, récords, música opcional, registros y la preparación reutilizable.
- El importador conserva sólo las cabeceras utilizadas por el módulo nativo de esta revisión. La preparación sigue funcionando sin conexión.
- En **Gráficos → Relación de aspecto** puedes elegir **Nativa**, **1:1**, **4:3**, **16:9** o **Estirar**. Estirar ocupa el interior completo del marco.

## Cambios de v1.0.9

- **Opciones → Idioma** permite elegir **Español** o **English** en el menú principal y en pausa, tanto en Windows como en Android. El cambio se aplica al instante y queda guardado.
- Android incorpora los marcos **Gabinete**, **Pixelado** y **Metálico**, además de bordes, sombras ajustables y color de fondo. Los marcos siguen la relación de aspecto elegida en el menú y durante la partida.

## Cambios de v1.0.8 para Windows

- **Sombras del juego** añade sombras al escenario y los personajes. **Nivel de sombras** permite ajustar su intensidad de 0 a 100 %, con un valor inicial de 60 %.
- **Marco** incluye tres diseños nuevos, Gabinete, Pixelado y Metálico. Puedes cambiar el color y elegir el mismo diseño desde el menú principal y la pausa.
- **F12** guarda una captura de la ventana con el marco, el filtro y el marcador en un archivo `cyc_shot_*.png` dentro de `Datos`.

## Cambios de v1.0.7 para Windows

- Mejor cadencia a **120 y 180 FPS** con texturas de interpolación más pequeñas y temporización de alta resolución.
- El motor gráfico de NES usa la ruta SIMD de x64 para reducir el tiempo de cálculo.
- **Mostrar FPS** añade **INT** a 120 y 180 FPS para indicar cuántos cuadros intermedios con movimiento genera el motor por segundo.

## Cambios de v1.0.6 para Windows

- **Bordes del juego** añade contornos negros al escenario, los personajes, los enemigos, las monedas y los indicadores de partida. Se puede activar desde **Opciones → Gráficos** en el menú principal y en pausa.
- **Color del fondo** permite ajustar tono, saturación y brillo con los bordes activados. El color inicial es gris oscuro (`#191919`) y el ajuste se conserva entre partidas.
- El fondo personalizado acompaña la fase, el final de fase y la pantalla de Game Over. El recuento de monedas del bonus usa el fondo original.

## Cambios de v1.0.5

- Filtros **Scanlines**, **CRT** y **Nítido** para la partida y la demo, disponibles desde el menú principal y la pausa.
- **Grid**, **Scanlines** y **CRT** guardan intensidades independientes. El nombre del ajuste sigue al filtro activo.
- **Overworld Theme**, de Louswan, viene incluida bajo CC0 1.0. **Música de fondo** permite activarla y una pista personal en `Datos/Music/stage1.m4a` tiene prioridad. [Fuente y licencia de la pista](https://opengameart.org/content/overworld-theme-0)

## Cambios de v1.0.4

- Menús centrados y proporcionales, con texto blanco de tamaño uniforme y una flecha que indica la opción seleccionada.
- El encabezado con el logo de Mario Bros., JojitaGamerHD y Arcade Bros 1983 Recomp se comparte entre el menú principal y sus opciones, y se conserva al volver de una partida.
- La pausa y sus opciones aparecen en un cuadro con borde blanco que deja visible la partida alrededor.
- El marco clásico tiene las mismas dimensiones en el menú y en la partida. Sus cuatro lados quedan visibles con el escalado entero activado o desactivado.

## Cambios de v1.0.3

- Filtro **Grid** para la partida y la demo, con intensidad ajustable y activación desde **Gráficos → Filtro visual**. Empieza desactivado y se muestra a partir de 2× de escala.
- Marco clásico con color personalizable. Se dibuja en el espacio disponible alrededor de la imagen, que conserva su tamaño y proporción original.
- **Ventana / Pantalla completa** se aplica al instante desde Gráficos. Audio y Música de fondo muestran claramente **Sí / No**.
- **Cargar ROM** busca `rom/game.nes` y muestra el aviso en el menú si el archivo falta o es incompatible.

## Cambios de v1.0.2

- Menú retro integrado, pausa y opciones en una sola ventana, con navegación por teclado y mando.
- Modos Estándar (A) y Arcade (B) para uno o dos jugadores.
- Fanfarria y demostración originales desde la ROM local. Al terminar la partida se vuelve al menú integrado.
- Ajustes, controles personalizados, rueda de colores, ocho presets y récords persistentes.

## Cambios de v1.0.1

- Remapeo de teclado, botones y ejes de mando dirigido al mismo almacén que usa el juego.
- Conflictos visibles, borrar con Retroceso, cancelar con Esc y restaurar asignaciones.
- Atajos ocultos dejan de consumir entradas; los ejes personalizados tienen prioridad sobre el stick automático.
- Un botón Mario y otro Luigi: cada editor reúne su vista previa y tres tonos, con disco de color y brillo separado. Ocho presets persistentes.
- Colores independientes del suavizado: se aplican a los píxeles identificados del personaje, incluidas sus animaciones de muerte, el final de fase y el recuento del bonus.
- Motor y launcher compilados en Windows x64; pruebas automáticas de captura, aplicación, persistencia y renderizado.

Consulta [NOTAS-v1.0.1](docs/NOTAS-v1.0.1.md) para compilar, probar y conocer las limitaciones.
Para probar en otro PC, sigue [PROBAR-v1.0.1-WINDOWS](docs/PROBAR-v1.0.1-WINDOWS.md).
La release incluye el ZIP de Windows y su `.zip.sha256`; las fuentes se identifican
con el tag `v1.0.1`. Para actualizar, extrae el ZIP en una carpeta nueva y copia
tu carpeta `Datos` anterior con el programa cerrado.

## Novedades de v1.0.0

- **Ejecutable descargable:** motor, importador y compilador portátil incluidos.
- **Preparación local automática:** verificación de ROM, generación de código
  y compilación del módulo privado durante la primera importación.
- **Caché verificada:** se comprueban ROM, módulo y versión del kit para
  reutilizar una preparación; los cambios de kit reciben una caché nueva.
- **Progreso y cancelación:** la preparación muestra su avance y permite
  cancelar el importador y sus procesos propios.
- **Interfaz conservada:** launcher, configuración compartida y menú Esc fijo,
  centrado y proporcionado, con regreso al launcher desde la partida.
- **Datos locales:** ajustes, récords, ROM y módulo quedan en `Datos`.
- **Música opcional:** mantiene su coordinación con las fases y la pérdida de vidas.
- **Encabezados con acentos:** corregida la separación de caracteres en
  títulos como «GRÁFICOS».
- **Empaquetado desde fuentes:** lista explícita de archivos, avisos de
  componentes, manifiesto SHA256 y verificación del ZIP y su extracción.

Consulta el alcance de la validación y las limitaciones en
[NOTAS-v1.0.0](docs/NOTAS-v1.0.0.md).

## Controles y ajustes

Abre **Opciones → Controles** y elige **J1** o **J2** para configurar teclado
y mandos. **Esc** abre la pausa y **F11** cambia la pantalla completa con los
atajos predeterminados.

Gráficos y Audio comparten sus ajustes entre el menú de inicio y la pausa.
En **Gráficos → Marco** puedes activar el marco clásico y ajustar su color
en **Color marco**. El marco viene desactivado. Sigue la proporción 16:15
de la imagen original de 256 × 240 píxeles y deja espacio para los cuatro
lados dentro de la ventana. Al redimensionar la ventana, la pausa se
mantiene centrada sobre la partida.

En la v1.0.5, **Gráficos → Filtro visual** ofrece **Ninguno**, **Grid**,
**Scanlines**, **CRT** y **Nítido** para la partida y la demo. Grid,
Scanlines y CRT guardan su intensidad por separado. La cuadrícula y las
líneas aparecen a partir de 2× de escala. La máscara de color de CRT
se añade a partir de 3× de escala horizontal. Nítido ajusta los bordes
de los píxeles cuando la escala es fraccionaria.

**60 FPS es la opción inicial.** Los modos 120 y 180 generan uno o dos
cuadros intermedios cuando pueden seguir el movimiento de los personajes y
enemigos. Las escenas estáticas o las transiciones que el motor no puede
interpolar con precisión conservan la imagen original. La lógica y el audio
de NES mantienen su ritmo original.

**Mostrar FPS** distingue la cadencia NES de las presentaciones del motor,
que incluyen los cuadros repetidos. **INT** indica los cuadros intermedios
con movimiento por segundo. Para ver todas las presentaciones,
Windows debe usar un modo de pantalla con una frecuencia de refresco que
alcance el objetivo elegido. VSync se aplica con el límite de 60 FPS.

## Música de fondo opcional

Desde la v1.0.5, activa **Opciones → Audio → Música de fondo** para escuchar
*Overworld Theme* de Louswan. La pista viene incluida bajo CC0 1.0.
[Fuente y licencia de la pista](https://opengameart.org/content/overworld-theme-0)

Para usar tu propia música, guarda un archivo M4A compatible con Media
Foundation con este nombre en la carpeta `data`.

```text
data/Music/stage1.m4a
```

El archivo personal tiene prioridad sobre la pista incluida. Esta ruta
también sirve en la v1.0.4. El ajuste está desactivado al instalar y
**Volumen de música** comienza en 35 %.

La pista empieza después de la introducción original de cada fase y se repite
en bucle. Continúa al perder una vida y durante la espera de reaparición.
Game Over la detiene; el menú de pausa conserva su posición. Los efectos y
volúmenes de NES se mantienen. Para volver a la pista incluida, mueve tu
archivo personal fuera de `data/Music` y reinicia el juego.

## Carpetas del portable

```text
ArcadeBros1983-Recomp-v1.1.0-Windows-x64/
├── ArcadeBros1983Recomp.exe     abre el juego
├── assets/                      motor, recursos, herramientas y avisos
├── rom/                         ROM compatible elegida por el usuario
└── data/                        ajustes, récords, caché y registros
```

Conserva `data` y `rom` para mantener ajustes, récords y la ROM seleccionada.
Si la preparación falla, el mensaje indica dónde encontrar su registro. El
importador conserva las preparaciones anteriores y reserva una carpeta nueva
para cada intento.

## Cómo funciona

[NESRecomp](https://github.com/mstan/nesrecomp) traduce instrucciones 6502 de la
ROM a C. El importador ejecuta ese recompilador y Clang/LLD en el equipo del
jugador, y guarda una DLL privada. El motor genérico carga ese módulo y
comparte con él el estado de la máquina.

Las instrucciones traducidas utilizan código nativo. Se mantiene el fallback
normal de NESRecomp para las instrucciones no cubiertas, además del runtime
que reproduce PPU, APU, entrada y otros componentes de NES. El juego conserva
su velocidad y sus reglas originales.

La interfaz usa [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui),
adaptado al español mediante parches del proyecto.

## Construir desde fuentes

El desarrollador necesita Git, CMake **3.21 o posterior**, Visual Studio 2022
o Build Tools 2022 con C++ y Windows SDK, y Python **3.11 o posterior** para
preparar el SDK genérico. La extracción automática del archivo LLVM requiere
Python **3.14 o posterior**; también se admite un compilador ya preparado.

Después de clonar y seleccionar la revisión deseada, en una copia limpia:

```powershell
git submodule update --init --recursive
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\preparar_dependencias.ps1
powershell -NoProfile -ExecutionPolicy Bypass `
    -File .\tools\native_module\crear_publico.ps1 `
    -Python "C:\ruta\a\python.exe"
```

En la rama de desarrollo, el empaquetador construye el motor y las herramientas
genéricas sin consultar una ROM. Genera el ZIP, su `.sha256` y una copia
limpia de comprobación en una carpeta nueva dentro de `build/`.

Consulta [Motor genérico e importación local](tools/native_module/README.md)
para los parámetros de LLVM y las pruebas de distribución.

### Dependencias fijadas

| Componente | Revisión o versión | Parches |
| --- | --- | --- |
| NESRecomp | `5a2eddeecc646e9325bef53f3c711e119423f99c` | [Capas de NESRecomp](patches/nesrecomp) |
| recomp-ui | `7c635c6b366a6e0d5d3c913a7fce6ec04dd9f256` | [Capas de recomp-ui](patches/recomp-ui) |
| LLVM/Clang/LLD | `23.1.4`, archivo oficial Windows x64 verificado | — |

Los parches son acumulativos sobre las revisiones originales. El preparador
identifica los cambios aplicados y conserva las revisiones fijadas. El gitlink
de `recomp-ui` permanece en su revisión original; las adaptaciones se guardan
en los parches del proyecto.

### Pruebas de desarrollo

Las pruebas de música y geometría se ejecutan por separado:

```powershell
cmake -S tests -B build/tests-v101 -G "Visual Studio 17 2022" -A x64
cmake --build build/tests-v101 --config Release --parallel 1
ctest --test-dir build/tests-v101 -C Release --output-on-failure
```

Los experimentos del módulo nativo, importador y launcher se conservan en
[tools/native_module](tools/native_module/README.md). Incluyen comparaciones
de estado y audio, rechazos de entradas incompatibles, reutilización de caché
y comprobaciones de interfaz. El empaquetador público funciona de forma
independiente de esas carpetas de experimentos.

## Alcance y trabajo pendiente

La versión se ha comprobado en el equipo de desarrollo, incluida la primera
apertura desde el ZIP, importación, partida, menú Esc, nueva apertura y música
opcional. Queda ampliar las pruebas a otros equipos, más fases, dos jugadores
y distintos mandos. No se ha certificado el comportamiento en todos los
equipos ni en una instalación independiente sin herramientas de desarrollo.

La cadencia y la cobertura del suavizado a 120 y 180 FPS en Windows pueden
variar según la escena, el equipo y la frecuencia de pantalla.

## Créditos y avisos

- **Juego original:** Nintendo, titular de Mario Bros. y sus elementos originales.
- **Proyecto y adaptaciones:** [JojitaGamerHD](https://github.com/JojitaGamerHD).
- **Recompilador y runtime:** [Matthew Stanley y colaboradores de NESRecomp](https://github.com/mstan/nesrecomp).
- **Interfaz:** [RetroPortingToolKit y colaboradores de recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui).
- **Compilación local:** LLVM/Clang/LLD y sus componentes.

Los avisos de bibliotecas, fuentes y recursos están en `assets/licenses` dentro
del ZIP y en el [índice de componentes del repositorio](tools/native_module/public/licenses/README-NOTICES.md).
NESRecomp se distribuye bajo PolyForm Noncommercial 1.0.0; los demás componentes
conservan sus licencias y atribuciones. El reconocimiento de sus autores no
implica afiliación ni aprobación oficial.

El proyecto no proporciona ROMs, música del juego ni módulos ya preparados
desde una ROM. Cada usuario aporta su copia compatible conforme a las
condiciones aplicables.
