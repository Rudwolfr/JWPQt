cmake_minimum_required(VERSION 3.16)

if(NOT CMAKE_CROSSCOMPILING AND NOT DEFINED CMAKE_PREFIX_PATH
   AND EXISTS "/home/rodolfo/Qt/6.10.2/gcc_64/lib/cmake")
    set(CMAKE_PREFIX_PATH "/home/rodolfo/Qt/6.10.2/gcc_64/lib/cmake")
endif()

project(JWPQt VERSION 1.67 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Ensure generated UIC headers can find project headers (e.g. japanesetextedit.h)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Find Qt6 packages
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    Gui
    PrintSupport
)

# Application sources
set(SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    filemanager.cpp
    filemanager.h
    jisencoding.cpp
    jisencoding.h
    paragraph.cpp
    paragraph.h
    position.cpp
    position.h
    japanesetextedit.cpp
    japanesetextedit.h
    kanainput.cpp
    kanainput.h
    kanjidict.h
    dictionary.cpp
    dictionary.h
    candidatewindow.cpp
    candidatewindow.h
    undostack.cpp
    undostack.h
    edictdictionary.cpp
    edictdictionary.h
    jistable.cpp
    jistable.h
    kanjiinfo.cpp
    kanjiinfo.h
    kanjinfodata.cpp
    kanjinfodata.h
    kanjicountdialog.cpp
    kanjicountdialog.h
    findreplacedialog.cpp
    findreplacedialog.h
    dictionarylookup.cpp
    dictionarylookup.h
    dictionariesdialog.cpp
    dictionariesdialog.h
    wnndict.cpp
    wnndict.h
    moreinfodialog.cpp
    moreinfodialog.h
    radicallookup.cpp
    radicallookup.h
    kanjibar.cpp
    kanjibar.h
    optionsdialog.cpp
    optionsdialog.h
    languagemanager.cpp
    languagemanager.h
    resources.qrc
    mainwindow.ui
)

if(WIN32)
    list(APPEND SOURCES jwpqt.rc)
endif()

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Link Qt6 libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::PrintSupport
)

# Test executable for KanjiInfoData levels & lazy loading
add_executable(test_kanjinfodata test_kanjinfodata.cpp kanjinfodata.cpp kanjinfodata.h jisencoding.cpp jisencoding.h)
target_link_libraries(test_kanjinfodata PRIVATE Qt6::Core)

if(MINGW)
    option(JWPQT_MINGW_STATIC_RUNTIME "Link GCC/libstdc++ runtime statically on MinGW" ON)
    if(JWPQT_MINGW_STATIC_RUNTIME)
        target_link_options(${PROJECT_NAME} PRIVATE -static-libgcc -static-libstdc++)
        target_link_options(test_kanjinfodata PRIVATE -static-libgcc -static-libstdc++)
    endif()
endif()

# Include parent directory for future access to original source files
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/..)
target_include_directories(test_kanjinfodata PRIVATE ${CMAKE_SOURCE_DIR}/..)

# Install target
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
)
install(FILES wnn.dat wnn.dix DESTINATION bin)
