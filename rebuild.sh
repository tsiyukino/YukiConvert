#!/bin/bash
cd build
rm -rf *
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release
echo "Build complete! Running windeployqt..."
windeployqt YukiConvert.exe --release --no-translations
echo "Executable size:"
ls -lh YukiConvert.exe
