# Micelio 4.0

Sintetizzatore ambient per Windows 10 e 11 x64. Muovi i nodi per modulare il suono, avvicinali per creare connessioni e registra i movimenti per ripeterli in loop. Puoi usare registrazioni WAV, misure CSV o un sensore MIDI o seriale.

**[Scarica Micelio per Windows](release/Micelio-4.0-Windows.zip?raw=1)** · [EXE e plugin VST3](release/Micelio-4.0-Windows-VST3.zip?raw=1) · [Sorgenti](release/Micelio-4.0-Sorgenti.zip?raw=1) · [SHA-256](release/SHA256.txt)

![Micelio con il grafico Biodata alimentato da misure simulate](docs/biodata.png)

## Primo ascolto

1. Estrai tutto lo ZIP. Apri **Micelio.exe**, abbassa il volume e premi **Avvia**. L’app è portatile e priva di firma digitale.
2. Scegli un ambiente o premi **Casuale**. Trascina un nodo e osserva nella scheda **Radici** cosa controllano i suoi due assi.
3. Per provare Biodata senza sensore, vai in **Biodata → Ingresso sensore → Misure CSV → Importa misure CSV**. Apri `Esempio.csv` dalla cartella estratta.
4. Usa **File → Salva suono** per conservare le impostazioni. **REC** registra l’audio in WAV. **Registra MIDI** cattura gli eventi di Biodata.

## Cosa cambia nella 4.0

| Pannello | Prova subito |
| --- | --- |
| [Campioni](docs/campioni.png) | Importa un WAV di massimo 60 secondi e 48 MiB. Aggiungi un nodo **Grani WAV** per cambiare durata e intonazione. |
| Biodata | Regola **Sensibilità** e **Intervallo**. Per isolare gli eventi scegli **Mixer → Note manuali → Solo**. |
| [Accordatura](docs/accordatura.png) | Seleziona una nota e imposta lo scarto a +50 cent per alzarla di un quarto di tono. |

**Prima di condividere un preset**, ricorda che il file incorpora la registrazione WAV completa e i suoi metadati anche se il campione è spento. Usa **Rimuovi** e salva una copia per escluderlo.

[Guida completa](LEGGIMI.txt) · [Novità e correzioni](CHANGELOG.md) · [Compilazione e test](COMPILAZIONE.md) · [Pubblicare una versione](docs/Pubblicazione.md)

## Compatibilità e segnalazioni

Salva i vecchi preset con un nuovo nome. Le versioni 3.x non leggono i file salvati con la 4.0. Il VST3 usa il canale Note manuali per il campione. Tieni aperto l’editor per i sensori e le porte MIDI Windows.

Per segnalare un problema apri una **Issue** indicando versione di Micelio, Windows, EXE o VST3, dispositivo e passaggi per riprodurlo. Evita registrazioni private, dati personali e percorsi contenenti il tuo nome.

Le licenze delle dipendenze si trovano in [dist/Licenze](dist/Licenze) e [pluginterfaces](pluginterfaces/LICENSE.txt).
