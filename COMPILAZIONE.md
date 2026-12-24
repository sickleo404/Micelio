# Micelio 4.0 per Windows x64

## Verifiche 4.0

Gli ID da 0 a 781 rimangono invariati. Sono presenti 822 parametri. Il WAV opzionale viene scritto dopo lo stato a dimensione fissa con la propria lunghezza. I vecchi preset sono riconosciuti per versione e lunghezza.

Usa `g++ -std=c++17 -O3 src/testfield.cpp -o build/testfield && build/testfield` per verificare il caricamento WAV, la modulazione dei grani e la compatibilità 3.5. Con `bash build.sh test` e `test.exe field` verifica i tre pannelli. I dispositivi MIDI CC e seriali reali richiedono un collaudo con l'hardware di destinazione.

## Verifiche 3.5.1

Per provare F11, i controlli scalati e i percorsi Unicode lunghi, compila anche `src/testflow.cpp` con le stesse opzioni usate per `src/testwin.cpp`. Esegui in una cartella temporanea scrivibile. Il test salva uno screenshot e crea una cartella con preset, CSV e WAV di prova.

## Laboratorio sonoro

I parametri della 3.2.1 occupano ancora gli ID da 0 a 375. La 3.5 aggiunge parametri per le catene Lab e i nodi per un totale di 782. Le impostazioni della catena usano un indice tra 0 e 5039 per codificare l'ordine dei sette effetti. Il formato di stato 3.5 è nuovo e legge anche i formati precedenti.

Dopo aver creato la cartella build, eseguire il test nativo con `g++ -std=c++17 -O3 src/testlab.cpp -o build/testlab && build/testlab`. Per l'interfaccia usare `bash build.sh test` e avviare `test.exe lab` in Windows o Wine. Le prove includono il trascinamento, i nodi e la ricattura dei grani.

## Generazione di preset

Il pulsante Casuale usa `src/randomize.h`. Il generatore esclude le combinazioni troppo simili allo stato corrente. Le scelte riguardano il suono effettivo e la rete, conservando le impostazioni del Lab. I comandi della cronologia sono locali alla finestra. Si possono ripristinare fino a otto configurazioni.

```bash
mkdir -p build
g++ -std=c++17 -O3 src/testdice.cpp -o build/testdice
build/testdice
build/testdice demo
```

Il test esegue 10.000 cambi consecutivi, verifica i dati protetti e la cronologia, poi genera audio a 44,1, 48 e 96 kHz con cambi rapidi. La modalità demo usa una sequenza ripetibile e salva quattro file Casuale-*.micelio in build e 48 s di PCM stereo float32 a 48 kHz in build/casuale.raw. I quattro file inclusi in dist/Casuale derivano da questo test. Il comando Windows `test.exe dice` verifica il pulsante, l'annullamento, l'uso con la rete spenta e la protezione dei gesti in registrazione.

## Dipendenze

Il codice usa C++17, Win32, GDI+, WASAPI e WaveOut. Le interfacce VST3 di Steinberg sono incluse nella cartella pluginterfaces con la licenza MIT. Le altre attribuzioni si trovano in dist/Licenze.

## Compilazione da Linux

Ambiente provato con GCC MinGW-w64 a 64 bit, variante win32, e windres. Su Debian i pacchetti sono g++-mingw-w64-x86-64-win32 e binutils-mingw-w64-x86-64. Il compilatore C++ si può impostare tramite CXX.

```bash
bash build.sh
```

I risultati si trovano in dist/Micelio.exe e dist/Micelio.vst3/Contents/x86_64-win/Micelio.vst3. Copiare l'intero bundle .vst3 per l'installazione. Gli argomenti exe e vst compilano un solo target.

## Verifiche

```bash
mkdir -p build
g++ -std=c++17 -O3 src/check.cpp -o build/check
build/check
g++ -std=c++17 -O3 src/testeco.cpp -o build/testeco
build/testeco build
bash build.sh test
x86_64-w64-mingw32-g++-win32 -std=c++17 -I. -static src/smoke.cpp -lole32 -o build/host.exe
x86_64-w64-mingw32-g++-win32 -std=c++17 -static src/launch.cpp -o build/launch.exe
```

Eseguire test.exe e host.exe da build in Windows o tramite Wine con display e uscita audio. Il test grafico salva immagini e app.wav in quella cartella. Passando movie a test.exe si ottengono 360 fotogrammi BGRA da 1160 × 710 pixel a 30 fps e un flusso stereo float a 48 kHz. Servono circa 1,2 GB liberi. Il test launch.exe va eseguito dalla cartella che contiene Micelio.exe con le altre istanze chiuse.

