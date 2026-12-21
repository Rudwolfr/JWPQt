#!/usr/bin/env bash
#===================================================================#
#  Cross-compile JWPQt from Linux to Windows x86_64 (MinGW-w64)     #
#                                                                   #
#  Prerequisites:                                                   #
#    1. sudo apt install g++-mingw-w64-x86-64 cmake ninja-build     #
#    2. Windows Qt6 MinGW sysroot (e.g. via aqtinstall or MXE):     #
#         pip install aqtinstall                                    #
#         aqt install-qt windows desktop 6.10.2 win64_mingw \       #
#             -O /opt/qt-win                                        #
#       Then set: export QT_WIN_PREFIX=/opt/qt-win/6.10.2/mingw_64  #
#===================================================================#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build-win"
DIST_DIR="${PROJECT_DIR}/dist/JWPQt-win64"

if ! command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1 && \
   ! command -v x86_64-w64-mingw32-g++-posix >/dev/null 2>&1; then
  echo "Error: MinGW-w64 C++ cross-compiler not found."
  echo "Install it on Debian/Ubuntu with:"
  echo "  sudo apt update && sudo apt install g++-mingw-w64-x86-64"
  exit 1
fi

QT_WIN_PREFIX="${QT_WIN_PREFIX:-}"
if [[ -z "${QT_WIN_PREFIX}" ]]; then
  for candidate in \
      "/opt/qt-win/6.10.2/mingw_64" \
      "${HOME}/Qt-win/6.10.2/mingw_64" \
      "/opt/mxe/usr/x86_64-w64-mingw32.shared/qt6"; do
    if [[ -d "${candidate}" ]]; then
      QT_WIN_PREFIX="${candidate}"
      break
    fi
  done
fi

if [[ -z "${QT_WIN_PREFIX}" || ! -d "${QT_WIN_PREFIX}" ]]; then
  echo "Error: Windows Qt6 SDK (QT_WIN_PREFIX) not found."
  echo "Download Windows Qt6 MinGW binaries on Linux with aqtinstall:"
  echo "  pip install aqtinstall"
  echo "  aqt install-qt windows desktop 6.10.2 win64_mingw -O ${HOME}/Qt-win"
  echo "Then re-run:"
  echo "  QT_WIN_PREFIX=${HOME}/Qt-win/6.10.2/mingw_64 $0"
  exit 1
fi

QT_HOST_PATH="${QT_HOST_PATH:-/home/rodolfo/Qt/6.10.2/gcc_64}"
if [[ ! -d "${QT_HOST_PATH}" ]]; then
  echo "Error: Host Qt6 path not found at QT_HOST_PATH=${QT_HOST_PATH}"
  exit 1
fi

echo "Configuring Windows cross-build..."
echo "  QT_WIN_PREFIX = ${QT_WIN_PREFIX}"
echo "  QT_HOST_PATH  = ${QT_HOST_PATH}"

cmake -S "${PROJECT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_TOOLCHAIN_FILE="${PROJECT_DIR}/cmake/mingw-w64-x86_64.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DQT_WIN_PREFIX="${QT_WIN_PREFIX}" \
  -DQT_HOST_PATH="${QT_HOST_PATH}"

echo "Building JWPQt.exe..."
cmake --build "${BUILD_DIR}" --parallel "$(nproc)"

echo "Staging Windows package in ${DIST_DIR}..."
rm -rf "${DIST_DIR}"
mkdir -p "${DIST_DIR}/platforms" "${DIST_DIR}/styles" "${DIST_DIR}/printsupport" "${DIST_DIR}/translations"

cp "${BUILD_DIR}/JWPQt.exe" "${DIST_DIR}/"
cp "${PROJECT_DIR}/wnn.dat" "${PROJECT_DIR}/wnn.dix" "${DIST_DIR}/"
cp "${PROJECT_DIR}/translations/jwpqt_es_MX.qm" "${DIST_DIR}/translations/"

# Copy required Qt6 DLLs and plugins if present in QT_WIN_PREFIX
for dll in Qt6Core.dll Qt6Gui.dll Qt6Widgets.dll Qt6PrintSupport.dll; do
  if [[ -f "${QT_WIN_PREFIX}/bin/${dll}" ]]; then
    cp "${QT_WIN_PREFIX}/bin/${dll}" "${DIST_DIR}/"
  fi
done
for extra_dll in libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
  if [[ -f "${QT_WIN_PREFIX}/bin/${extra_dll}" ]]; then
    cp "${QT_WIN_PREFIX}/bin/${extra_dll}" "${DIST_DIR}/"
  fi
done
[[ -f "${QT_WIN_PREFIX}/plugins/platforms/qwindows.dll" ]] && \
  cp "${QT_WIN_PREFIX}/plugins/platforms/qwindows.dll" "${DIST_DIR}/platforms/"
[[ -f "${QT_WIN_PREFIX}/plugins/styles/qmodernwindowsstyle.dll" ]] && \
  cp "${QT_WIN_PREFIX}/plugins/styles/qmodernwindowsstyle.dll" "${DIST_DIR}/styles/"
[[ -f "${QT_WIN_PREFIX}/plugins/printsupport/windowsprintersupport.dll" ]] && \
  cp "${QT_WIN_PREFIX}/plugins/printsupport/windowsprintersupport.dll" "${DIST_DIR}/printsupport/"
[[ -f "${QT_WIN_PREFIX}/translations/qtbase_es.qm" ]] && \
  cp "${QT_WIN_PREFIX}/translations/qtbase_es.qm" "${DIST_DIR}/translations/"

# Copy optional data/dictionary files from local build/ if available
for opt in edict enamdict kanjinfo.dat; do
  if [[ -f "${PROJECT_DIR}/build/${opt}" ]]; then
    cp "${PROJECT_DIR}/build/${opt}" "${DIST_DIR}/"
  fi
done

echo "Done! Windows build staged at: ${DIST_DIR}"
