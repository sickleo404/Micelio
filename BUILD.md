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
for test in testfield testlab testspace testobjects testdice testeco studiotest check; do
  g++ -O3 -std=c++17 "src/$test.cpp" -o "build/$test" && "build/$test" || exit 1
done
x86_64-w64-mingw32-g++-win32 -std=c++17 -I. -static src/smoke.cpp -lole32 -o build/host.exe
x86_64-w64-mingw32-g++-win32 -std=c++17 -static src/launch.cpp -o build/launch.exe
```

With a display and audio output, run test.exe in Windows or Wine from a writable folder two levels below the repository root. Run again with field, lab, space, dice and studio individually. These exercise sampling, CSV, tuning, effect order, randomization and mixer controls. Run launch.exe from the extracted application folder with other instances closed. Pass the inner Micelio.vst3 binary path to host.exe. Test real MIDI and serial devices and native DAW operation separately.

## State compatibility

The 822 parameters retain IDs 0–781 from 3.5. Network destinations are separate from legacy normalized values. The seven-effect order uses indices 0–5039. A length-prefixed WAV follows the fixed state when present. Older files are identified by version and length. Keep backups before migrating projects. Audio loops are rebuilt at playback and can use around 80 MB per instance. Control updates run every 32 samples.

## MP3 support and playback window tests

Run `bash build-mp3.sh` before packaging. The Sources ZIP includes the unmodified LAME 3.100 source in build/lame.tgz. A Git checkout fetches the same archive with curl and verifies the SHA-256 digest. The script uses GNU Make and the MinGW-w64 C compiler to build a replaceable encoder DLL. Keep the DLL alongside Micelio.exe. The executable can still export WAV without it.

Build src/testflow.cpp using the same options as src/testwin.cpp. Run it in a writable directory with the encoder DLL, a working output device and no other Micelio windows. It checks F11, restoration, the 88-key layout, small and 4K surfaces, cancellation of the save dialog, both export formats and Unicode paths.

## Spatial state

Spatial banks use tags 0x4243494d and 0x4343494d (with WAV). The original fixed state is followed by 88 bytes of spatial settings and then the optional length-prefixed WAV. Unvisited maps use the original bank format. No automation IDs were reassigned. The spatial DSP test checks directional levels, distance, reflections, bypass and malformed state. The Windows space test checks both tools and shared nodes.

## Windows Spatial Sound

Use MinGW-w64 with spatialaudioclient.h. Run testobjects for object routing and fold-down. On native Windows, run test.exe endpoint with spatial sound off and again with Sonic and DTS enabled separately. Expect stereo fallback (-1) with no spatial support and up to five active objects in the initial scene with a renderer. Check movement, resets, changing devices and the recording fold-down by ear. The API path is experimental pending native hardware testing.