Il modello usa 782 parametri. I test delle due strutture precedenti impiegano dati sintetici. Prima di migrare un progetto reale conservare file e binari della versione originale. I test Wine con dispositivo virtuale e host VST3 di prova non sostituiscono il collaudo con periferiche fisiche e DAW.


## Ecosistemi

Il file dist/Rugiada.micelio è la scena originale della 2.5. Il test testeco ne verifica la migrazione, il salvataggio nel nuovo formato, la tenuta ai cambi rapidi di ambiente e la distinzione tra tutti gli otto segnali stereo. Se viene fornita una cartella di destinazione produce anche otto file PCM float32 stereo a 48 kHz. Con l’argomento gallery il test grafico salva le otto schermate. Con tour emette su stdout i fotogrammi BGRA a 25 fps e scrive tour.raw in stereo float32 a 48 kHz. La sola traccia si genera con soundtrack.

Dopo la compilazione, python3 make_zips.py prepara le tre distribuzioni. Gli indirizzi dei parametri 0–124 restano quelli di Micelio 2.5. Ecosistema è il parametro 125 e Intensità ambiente è il 126.


## Carattere e retrocompatibilità

Il parametro VST3 127 controlla Carattere. I progetti 3.0 caricano il valore zero. Il parametro è a uno nei nuovi suoni. Il file ensemble.h contiene le otto parti strumentali, i profili di inviluppo e l’accordatura. Il file ecosystems.h le miscela prima dei filtri originali e dell’ambiente comune.

Per produrre i confronti con il motore precedente, eseguire il test dalla directory del progetto. Ogni cartella riceve file stereo a 48 kHz, in formato float little-endian senza intestazione.

```bash
mkdir -p build/nuovo build/classico
build/testeco build/nuovo
build/testeco build/classico classic
```

## Mixer, nodi e generazione della 3.2

I primi 128 parametri mantengono gli ID della 3.1. Le destinazioni aggiuntive sono separate dai valori normalizzati degli snodi originali. Il selettore Minore naturale è indipendente dai sei valori Scala del VST3. Il formato 3.2 salva 376 parametri. Il caricatore riconosce le cinque strutture precedenti. Il plugin mantiene lo stesso identificativo della 3.1.

```bash
g++ -std=c++17 -O3 src/studiotest.cpp -o build/studiotest
build/studiotest
g++ -std=c++17 -O3 src/demo32.cpp -o build/demo32
build/demo32
```

Il primo comando di prova verifica sequenze euclidee, melodie, armonia, assegnazioni, salvataggio, ripetizioni, isolamento dei canali, silenzio iniziale, dimensioni dei blocchi e carico sotto cambi rapidi. Il secondo rigenera i file Licheni.micelio e Marea.micelio in dist e scrive i due render stereo float32 a 48 kHz in build. Il test grafico accetta anche l'argomento studio per produrre tre viste del preset Licheni.

Il motore elabora i controlli ogni 32 campioni. La memoria dei loop viene riservata alla preparazione per evitare allocazioni nel callback. I loop conservano campioni stereo a 16 bit con margine di livello, fino a 48 kHz, e si sovrappongono per 40 ms nel punto di giunzione. La memoria temporanea dei loop può raggiungere circa 80 MB per istanza. Il file di stato salva i parametri e i gesti. I campioni dei loop si ricreano alla ripartenza. L'uscita principale e la registrazione WAV conservano i formati originali.

## Confronto con Micelio 3.1

Per riprodurre il test serve la cartella dei sorgenti originali 3.1 estratta in build/base31. Il programma salva il preset nel vecchio formato e confronta i campioni float di tutte le 56 combinazioni fra suono di base e ambiente, con un legame fissato, due filtri e una nota MIDI. Usa lo stesso compilatore e le stesse opzioni per i due eseguibili.

```bash
mkdir -p build/confronto
g++ -std=c++17 -O3 -Ibuild/base31 -DMAKE_REFERENCE src/compare31.cpp -o build/reference31
g++ -std=c++17 -O3 -I. src/compare31.cpp -o build/compare32
build/reference31 build/confronto 4
build/compare32 build/confronto 4
```

Per controllare il menu nativo, dopo bash build.sh test eseguire il comando seguente e avviare build/menu.exe su un desktop Windows o Wine.

```bash
x86_64-w64-mingw32-g++-win32 -std=c++17 -I. -O1 -DUNICODE -D_UNICODE -static -s src/testmenu.cpp build/app.o -lgdiplus -lgdi32 -lcomdlg32 -lole32 -lwinmm -lavrt -o build/menu.exe
```
