#!/bin/bash
set -eu
mkdir -p build dist
cd build
if [ ! -f lame.tgz ]; then
 curl -fLSs https://deb.debian.org/debian/pool/main/l/lame/lame_3.100.orig.tar.gz -o lame.tgz
fi
echo 'ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e  lame.tgz' | sha256sum -c -
tar xf lame.tgz
cd lame-3.100
export CC=x86_64-w64-mingw32-gcc-win32
./configure --host=x86_64-w64-mingw32 --disable-frontend --disable-decoder --disable-static --enable-shared --disable-nasm
# Use only the encoder objects. The stock .def references disabled decoder functions.
make -C libmp3lame/vector
objects="VbrTag bitstream encoder fft gain_analysis id3tag lame newmdct presets psymodel quantize quantize_pvt reservoir set_get tables takehiro util vbrquantize version mpglib_interface"
make -C libmp3lame -j4 $(printf '%s.lo ' $objects)
"$CC" -shared -static-libgcc -Wl,--export-all-symbols -s libmp3lame/{,vector/}.libs/*.o -o ../../dist/libmp3lame.dll
