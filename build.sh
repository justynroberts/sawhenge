#!/bin/sh
# Builds Sawhenge on macOS: VST3, AU and a standalone app, universal (Apple silicon + Intel),
# then installs the plugins into ~/Library/Audio/Plug-Ins. Needs Xcode command line tools and CMake.
set -e
cd "$(dirname "$0")"
command -v cmake >/dev/null || { echo "CMake is missing. Install it with: brew install cmake"; exit 1; }

echo "== core tests"
c++ -O3 -std=c++17 -pthread -I core tests/core_tests.cpp -o /tmp/sawhenge_tests && /tmp/sawhenge_tests
echo "== engine timing on this machine"
/tmp/sawhenge_tests --bench

echo "== plugin (the first run downloads JUCE and takes a few minutes)"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" ${SAWHENGE_JUCE_PATH:+-DSAWHENGE_JUCE_PATH=$SAWHENGE_JUCE_PATH}
cmake --build build --config Release --parallel

echo
echo "Installed:"
ls -d "$HOME/Library/Audio/Plug-Ins/VST3/Sawhenge.vst3" "$HOME/Library/Audio/Plug-Ins/Components/Sawhenge.component" 2>/dev/null || true
echo "Standalone app: build/Sawhenge_artefacts/Release/Standalone/Sawhenge.app"
echo "If Ableton does not list it, rescan plugins (Settings, Plug-Ins)."
