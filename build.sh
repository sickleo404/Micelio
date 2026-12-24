#!/bin/bash
set -eu
mkdir -p build dist/Micelio.vst3/Contents/x86_64-win
CXX=${CXX:-x86_64-w64-mingw32-g++-win32}
flags="-I. -O3 -std=c++17 -DUNICODE -D_UNICODE -static -s"
libs="build/app.o -lgdiplus -lgdi32 -lcomdlg32 -lole32 -lwinmm -lavrt"
x86_64-w64-mingw32-windres -Isrc src/app.rc build/app.o
if [ "${1:-}" = test ];then
 $CXX $flags src/testwin.cpp $libs -o build/test.exe
 exit
fi
if [ "${1:-}" != vst ];then $CXX $flags -mwindows -municode src/standalone.cpp $libs -o dist/Micelio.exe;fi
if [ "${1:-}" != exe ];then $CXX $flags -shared src/plugin.cpp $libs -o dist/Micelio.vst3/Contents/x86_64-win/Micelio.vst3;fi
