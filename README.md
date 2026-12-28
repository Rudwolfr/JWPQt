# JWPce Qt6 Migration

Migration of the JWPce Japanese word processor from Windows C++ to Qt6.

## Project Status

✅ **Phase 1 Completed** - Basic Qt6 application framework
✅ **Phase 2 Completed** - File loading/saving, Japanese text support
✅ **Phase 3 Completed** - Paragraph system, cursor positions, kana input
✅ **Phase 4 Completed** - EDICT dictionary, JIS table, kanji info, undo/redo
✅ **Phase 5 Completed** - Multi-paragraph selection, find/replace, command-line file opening
🚧 **Phase 6 In Progress** - Core JWPce features & Mexican Spanish UI implemented; Japanese-Spanish dictionary pending

## Project Structure

```
JWPQt/
├── CMakeLists.txt           # CMake build configuration
├── JWPQt.pro                # qmake build configuration
├── main.cpp                 # Qt6 entry point
├── mainwindow.h/cpp         # Main window
├── mainwindow.ui            # Qt Designer layout
├── japanesetextedit.h/cpp   # Custom Japanese text editor
├── paragraph.h/cpp          # Paragraph structure
├── position.h/cpp           # Cursor position
├── filemanager.h/cpp        # File loading/saving and dictionary path lookup
├── jisencoding.h/cpp        # Portable EUC-JP / Shift-JIS / JIS X 0208-0212 codec
├── kanainput.h/cpp          # Romaji→kana conversion
├── kanjidict.h              # Base dictionary interface
├── dictionary.h/cpp         # Built-in simple dictionary
├── edictdictionary.h/cpp    # Full EDICT/ENAMDICT dictionary
├── wnndict.h/cpp            # WNN kana-to-kanji conversion dictionary
├── dictionarylookup.h/cpp   # Dictionary lookup dock widget
├── dictionariesdialog.h/cpp # JWPXP-style dictionary enable/disable & custom manager
├── candidatewindow.h/cpp    # Kanji candidate selection window
├── undostack.h/cpp          # Undo/redo system
├── jistable.h/cpp           # JIS character table
├── kanjiinfo.h/cpp          # Kanji information panel
├── kanjinfodata.h/cpp       # kanjinfo.dat binary database parser
├── kanjicountdialog.h/cpp   # Kanji count dialog
├── moreinfodialog.h/cpp     # Extended kanji reference info dialog
├── radicallookup.h/cpp      # Radical lookup dialog
├── kanjibar.h/cpp           # Horizontal kanji conversion & recent kanji bar
├── optionsdialog.h/cpp      # Tabbed Options / Preferences dialog
├── languagemanager.h/cpp    # Multi-language QTranslator loader (en / es_MX)
├── translations/            # Qt Linguist .ts/.qm translation files
└── findreplacedialog.h/cpp  # Find and replace dialog
```

## Current Functionality

### ✅ Implemented
- Complete menu structure (File, Edit, View, Mode, Tools, Help)
- Toolbars (File, Edit, Tools)
- Status bar with mode, position, and file type indicators
- Input mode switching (Kanji `F4` / ASCII `F5` / JASCII `F6`) with live line/column indicator
- Window geometry, recent files (`File → Recent Files`), and unsaved changes prompt
- Printing and Print Preview (`Ctrl+P`)
- Editing operations (Undo, Redo, Cut, Copy, Paste, Select All)
- Selection / cursor conversions (`Edit → Convert`: Hiragana, Katakana, Full-Width, Half-Width)
- File loading/saving (UTF-8, JWP, Shift-JIS, EUC-JP)
- Custom Japanese text editor with paragraphs and lines
- Romaji→hiragana/katakana conversion
- Built-in simple dictionary (~100 words)
- WNN dictionary for kana-to-kanji conversion (`wnn.dat` / `wnn.dix`)
- EDICT / ENAMDICT external dictionary loading, lookup panel (`Ctrl+D`), and Lookup Selection (`Ctrl+Shift+D`)
- Dictionary manager (`Tools → Dictionaries...`) to enable/disable EDICT, ENAMDICT, WNN, or add/reorder custom EDICT-format dictionaries (JWPXP style)
- JIS character table
- Kanji information panel (`kanjinfo.dat`) and More Info dialog
- Kanji count dialog
- Radical lookup dialog (214 Kangxi radicals with stroke count filtering)
- Kanji bar (horizontal conversion candidate selector + recent kanji quick-insert bar)
- Options/preferences dialog (General, Editor & Font, Dictionary, Paths)
- Multilanguage GUI support (English & Mexican Spanish `es_MX`, auto-detected or selectable in Options)
- Robust undo/redo system
- Kanji candidate selection window
- Multi-paragraph text selection (copy, cut, paste across paragraphs)
- Find and replace (`Ctrl+F` / `Ctrl+H`)
- Opening files via command-line arguments

### 🔧 Pending (Phase 6+)
- Japanese-Spanish Dictionary

## Building

### Prerequisites

Install Qt6 development packages:

```bash
sudo apt update
sudo apt install qt6-base-dev qt6-tools-dev cmake build-essential
```

### Option 1: Build with CMake

```bash
cd /home/user/QT/JWPQT/JWPQt
mkdir -p build && cd build
cmake ..
make
./JWPQt
```

### Option 2: Build with qmake

```bash
cd /home/user/QT/JWPQT/JWPQt
qmake6 JWPQt.pro
make
./JWPQt
```

### Option 3: Cross-Compile for Windows (from Linux)

Install the MinGW-w64 cross-compiler and download a Windows Qt6 MinGW SDK (e.g. with `aqtinstall`):

```bash
sudo apt update
sudo apt install g++-mingw-w64-x86-64 cmake
pip install aqtinstall
aqt install-qt windows desktop 6.10.2 win64_mingw -O ~/Qt-win
```

Then run the cross-compile & packaging script:

```bash
QT_WIN_PREFIX=~/Qt-win/6.10.2/mingw_64 ./scripts/build-windows.sh
```

The standalone Windows folder (`JWPQt.exe`, Qt DLLs, plugins, translations, `wnn.dat`/`wnn.dix`) will be staged in `dist/JWPQt-win64/`. Automated Windows x64 builds are also configured via GitHub Actions in `.github/workflows/build-windows.yml`.

## Windows→Qt6 Conversion

| Windows API | Qt6 Equivalent |
|-------------|----------------|
| WinMain() | main() + QApplication |
| CreateWindowEx() | QMainWindow |
| LoadMenu() | QMenuBar + QMenu |
| Window Procedures | Signals/Slots |
| Registry | QSettings |

## License

Free software under the GNU General Public License (same as the original JWPce)

Copyright © Glenn Rosenthal, 1998-2005 (original JWPce)

Made using AI Claude Opus 5.4 and Gemini 4 Hydrogen
