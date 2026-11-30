# JWPce Qt6 Migration

Migration of the JWPce Japanese word processor from Windows C++ to Qt6.

## Project Status

✅ **Phase 1 Completed** - Basic Qt6 application framework
✅ **Phase 2 Completed** - File loading/saving, Japanese text support
✅ **Phase 3 Completed** - Paragraph system, cursor positions, kana input
✅ **Phase 4 Completed** - EDICT dictionary, JIS table, kanji info, undo/redo
✅ **Phase 5 Completed** - Multi-paragraph selection, find/replace, command-line file opening
🚧 **Phase 6 In Progress** - Radical lookup implemented; kanji bar, options, and localization pending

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
├── filemanager.h/cpp        # File loading/saving
├── kanainput.h/cpp          # Romaji→kana conversion
├── kanjidict.h              # Base dictionary interface
├── dictionary.h/cpp         # Built-in simple dictionary
├── edictdictionary.h/cpp    # Full EDICT/ENAMDICT dictionary
├── wnndict.h/cpp            # WNN kana-to-kanji conversion dictionary
├── dictionarylookup.h/cpp   # Dictionary lookup dock widget
├── candidatewindow.h/cpp    # Kanji candidate selection window
├── undostack.h/cpp          # Undo/redo system
├── jistable.h/cpp           # JIS character table
├── kanjiinfo.h/cpp          # Kanji information panel
├── kanjinfodata.h/cpp       # kanjinfo.dat binary database parser
├── kanjicountdialog.h/cpp   # Kanji count dialog
├── moreinfodialog.h/cpp     # Extended kanji reference info dialog
├── radicallookup.h/cpp      # Radical lookup dialog
└── findreplacedialog.h/cpp  # Find and replace dialog
```

## Current Functionality

### ✅ Implemented
- Complete menu structure (File, Edit, View, Mode, Tools, Help)
- Toolbars (File, Edit, Tools)
- Status bar with mode, position, and file type indicators
- Input mode switching (Kanji/ASCII/JASCII)
- Window geometry and state persistence (`QSettings`)
- Editing operations (Undo, Redo, Cut, Copy, Paste, Select All)
- File loading/saving (UTF-8, JWP, Shift-JIS)
- Custom Japanese text editor with paragraphs and lines
- Romaji→hiragana/katakana conversion
- Built-in simple dictionary (~100 words)
- WNN dictionary for kana-to-kanji conversion (`wnn.dat` / `wnn.dix`)
- EDICT / ENAMDICT external dictionary loading and lookup panel (`Ctrl+D`)
- JIS character table
- Kanji information panel (`kanjinfo.dat`) and More Info dialog
- Kanji count dialog
- Radical lookup dialog (214 Kangxi radicals with stroke count filtering)
- Robust undo/redo system
- Kanji candidate selection window
- Multi-paragraph text selection (copy, cut, paste across paragraphs)
- Find and replace (`Ctrl+F` / `Ctrl+H`)
- Opening files via command-line arguments

### 🔧 Pending (Phase 6+)
- Kanji bar
- Options/preferences dialog
- Additional features from the original JWPce...
- Multilanguage GUI support (Spanish)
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

## Made using AI Claude Opus 4.6 and Gemini 4 Hydrogen
