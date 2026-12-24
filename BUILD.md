# Build Micelio for Windows x64

Use Linux with C++17, Python 3, MinGW-w64 and windres. On Debian install g++-mingw-w64-x86-64-win32 and binutils-mingw-w64-x86-64. Override CXX to select another compatible compiler. The project uses Win32, GDI+, WASAPI and WaveOut. The included Steinberg VST3 interfaces are MIT licensed. See dist/Licenses for attribution.

```bash
bash build.sh
bash build.sh test
python3 make_zips.py
```

The first command builds dist/Micelio.exe and the Micelio.vst3 bundle. Pass exe or vst to build one target. Packaging writes three archives and SHA-256 hashes to download. Install the entire plugin folder.

## Regression tests

```bash
mkdir -p build
for test in testfield testlab testdice testeco studiotest check; do
  g++ -O3 -std=c++17 "src/$test.cpp" -o "build/$test" && "build/$test" || exit 1
done
x86_64-w64-mingw32-g++-win32 -std=c++17 -I. -static src/smoke.cpp -lole32 -o build/host.exe
x86_64-w64-mingw32-g++-win32 -std=c++17 -static src/launch.cpp -o build/launch.exe
```

With a display and audio output, run test.exe in Windows or Wine from a writable folder two levels below the repository root. Run again with field, lab, dice and studio individually. These exercise sampling, CSV, tuning, effect order, randomization and mixer controls. Run launch.exe from the extracted application folder with other instances closed. Pass the inner Micelio.vst3 binary path to host.exe. Test real MIDI and serial devices and native DAW operation separately.

## State compatibility

The 822 parameters retain IDs 0–781 from 3.5. Network destinations are separate from legacy normalized values. The seven-effect order uses indices 0–5039. A length-prefixed WAV follows the fixed state when present. Older files are identified by version and length. Keep backups before migrating projects. Audio loops are rebuilt at playback and can use around 80 MB per instance. Control updates run every 32 samples.
