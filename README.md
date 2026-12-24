# Micelio

Micelio is a generative ambient synthesizer for Windows x64, available as a portable app and a VST3 instrument. You play it by moving nodes on a living network. A single gesture can change the pulse of a bass line, stretch a delay or scan through a field recording. Leave the network growing to hear the sound evolve on its own.

**[Download the Windows app](https://github.com/sickleo404/Micelio/releases/download/v4.3.0/Micelio-4.3.0-Windows.zip)** · **[App and VST3](https://github.com/sickleo404/Micelio/releases/download/v4.3.0/Micelio-4.3.0-Windows-VST3.zip)** · [All releases and checksums](https://github.com/sickleo404/Micelio/releases)

![Biodata readings alongside the live network in Micelio](docs/biodata.png)

## Your first minute

1. Extract the entire ZIP to a writable folder. Open **Micelio.exe**, start with a low volume and press **Start**. You can play without a sensor, MIDI controller or sample.
2. Open **Habitats**, select **Water** and raise **Intensity**. Move **Delay** slowly in each direction and listen for changes in the echoes.
3. Bring it close to **Space**. Watch the link form and follow the pulses between the two nodes. Right-click the link to lock it, then separate the nodes.
4. Under **Gestures**, press **Record**, move one node, then press **End gesture**. Enable **Loop**. You can still play the other nodes by hand.
5. Choose **File → Save preset** to keep your setup. Use **REC** in the top bar to record audio instead.

Try **File → Open preset**. In **Dew**, a 16-second gesture moves the delay. In **Lichens**, node 7 changes the melody's grains. **Tide** combines waves, drums and reverse playback. The **Random** folder contains four more examples.

## Playing the keyboard

![The 88-key keyboard and performance controls](docs/keyboard.png)

In the Windows app, drag a window edge to resize, maximize it or press **F11**. The interface redraws at the available pixel resolution and keeps its proportions. The 88-key keyboard appears in full screen, when maximized or with at least 1160 × 800 pixels inside the window. Smaller windows and the plugin retain the nine scale pads.

- Click a white or black key from A0 through C8. Hold the mouse button and slide across the keyboard to play a run.
- Hold several **A–L** keys for a chord. Letter markers show the current scale mapping. The **Octave** buttons transpose the letter keys by up to two octaves either way.
- Enable **Sustain** to hold released notes. Switch it off to let them fade. Leaving the window releases the keys and pedal.
- Drag **Attack**, **Release** or **Velocity** up or down, or use the mouse wheel. Attack shapes the next note, Release sets the fade after lifting the key and Velocity sets the strength of new notes. Imported WAV grains retain their own duration envelope.
- These are live session controls. To balance this instrument against the rest of the mix, select **Manual notes** in Mixer.

## Playing the roots

Click a node to open its controls. Its position controls two values. Move horizontally to change X and vertically to change Y. Use **+ Node** to add a destination, or duplicate, reassign or delete a selected node. The network holds up to ten nodes.

- **Net ON** enables network modulation. Toggle it to hear the underlying sound.
- **Radius** sets the distance at which roots connect. A dashed circle shows the reach while you drag. Right-click a link to lock it, block it or return to automatic linking by distance.
- **Growth** lets nodes drift. Turn it off to hold the layout steady. **Growth rate** sets the pace and **Mutation** varies the movement.
- **Energy** controls pulse strength. **Pulse speed** sets how quickly impulses travel.
- **Random** generates a different setup across the sound and network while keeping Lab settings. The adjacent undo arrow recalls up to eight previous setups. Save a favorite before closing the window.

## Spatial audio

![The two-icon tool rail, listener, numbered sources and individual orbit switches](docs/spatial.png)

Press **Start** and click the **head profile** on the left of the roots. The map opens with the listener facing **FRONT**. Try headphones. The spatial engine works on a stereo output using left/right level and timing differences, softer high frequencies behind the listener and short reflections.

- **Place a source.** Drag a numbered dot around the listener. Move it inward for a closer sound, outward for less direct volume and a little more room. Dragging pauses that orbit until release.
- **Move one source at a time.** Use the **Orbit** switch beside each source. Select its dot or row to change the period in seconds and direction. Orbits run during playback. **Reset orbit** restores one node and **Reset space** restores the whole map.
- **Choose the sound.** Each dot shares its number and color with a root node. **Audio source** is the mixer voice that moves. In Auto, instrument and per-channel effect nodes follow their voice, WAV nodes use Manual notes and global controls such as Rhythm use a voice based on their slot. Pick a different voice to override this without reassigning the root. If a voice is silent, check its power, mute and solo settings in Mixer. Stereo mode averages the positions of nodes assigned to one voice. Native object mode routes them independently.
- **Switch tools.** Click the roots icon to return. Add, duplicate or delete a node in either view. Its root position, links and gesture tape stay independent of spatial movement. A small green light on the rail means spatial audio is enabled. Choose **Spatial OFF** in the map for the original mix.
- **Save your setup.** Presets and VST3 state store source assignments, angles, distances and motion. Earlier presets open with spatial audio off. After opening the map, save a new copy for Micelio 4.2.0 or later if you also use an older version.

### Windows Spatial Sound in Micelio.exe

The optional **Windows Spatial Sound** output uses the renderer selected by Windows. The app does not install a DTS codec, change the default device or select a system renderer on your behalf.

1. In **Windows Settings → System → Sound**, choose the default playback device. Enable **Windows Sonic for Headphones** or **DTS Headphone:X** in its spatial sound settings. DTS requires compatible software and a license. Avoid adding another virtual surround processor to the same output.
2. In the standalone app select **Audio → Windows Spatial Sound · Sonic / DTS** for this session. This restarts the output. Stop recording before switching.
3. Open the head icon and enable **Spatial ON**. Press **Start** and check the number of active objects. Try a single audible voice with one orbit, then add a second node assigned to the same voice. Both positions now reach Windows separately when enough objects are available.
4. If you see **Stereo fallback**, check your Windows output, then choose **Audio → Reopen default output**. Do the same if the device or renderer changes during playback. Choose **Stable** to return to regular stereo.

Windows controls the native stream buffer. Each mapped node uses one mono object, up to ten. Nodes sharing a voice split its level. Unassigned voices, effects and voices without available objects stay in the front stereo bed. The object count indicates allocated positions, not how many voices are audible. Native output runs at 48 kHz. The VST3 remains a stereo instrument routed through its host. REC saves a stereo fold-down before Windows processing, without the DTS or Sonic headphone rendering.

The native endpoint is experimental. Routing tests and the fallback path do not measure localization on a physical headset.

## Eight habitats

Select a base sound and a habitat. **Intensity** blends in the habitat. **Character** controls how strongly its distinctive instruments shape the sound.

| Habitat | What to listen for |
| --- | --- |
| Forest Floor | Warm strings and plucked wood |
| Night Forest | Paired beats and distant flute calls |
| Cave | Deep gongs with long resonances |
| Water | Sliding bass and cascading drops |
| Spores | Soft plucks and suspended grains |
| Decay | Reeds and chords gradually losing definition over about 65 seconds. Stop and restart to repeat the process |
| Bioluminescence | Glassy arpeggios and bright bells |
| Abyss | Continuous sub-bass and distant calls |

## Synth and generation

Choose a root and a scale shared by the pitched voices. Try major or minor pentatonic, Dorian, Hirajoshi, Lydian, fifths or natural minor. Keep the harmony fixed or select one of three progressions. Set the chord length between 8 and 90 seconds.

Use **Density** for activity, **Brightness** for tone, **Space** for ambience, **Motion** for modulation and **Tension** for harmonic color. Open **Generation** to adjust BPM, global fade-in, random walk and the slow LFO period from 10 to 240 seconds. **Seed → New** varies the generator's choices while keeping your settings. Live input, gestures and DAW timing can affect the result.

## Mixer and eleven voices

Select a voice and expand its controls. Switch it on or off, set volume, pan and FX send, or use **Mute** and **Solo** to compare parts.

| Voice | Controls and sources |
| --- | --- |
| Drone | Root, fifth, detuning and tone |
| Sub / bass | Octave, note duration and rarity |
| Pad | Chord voicing, attack, release and brightness |
| Melody | Range, density, rests and repeating motifs |
| Arpeggio | Pattern, speed and sequence length |
| Bells | Rarity, decay and random pan |
| Texture | Noise, vinyl, tape and grains |
| Nature | Rain, wind, sea, birds and fire |
| FX events | Swells, risers and reversed sounds with probability and minimum interval |
| Drums | Kick, rim and shaker with swing and humanization |
| Manual notes | On-screen keys, A–L, VST3 MIDI notes, WAV samples and Biodata events |

For Euclidean rhythms, set the number of steps and pulses, then reduce probability to skip some hits. **Cycle and motion** shapes the individual entrances, fades and modulation. Try periods of 17, 23 and 31 seconds on three voices to make their overlap change. **Audio loop** captures a cycle before filtering. The captured audio is rebuilt on playback.

## Filters, Lab and shared FX

Each voice passes through **Filters → Lab → Mixer**. Select a voice from the Filters menu. A dot marks active processing. Adjust grain duration, density and scatter, lower bit depth, add dither and use Crisp to define edges. Bring the original back with Mix.

In **Lab**, choose a voice and drag effects to change their order. Each voice has its own chain.

| Effect | What it does |
| --- | --- |
| Granular Freeze | Holds a fragment as overlapping grains. Use New fragment to capture again |
| Tape Decay | Adds wear and dropouts over time |
| Wow & Flutter | Combines slow and rapid pitch fluctuations |
| Spectral Blur | Spreads energy across neighboring frequencies |
| Reverse Delay | Plays echoes backwards |
| Resonator | Colors the signal with wood, stone, glass or metal resonances |
| Microloop | Repeats a short fragment with variation on each pass |

Raise **FX send** in Mixer to feed the shared effects. Adjust reverb, shimmer, delay, chorus, filtering and tape drive in **FX**. The compressor and limiter act on the stereo master.

## Samples

![WAV playback and grain controls](docs/samples.png)

1. Choose **Samples → Import WAV**. Use mono or stereo WAV up to 60 seconds and 48 MiB, from 8 to 192 kHz. Supported encodings are 8-, 16-, 24- and 32-bit PCM and 32-bit float.
2. Enable the sample and press **Start**. Solo **Manual notes** in Mixer to hear the sample in isolation. Set the playback direction and grain probability.
3. Select **Keys only** to trigger grains with A–L, Biodata or VST3 MIDI. MIDI note 60 plays at the original rate.
4. Assign a node to one of the following targets and record a slow gesture.

| Target | Horizontal movement | Vertical movement |
| --- | --- | --- |
| WAV scan | Read position | Speed from 0 to 4× |
| WAV grains | Duration from 30 to 1,000 ms | Pitch from −24 to +24 semitones |
| WAV direction | Forward or reverse | Automatic grain probability |

The imported WAV travels inside the preset. Check that you have permission to share the recording before distributing your preset.

## Biodata

Biodata maps changing readings to notes. Watch the trace, adjust **Minimum** and **Maximum** to the useful range, then use **Sensitivity** and **Interval** to control how often changes trigger events. **Intensity** adjusts their strength.

- **Simulated network** provides a signal without hardware.
- **CSV** — Open **Biodata → Sensor input → CSV data… → Import CSV data…**, select **Example.csv** and press **Start**. Your own file can be up to 16 MB. Put at least four varying numeric readings in its last column.
- **MIDI CC** — Select a port and a controller from 0 to 127. The default is CC 1 on all channels.
- **Serial** — Match the baud rate and range, then select the COM port. Use 8N1 with one decimal number per line, such as 0.27 for a 0–1 range.

To drive another synth, choose **MIDI output**. Set the receiver to channel 1 with a pitch bend range of ±2 semitones. The output is monophonic. Use **Record MIDI → End MIDI → Export .mid** before closing the window to save a type 0 MIDI file.

## Tuning

![Equal divisions of the octave and individual pitch offsets](docs/tuning.png)

Set A4 between 400 and 480 Hz. Choose 5 to 53 equal divisions of the octave (EDO). Scale notes snap to the nearest grid point. Fine-tune individual notes by up to 100 cents in either direction. Start with 12 EDO and A4 at 440 Hz for standard equal temperament.

## Saving and recording

- **Gestures → Record** captures up to 60 seconds of node movements.
- **File → Save preset** stores the network, gestures, effects, imported CSV data and WAV in a .micelio file. Keep a backup when resaving older files.
- **REC** starts capturing the standalone stereo mix immediately. Press the same button again to stop. Select a folder, a filename and either **WAV** (24-bit at the output rate) or **MP3** (320 kbps). Cancel keeps the take available under **Save…**. Save it before starting a new take. A temporary WAV needs about 1 GB per hour at 48 kHz. Stop before the 4 GB WAV limit. Keep **libmp3lame.dll** next to the executable. MP3 export uses [LAME 3.100](https://lame.sourceforge.io/) under the LGPL. See Licenses/LAME.txt and the Sources ZIP for the license and corresponding source.
- **Record MIDI** captures the Biodata note stream separately.

## Windows and VST3

Press **F11** to toggle full screen or **Esc** to leave it. If you hear crackles, try **Audio → Stable** (120 ms), then **Extra** (240 ms). Reopen the default output after switching devices. WaveOut is available for compatibility.

For the VST3 instrument, close your DAW, copy the entire **Micelio.vst3** folder to `C:\Program Files\Common Files\VST3` and rescan instruments. Enable **DAW** to follow the host transport. Keep the editor open for sensors and Windows MIDI output.

[Build instructions](BUILD.md) · [Release history](CHANGELOG.md) · [Report a problem](https://github.com/sickleo404/Micelio/issues/new/choose)

Compatibility testing uses Wine and a test host. Native Windows, individual DAWs and physical MIDI, USB audio and serial devices need separate testing.
