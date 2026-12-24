## Micelio 4.3.0 — Windows Spatial Sound

The standalone app can now send individual moving audio objects to the Windows spatial renderer. Nodes sharing a source keep separate positions when Windows provides enough objects. Other voices and shared effects use the front stereo bed.

### Set up headphones
1. In Windows Settings → System → Sound, choose your default output and enable **Windows Sonic for Headphones** or **DTS Headphone:X** under Spatial sound. DTS requires a compatible installation and license.
2. Launch Micelio.exe and select **Audio → Windows Spatial Sound · Sonic / DTS**.
3. Press **Start**, open the head icon and turn on **Spatial ON**. Check the active object count. Start with one audible voice and one orbit.

If activation fails, the app reports stereo fallback. After changing devices or renderers, choose **Audio → Reopen default output**. The app does not change Windows settings. The VST3 and WAV/MP3 exports remain stereo.

This is an experimental Windows output path. Routing and stereo fallback were tested in development. Live Windows Sonic and DTS playback still require validation on native Windows.

[Full guide](https://github.com/sickleo404/Micelio/blob/v4.3.0/README.md)
