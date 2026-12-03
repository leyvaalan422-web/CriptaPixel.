# CriptaPixel

Juego RPG de mazmorras 2D para Android, escrito en C++17 con Android NativeActivity y OpenGL ES 2.0.

## Incluye
- Proyecto Android completo con Gradle, CMake y NDK.
- Controles táctiles, mazmorra, personaje, enemigo y cofre.
- Ataque, pociones, experiencia, niveles y cambio de planta.
- Archivo de flujo de GitHub Actions de ejemplo.

## Compilar desde un teléfono Android usando GitHub
1. Descomprime este ZIP en el teléfono solo si quieres revisar los archivos. Para el método sencillo, sube el ZIP completo al repositorio de GitHub.
2. En tu repositorio `CriptaPixel`, pulsa **Add file > Upload files** y sube `CriptaPixel_Android_GitHub.zip` como un archivo.
3. Pulsa **Commit changes**.
4. Crea el archivo `.github/workflows/build.yml` en GitHub y pega el contenido del archivo `WORKFLOW_PARA_GITHUB.txt` que viene dentro de este ZIP.
5. Guarda el archivo con **Commit changes**. Abre **Actions** y espera a que termine la compilación.
6. Abre la ejecución completada y descarga el artefacto `CriptaPixel-debug-apk`. Dentro estará `app-debug.apk`.

## Requisitos de compilación en la nube
JDK 17, Gradle 8.9, Android SDK 35, NDK 27.0.12077973 y CMake 3.22.1. GitHub Actions instala estas herramientas automáticamente.

## Nota
Es un prototipo inicial jugable. Los gráficos actuales son formas geométricas de estilo pixelado dibujadas por OpenGL; todavía no contiene sprites artísticos ni música.
