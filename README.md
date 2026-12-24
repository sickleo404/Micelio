# Micelio

**Sintetizzatore ambient generativo per Windows 10 e 11 x64 · Prima versione pubblica 4.0**

Micelio trasforma una rete di radici in uno strumento musicale. Ogni nodo controlla due parametri del suono. Trascina **Delay** verso destra per distanziare le ripetizioni, poi verso l’alto per aumentare l’eco. Avvicinalo a un altro nodo e vedrai le radici unirsi. Gli impulsi luminosi che viaggiano lungo il legame stimolano il nodo di arrivo.

Puoi lasciare evolvere la rete, suonare con la tastiera, trasformare una registrazione in grani o usare le variazioni di un sensore per produrre note. **Per iniziare bastano l’app e un’uscita audio.**

[Scarica l’app Windows](https://github.com/sickleo404/Micelio/releases/download/v4.0/Micelio-4.0-Windows.zip) · [App e plugin VST3](https://github.com/sickleo404/Micelio/releases/download/v4.0/Micelio-4.0-Windows-VST3.zip) · [Sorgenti e verifiche](https://github.com/sickleo404/Micelio/releases/tag/v4.0)

![La rete di Micelio e il grafico di Biodata con le misure simulate del CSV incluso](docs/biodata.png)

## Il primo minuto

1. Estrai lo ZIP e apri **Micelio.exe**. L’app è portatile, funziona offline ed è priva di firma digitale. Parti con il volume basso e premi **Avvia**.
2. In **Ambienti** ascolta *Sottobosco*, poi passa ad *Acqua*. La rete resta al suo posto, così puoi sentire la differenza tra il basso ad arco e quello che scivola fra le note.
3. Clicca su **Tempo** o sulla sua etichetta. In **Radici** leggi i valori X e Y. Sposta il nodo e confronta il risultato con **Rete OFF**, poi riattiva la rete.
4. Sotto le radici premi **Registra**, muovi due nodi e scegli **Fine gesto**. I movimenti si ripetono mentre gli altri nodi restano liberi.
5. Con **File → Salva suono** conserva le impostazioni. Per registrare esattamente ciò che ascolti, usa **REC** in alto e poi **Stop WAV**.

Per esplorare gli esempi scegli **File → Apri suono**. In *Rugiada* un gesto muove il Delay per 16 secondi. In *Licheni* il nodo 7 modifica i grani della Melodia. *Marea* combina onde, batteria e riproduzione al contrario. La cartella **Casuale** contiene altri quattro preset.

## Radici, legami e impulsi

Puoi tenere fino a **10 nodi** nella rete. Con **+ Nodo** scegli uno strumento, un effetto o un parametro. Per riassegnare un nodo selezionalo e premi il nome del parametro in **Radici**. Puoi anche duplicarlo o eliminarlo.

| Nodo | Verso destra · X | Verso l’alto · Y |
| --- | --- | --- |
| Ritmo | Frequenza della pulsazione | Profondità |
| Tempo | Velocità della sequenza | Oscillazione |
| Tono | Posizione stereo | Luminosità |
| Delay | Tempo di ritardo | Quantità di eco |
| Spazio | Larghezza stereo | Riverbero |
| Strumento | Posizione stereo | Volume |
| Grani | Durata | Quantità di grani |
| Dither | Risoluzione in bit | Dither |
| Crisp | Mix | Definizione |

- **Raggio** determina la distanza alla quale due radici si uniscono. Il cerchio tratteggiato appare durante il trascinamento.
- **Crescita** e **Mutazione** regolano il movimento autonomo e la sua variabilità. Disattiva la crescita per lavorare su una disposizione stabile.
- **Energia** regola la forza trasmessa. **Velocità impulso** determina quanto rapidamente l’impulso percorre il legame. Se più nodi controllano lo stesso parametro, Micelio combina le loro posizioni dando più peso a quelli con maggiore energia.
- **Clic destro su un legame** per fissarlo, interromperlo o ripristinare la connessione automatica. Un anello dorato indica un legame fissato.
- **Rete OFF** sospende la modulazione. È utile se un cursore sembra non rispondere. **Ripristina** riporta i cinque nodi iniziali e cancella i legami manuali e i gesti. Salva prima il preset.

## Otto ambienti sonori

**Intensità** dosa il paesaggio sonoro. **Carattere** regola quanto emergono i timbri strumentali tipici dell’ambiente. Puoi cambiare ambiente con le frecce mantenendo nodi, gesti, scala e filtri.

| Ambiente | Cosa ascoltare |
| --- | --- |
| Sottobosco | Basso ad arco, pizzicati di legno e fruscii |
| Foresta notturna | Coppie di battiti gravi, pause e richiami di flauto |
| Caverna | Gong, risonanze di pietra e lunghe code di riverbero |
| Acqua | Basso scorrevole, gocce intonate, marimba e onde |
| Spore | Pizzicati irregolari e nuvole di grani nello spazio stereo |
| Decomposizione | Ance e accordi instabili che perdono definizione in circa 65 secondi. Ferma e riavvia per ripetere la trasformazione |
| Bioluminescenza | Basso campanato e arpeggi di vetro che si alternano fra i canali |
| Abisso | Sub-bassi continui e richiami con variazioni lentissime di intonazione |

## Sintesi e generazione

In **Sintesi** scegli la tonica e la scala condivise dagli strumenti. Sono disponibili pentatonica minore e maggiore, dorica, hirajoshi, lidia, quinte e minore naturale.

- **Macro** raccoglie Densità, Luminosità, Spazio, Movimento, Tensione e Deriva. Per ascoltare una trama più rada, abbassa Densità e allunga le pause della Melodia.
- **Generazione** permette di tenere fissa l’armonia o scegliere fra tre progressioni, con accordi da 8 a 90 secondi. Puoi regolare BPM, entrata graduale, deriva casuale e oscillazioni lente da 10 a 240 secondi.
- **Seme → Nuovo** cambia le scelte casuali del generatore mantenendo le impostazioni. Gesti, sensori e tempo della DAW possono influenzare il risultato.
- **Casuale** combina strumenti, ambiente, ritmi, rete ed effetti. La freccia accanto al dado recupera fino a otto configurazioni precedenti nella sessione.

## Mixer e 11 voci

Scegli una voce dal menu del **Mixer**. Ogni voce funziona anche senza un nodo dedicato. **Attivo** abilita lo strumento, **Muto** lo silenzia e **Solo** isola una o più voci. Regola Volume, Pan e Invio FX per decidere quanto suono inviare agli effetti comuni.

| Voce | Controlli e comportamento |
| --- | --- |
| Drone | Tonica continua, quinta, scordatura e filtro |
| Sub / basso | Ottava, durata e rarità delle note gravi |
| Pad | Accordi, disposizione delle note, attacco, rilascio e brillantezza |
| Melodia | Motivi di otto note, piccoli intervalli, estensione, densità e pause |
| Arpeggio | Pattern, velocità, passi, riempimento e probabilità dei colpi |
| Campane | Rarità, decadimento e posizione stereo casuale |
| Texture | Rumore, crepitii del vinile, fruscio di nastro e grani intonati |
| Natura | Pioggia, vento, mare, uccelli e fuoco |
| Eventi FX | Swell, Riser e Reverse. Reverse legge al contrario gli ultimi secondi delle altre voci |
| Batteria | Kick, rim e shaker con ritmi euclidei, swing, probabilità e variazioni di esecuzione |
| Note manuali | Tasti A–L, note MIDI del VST3, campione importato ed eventi di Biodata |

**Ciclo e movimento** regola entrate, uscite e modulazioni di ogni voce. Prova cicli di 17, 23 e 31 secondi su tre strumenti. Le sovrapposizioni cambieranno a ogni giro. **Loop audio** cattura un ciclo prima dei filtri, così puoi continuare a modificare il timbro mentre si ripete.

## Filtri, Lab ed effetti condivisi

Il segnale di una voce attraversa **Filtri → Lab → Mixer**. Dal Mixer puoi inviarne una parte agli **FX** comuni. Compressore e limiter agiscono sull’uscita stereo.

In **Filtri** seleziona la voce e regola quantità, durata, densità e dispersione dei grani. **Bit** riduce la risoluzione, **Dither** aggiunge rumore alla quantizzazione, **Crisp** regola la definizione e **Mix** dosa il risultato. Per provare, applica il filtro al Pad e lascia il basso pulito.

In **Lab** accendi un effetto con il pallino, clicca il nome per aprire i controlli e trascinalo per cambiare l’ordine sulla voce selezionata.

| Effetto | Funzione |
| --- | --- |
| Granular Freeze | Sospende un frammento in grani. Attivalo durante una nota e usa Nuovo frammento per ricatturare |
| Tape Decay | Deteriora progressivamente il suono come un nastro usurato |
| Wow & Flutter | Combina oscillazioni lente e rapide dell’intonazione |
| Spectral Blur | Prolunga e diffonde le componenti dello spettro |
| Reverse Delay | Ripete il segnale al contrario |
| Resonator | Simula risonanze di legno, pietra, vetro o metallo |
| Microloop | Ripete e modifica frammenti da 32 a 600 ms |

Gli **FX** comuni comprendono riverbero lungo, Delay con feedback limitato, Shimmer all’ottava, Chorus, Filtro e Nastro. Per sentire più riverbero su una singola voce, alza il suo **Invio FX** nel Mixer.

## Campioni · suonare una registrazione

![Pannello Campioni con i controlli granulari](docs/campioni.png)

1. Apri **Campioni → Importa WAV**. Scegli un file mono o stereo fino a 60 secondi e 48 MiB. Micelio accetta PCM 8, 16, 24 o 32 bit e float 32 bit, da 8 a 192 kHz.
2. Premi **Avvia**. In modalità **Automatico** la linea ambra indica il punto di lettura. Con una velocità pari a zero i grani vengono prelevati dalla stessa zona.
3. Passa a **Solo tasti** per attivare i grani con A–L, Biodata o il MIDI del plugin. La nota MIDI 60 corrisponde alla velocità originale del campione.
4. Per isolare la registrazione scegli **Mixer → Note manuali → Solo**. Questa voce ospita anche i filtri e la catena Lab del WAV.

| Nodo del campionatore | Asse X | Asse Y |
| --- | --- | --- |
| Lettura WAV | Posizione di partenza | Velocità di scansione da 0 a 4× |
| Grani WAV | Durata da 30 a 1.000 ms | Intonazione da −24 a +24 semitoni |
| Verso WAV | Lettura avanti o inversa | Probabilità dei grani automatici |

## Biodata · trasformare misure in note

Micelio riceve valori digitali da un’interfaccia di misura esterna. Il grafico mostra il livello normalizzato. Quando la variazione supera la soglia e trascorre l’intervallo minimo, Micelio attiva una nota nella scala scelta. Con un WAV attivo, lo stesso evento suona un grano.

| Sorgente | Come collegarla |
| --- | --- |
| CSV di esempio | **Biodata → Ingresso sensore → Misure CSV → Importa misure CSV**. Scegli il file incluso `Esempio.csv` e premi **Avvia** |
| MIDI CC | Scegli la porta e il controller da 0 a 127. Il valore iniziale è CC 1. Micelio ascolta tutti i canali |
| Seriale USB | Imposta baud e fondo scala, poi scegli la porta COM. Usa 8N1 e un numero per riga con punto decimale, ad esempio `0.27` sulla scala 0–1 |

Imposta **Minimo** e **Massimo** per adattare la lettura al sensore. Aumenta **Sensibilità** per rilevare variazioni più piccole. Riduci **Intervallo** per consentire eventi più ravvicinati. **Intensità** regola la dinamica delle note.

Per pilotare un sintetizzatore scegli **Uscita MIDI** e imposta il ricevitore sul canale 1 con pitch bend di ±2 semitoni. La linea è monofonica. Per salvare gli eventi premi **Registra MIDI → Fine MIDI → Esporta .mid** prima di chiudere la finestra.

## Accordatura

In [Accordatura](docs/accordatura.png) puoi variare il La4 da 400 a 480 Hz e dividere l’ottava in 5–53 parti uguali, indicate con la sigla EDO. Ogni nota della scala si aggancia al grado più vicino. Con 24 divisioni i semitoni sono già sulla griglia. Per sentire un quarto di tono, seleziona una nota e imposta **Scarto** a **+50 cent**. Puoi personalizzare tutte le dodici note.

## Gesti, preset e registrazioni

| Vuoi conservare… | Usa |
| --- | --- |
| Il movimento dei nodi | **Registra** sotto la rete, poi **Fine gesto**. Il loop dura fino a 60 secondi e lascia liberi i nodi che non hai mosso |
| La configurazione dello strumento | **File → Salva suono** crea un file `.micelio` con rete, gesti, effetti, dati CSV e WAV importato |
| Il suono esatto della sessione | **REC → Stop WAV** nell’app registra un WAV stereo a 24 bit. Nel plugin registra la traccia nella DAW |
| Gli eventi del sensore | **Registra MIDI** in Biodata, poi esporta il file MIDI di tipo 0 |

**Prima di condividere un preset**, ricorda che include il WAV completo e i suoi metadati anche se il campione è spento. Per escluderlo usa **Rimuovi** e salva una copia. I loop audio temporanei vengono acquisiti di nuovo alla riapertura.

## Windows, VST3 e assistenza

- **Schermo intero** nell’app con F11. Esc ripristina la finestra.
- **Cuffie USB**. Se senti interruzioni, prova **Audio → Stabile 120 ms**, poi **Extra 240 ms**. Se cambi dispositivo, scegli **Riapri uscita predefinita**.
- **VST3**. Chiudi la DAW, copia la cartella intera `Micelio.vst3` in `C:\Program Files\Common Files\VST3` e ripeti la scansione degli strumenti. Attiva **DAW** per seguire il trasporto. Tieni aperto l’editor per i sensori e l’uscita MIDI Windows.
- **Verifiche**. App e plugin sono stati provati sotto Wine a 44,1, 48 e 96 kHz. Restano da verificare Windows nativo, le diverse DAW e i dispositivi fisici MIDI e seriali.

Per segnalare un problema apri una [Issue](https://github.com/sickleo404/Micelio/issues/new/choose). Indica versione, sistema operativo, dispositivo audio e passaggi per riprodurlo. Evita dati personali e registrazioni private.

[Manuale](LEGGIMI.txt) · [Versioni pubbliche](CHANGELOG.md) · [Compilazione e test](COMPILAZIONE.md) · [Licenze delle dipendenze](dist/Licenze) · [Licenza VST3](pluginterfaces/LICENSE.txt)
