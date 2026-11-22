# JWPce Qt6 Migration

Migración del procesador de texto japonés JWPce de Windows C++ a Qt6.

## Estado del Proyecto

✅ **Fase 1 Completada** - Framework básico de la aplicación Qt6
✅ **Fase 2 Completada** - Carga/guardado de archivos, texto japonés
✅ **Fase 3 Completada** - Sistema de párrafos, posiciones, entrada kana
✅ **Fase 4 Completada** - Diccionario EDICT, tabla JIS, info kanji, undo/redo
✅ **Fase 5 Completada** - Selección multi-párrafo, buscar/reemplazar, apertura de archivos por línea de comandos

## Estructura del Proyecto

```
JWPQt/
├── CMakeLists.txt           # Configuración de compilación CMake
├── JWPQt.pro                # Configuración de compilación qmake
├── main.cpp                 # Punto de entrada Qt6
├── mainwindow.h/cpp         # Ventana principal
├── mainwindow.ui            # Diseño Qt Designer
├── japanesetextedit.h/cpp   # Editor de texto japonés personalizado
├── paragraph.h/cpp          # Estructura de párrafos
├── position.h/cpp           # Posición de cursor
├── filemanager.h/cpp        # Carga/guardado de archivos
├── kanainput.h/cpp          # Conversión romaji→kana
├── kanjidict.h              # Interfaz base de diccionario
├── dictionary.h/cpp         # Diccionario simple integrado
├── edictdictionary.h/cpp    # Diccionario EDICT completo
├── candidatewindow.h/cpp    # Ventana de candidatos kanji
├── undostack.h/cpp          # Sistema de deshacer/rehacer
├── jistable.h/cpp           # Tabla de caracteres JIS
├── kanjiinfo.h/cpp          # Panel de información de kanji
└── findreplacedialog.h/cpp  # Diálogo de buscar y reemplazar
```

## Funcionalidad Actual

### ✅ Implementado
- Estructura de menús completa (File, Edit, View, Mode, Tools, Help)
- Barras de herramientas (File, Edit, Tools)
- Barra de estado con indicadores de modo, posición y tipo de archivo
- Cambio de modo de entrada (Kanji/ASCII/JASCII)
- Guardado/restauración de configuración de ventana
- Operaciones de edición (Deshacer, Rehacer, Cortar, Copiar, Pegar, Seleccionar todo)
- Carga/guardado de archivos (UTF-8, JWP, Shift-JIS)
- Editor de texto japonés personalizado con párrafos y líneas
- Conversión romaji→hiragana/katakana
- Diccionario simple integrado (~100 palabras)
- Diccionario EDICT (carga de archivo externo)
- Tabla de caracteres JIS
- Panel de información de kanji
- Sistema robusto de deshacer/rehacer
- Ventana de selección de candidatos kanji
- Selección de texto multi-párrafo (copiar, cortar, pegar entre párrafos)
- Buscar y reemplazar (Ctrl+F / Ctrl+H)
- Apertura de archivos por línea de comandos

### 🔧 Pendiente (Fase 6+)
- Búsqueda de radicales
- Barra de kanji
- Opciones/preferencias
- Y más funciones del JWPce original...

## Compilación

### Requisitos Previos

Instalar paquetes de desarrollo Qt6:

```bash
sudo apt update
sudo apt install qt6-base-dev qt6-tools-dev cmake build-essential
```

### Opción 1: Compilar con CMake

```bash
cd /home/rodolfo/QT/JWPQT/JWPQt
mkdir build && cd build
cmake ..
make
./JWPQt
```

### Opción 2: Compilar con qmake

```bash
cd /home/rodolfo/QT/JWPQT/JWPQt
qmake6 JWPQt.pro
make
./JWPQt
```

## Conversión Windows→Qt6

| Windows API | Qt6 Equivalente |
|-------------|-----------------|
| WinMain() | main() + QApplication |
| CreateWindowEx() | QMainWindow |
| LoadMenu() | QMenuBar + QMenu |
| Window Procedures | Signals/Slots |
| Registry | QSettings |

## Licencia

Software libre bajo GNU General Public License (igual que JWPce original)

Copyright © Glenn Rosenthal, 1998-2005 (JWPce original)
