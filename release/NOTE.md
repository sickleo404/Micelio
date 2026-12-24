## Micelio 4.0 · Campioni e Biodata

Per Windows 10 e 11 x64. Scarica **Micelio-4.0-Windows.zip** per l’app portatile oppure **Micelio-4.0-Windows-VST3.zip** per avere anche il plugin. I sorgenti sono disponibili separatamente.

### Novità

- Campionatore WAV mono e stereo con tre nuovi tipi di nodo per sei parametri.
- Ingresso MIDI CC e seriale, grafico in tempo reale, registrazione ed esportazione degli eventi in formato MIDI.
- Accordatura da 5 a 53 divisioni per ottava, riferimento da 400 a 480 Hz e regolazione delle singole note.

### Correzioni e compatibilità

Una breve dissolvenza attenua le discontinuità quando il campione torna all’inizio. Il caricamento rifiuta i WAV troncati e conserva il campione corrente quando l’importazione fallisce. La 4.0 mantiene gli ID dei 782 parametri precedenti e arriva a 822. Salva i preset con un nuovo nome per continuare a usarne gli originali nella 3.x.

### Come iniziare

Estrai lo ZIP, apri Micelio.exe e premi Avvia a volume basso. In Campioni scegli Importa WAV e poi + Nodo. Per provare Biodata senza hardware apri Ingresso sensore → Misure CSV → Importa misure CSV e scegli Esempio.csv.

### Verifiche e limiti

Test sotto Wine a 44,1, 48 e 96 kHz. Restano da verificare Windows nativo, le DAW e i dispositivi fisici MIDI e seriali. L’eseguibile è privo di firma digitale. Il WAV importato viene incorporato nei nuovi preset.
