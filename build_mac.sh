#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=================================================="
echo "  NACHTVOX - macOS Release Build (VST3/AU/App)"
echo "=================================================="
echo

if ! command -v cmake >/dev/null 2>&1; then
  echo "[FEHLER] cmake wurde nicht gefunden."
  echo "Installiere CMake mit Homebrew:"
  echo "  brew install cmake"
  exit 1
fi

if ! command -v clang++ >/dev/null 2>&1; then
  echo "[FEHLER] clang++ (Xcode Command Line Tools) wurde nicht gefunden."
  echo "Installiere die Command Line Tools mit:"
  echo "  xcode-select --install"
  exit 1
fi

ARCH="${CMAKE_OSX_ARCHITECTURES:-$(uname -m)}"
echo "[OK] CMake: $(cmake --version | head -n 1)"
echo "[OK] Architektur: ${ARCH}"
echo "     (Tipp: Fuer Universal Binary: CMAKE_OSX_ARCHITECTURES=\"arm64;x86_64\" ./build_mac.sh)"
echo

echo "[1/2] Konfiguriere CMake (Release)..."
cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="${ARCH}" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

echo
echo "[2/2] Baue NACHTVOX_VST3, NACHTVOX_AU und NACHTVOX_Standalone..."
cmake --build build --config Release --parallel \
  --target NACHTVOX_VST3 NACHTVOX_AU NACHTVOX_Standalone

VST3_PATH="build/NACHTVOX_artefacts/Release/VST3/NACHTVOX.vst3"
[[ -d "$VST3_PATH" ]] || VST3_PATH="$(find build -type d -name 'NACHTVOX.vst3' | head -n 1 || true)"

AU_PATH="build/NACHTVOX_artefacts/Release/AU/NACHTVOX.component"
[[ -d "$AU_PATH" ]] || AU_PATH="$(find build -type d -name 'NACHTVOX.component' | head -n 1 || true)"

APP_PATH="build/NACHTVOX_artefacts/Release/Standalone/NACHTVOX.app"
[[ -d "$APP_PATH" ]] || APP_PATH="$(find build -type d -name 'NACHTVOX.app' | head -n 1 || true)"

echo
echo "=================================================="
echo "  Build erfolgreich abgeschlossen!"
echo "=================================================="
echo

if [[ -n "$VST3_PATH" ]]; then
  echo "VST3:       ${SCRIPT_DIR}/${VST3_PATH}"
fi
if [[ -n "$AU_PATH" ]]; then
  echo "AU:         ${SCRIPT_DIR}/${AU_PATH}"
fi
if [[ -n "$APP_PATH" ]]; then
  echo "Standalone: ${SCRIPT_DIR}/${APP_PATH}"
fi

echo
echo "Installation (optional):"
if [[ -n "$VST3_PATH" ]]; then
  echo "  cp -R \"${SCRIPT_DIR}/${VST3_PATH}\" ~/Library/Audio/Plug-Ins/VST3/"
fi
if [[ -n "$AU_PATH" ]]; then
  echo "  cp -R \"${SCRIPT_DIR}/${AU_PATH}\" ~/Library/Audio/Plug-Ins/Components/"
fi
echo
echo "Danach in deiner DAW (FL Studio, Ableton, Cubase, Reaper) Plugins neu scannen."
