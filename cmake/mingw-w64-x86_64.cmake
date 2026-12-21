#===================================================================#
#  CMake Toolchain File: Linux -> Windows x86_64 (MinGW-w64)        #
#                                                                   #
#  Usage:                                                           #
#    cmake -B build-win \                                           #
#      -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake \        #
#      -DQT_WIN_PREFIX=/path/to/qt6-mingw64 \                       #
#      -DQT_HOST_PATH=/home/rodolfo/Qt/6.10.2/gcc_64                #
#===================================================================#

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(_MINGW_TRIPLET "x86_64-w64-mingw32")

# Prefer POSIX-threads MinGW compilers on Debian/Ubuntu when installed
find_program(_MINGW_CC  NAMES "${_MINGW_TRIPLET}-gcc-posix" "${_MINGW_TRIPLET}-gcc")
find_program(_MINGW_CXX NAMES "${_MINGW_TRIPLET}-g++-posix" "${_MINGW_TRIPLET}-g++")
find_program(_MINGW_RC  NAMES "${_MINGW_TRIPLET}-windres")

if(_MINGW_CC)
    set(CMAKE_C_COMPILER "${_MINGW_CC}")
else()
    set(CMAKE_C_COMPILER "${_MINGW_TRIPLET}-gcc")
endif()

if(_MINGW_CXX)
    set(CMAKE_CXX_COMPILER "${_MINGW_CXX}")
else()
    set(CMAKE_CXX_COMPILER "${_MINGW_TRIPLET}-g++")
endif()

if(_MINGW_RC)
    set(CMAKE_RC_COMPILER "${_MINGW_RC}")
else()
    set(CMAKE_RC_COMPILER "${_MINGW_TRIPLET}-windres")
endif()

# Allow QT_WIN_PREFIX from CMake cache or environment variable
if(NOT QT_WIN_PREFIX AND DEFINED ENV{QT_WIN_PREFIX})
    set(QT_WIN_PREFIX "$ENV{QT_WIN_PREFIX}")
endif()

# Allow QT_HOST_PATH from CMake cache, environment, or local Qt6 install
if(NOT QT_HOST_PATH AND DEFINED ENV{QT_HOST_PATH})
    set(QT_HOST_PATH "$ENV{QT_HOST_PATH}")
elseif(NOT QT_HOST_PATH AND EXISTS "/home/rodolfo/Qt/6.10.2/gcc_64")
    set(QT_HOST_PATH "/home/rodolfo/Qt/6.10.2/gcc_64")
endif()

if(QT_HOST_PATH)
    set(QT_HOST_PATH "${QT_HOST_PATH}" CACHE PATH "Host Qt6 installation for moc/uic/rcc")
endif()

set(CMAKE_FIND_ROOT_PATH "/usr/${_MINGW_TRIPLET}")
if(QT_WIN_PREFIX)
    list(APPEND CMAKE_FIND_ROOT_PATH "${QT_WIN_PREFIX}")
    list(APPEND CMAKE_PREFIX_PATH "${QT_WIN_PREFIX}" "${QT_WIN_PREFIX}/lib/cmake")
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
