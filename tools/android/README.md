# Arcade Bros 1983 Recomp para Android

La versión `1.0.9-android.1` funciona en horizontal con controles físicos. Incluye los marcos Gabinete, Pixelado y Metálico, los bordes, las sombras y el color del fondo. En **Opciones → Idioma** puedes elegir **Español** o **English** desde el menú principal o la pausa. El cambio se aplica al momento y queda guardado. [APK ARM64 y archivo SHA-256](https://github.com/JojitaGamerHD/ArcadeBros1983-Recomp/releases/tag/v1.0.9)

## Candidata 1.0.10-rc.1

El APK que termina en `-portable.apk` usa el intérprete de NESRecomp. Se compila sin una ROM y sólo necesita tu archivo `.nes` cuando eliges **Cargar ROM** en Android. La variante privada sigue admitiendo el módulo recompilado. Ambas usan el mismo directorio de datos de la app.

En la primera apertura se instalan los recursos del APK. En las siguientes, la app reutiliza los archivos instalados y repone los que falten o hayan cambiado. La música, los ajustes y la ROM del usuario se guardan por separado de los recursos incluidos.

## Probar en la RG406V o un teléfono ARM64

1. Copia el APK `arm64-v8a` y tu archivo `.nes` compatible a `Download` de la consola.
2. Abre el APK desde el administrador de archivos e instálalo. Si Android solicita habilitar la instalación desde esa aplicación, concédele el permiso.
3. Abre **Arcade Bros 1983 Recomp**, elige **Cargar ROM** y selecciona tu archivo en el selector de Android. Luego elige **1 jugador** o **2 jugadores** y el modo de juego.

Usa la cruceta para navegar, el botón inferior para confirmar o saltar, y **R1** para abrir la pausa. Conecta un mando físico en el teléfono. Puedes cambiar las asignaciones en **Opciones → Controles**. La app guarda la ROM importada y los ajustes en su almacenamiento privado. Desde pausa puedes volver al menú. Usa los controles del sistema Android para salir de la app.

Puedes instalar el APK encima de la versión `1.0.5-android.6` publicada en GitHub y conservar los ajustes. En **Opciones → Gráficos → Relación de aspecto** elige **Nativa**, **1:1**, **4:3**, **16:9** o **Estirar**. Estirar llena el interior del marco incluso con escalado entero. El menú y la partida usan las mismas dimensiones de marco. El cambio queda guardado y también está disponible en pausa. El escalado entero conserva un múltiplo entero en altura cuando cabe.

En **Límite de FPS** elige **60** o **120**. El modo de 60 usa los cuadros nativos de 256×240 y aplica los colores de los personajes directamente. A 120 la app solicita esa frecuencia a Android y presenta cuadros intermedios cuando la pantalla admite la frecuencia y queda tiempo para dibujarlos. **Mostrar FPS** indica el ritmo de la NES y los cuadros presentados, junto con el tiempo medio en milisegundos de CPU, dibujo y presentación (SWAP). **PICO** indica el mayor tiempo de trabajo dedicado a un cuadro de la NES en el último intervalo de medición. La versión ARM64 usa la ruta de vídeo de NESRecomp con NEON y presenta con OpenGL ES.

## Compilar en Windows

Ejecuta `tools/preparar_dependencias.ps1` para preparar NESRecomp y recomp-ui. Necesitas CMake, Ninja, Python 3.11 o posterior, un JDK, Android SDK con la plataforma 37.0 y Build Tools 36.0.0, Android NDK y las fuentes de SDL 2.32.10. Utiliza una ruta de compilación corta para las herramientas de Windows.

```powershell
.\tools\android\crear_apk.ps1 `
    -Sdk $sdk -Ndk $ndk -SdlSource $sdl2 -Ninja $ninja `
    -JavaHome $jdk -Python $python -BuildDirectory $buildAndroid
```

Para compilar la variante privada, añade `-Rom <ruta-a-tu-ROM> -Recompiler <ruta-a-NESRecomp.exe>`. Esta variante genera el módulo nativo Android a partir de tu ROM compatible y lo integra en el APK. El archivo `.nes` se importa por separado en la consola. Mantén el APK y los archivos generados como archivos de prueba privados. El script firma con una clave de prueba que guarda junto al directorio de compilación. Usa `-SigningKey` con la clave original si cambias de directorio de compilación.

La música incluida es «Overworld Theme» de Louswan (CC0). La opción **Música de fondo** y su volumen se ajustan en **Opciones → Audio**.
