# Pubblicare un aggiornamento

Il ramo principale è `main`. GitHub Actions avvia la pubblicazione quando cambia `release/VERSION` su questo ramo. Il primo invio della 4.0 include questo file. Il flusso richiede GitHub Actions attivo e il permesso di scrittura dei contenuti nel processo di pubblicazione.

1. Aggiorna il codice e la versione in applicazione, plugin, risorse, guida, README e `make_zips.py`. Riporta in CHANGELOG le modifiche rispetto alla versione precedente.
2. Compila in una cartella pulita seguendo [le istruzioni](../COMPILAZIONE.md). Esegui i test e prova EXE e VST3 estratti dagli ZIP. Non includere campioni personali, credenziali o misure private.
3. Copia in `release/` i tre ZIP generati. Tieni solo quelli della nuova versione. Aggiorna i link nel README e sostituisci le note. La prima riga di NOTE.md deve iniziare con `## Micelio X.Y `. Includi novità, correzioni, dati tecnici, primo utilizzo e limiti verificati.
4. Scrivi il numero senza prefisso in `release/VERSION`. Esegui i controlli dalla radice.

```bash
(cd release && sha256sum *.zip > SHA256.txt)
python3 tools/verifica.py "v$(cat release/VERSION)"
```

5. Invia file e numero di versione insieme. Controlla l’esito in Actions e apri Releases per verificare gli allegati. GitHub mostra la data di pubblicazione. Se il controllo fallisce prima della creazione, correggi il problema e rilancia **Pubblica Micelio** da Actions su main. Una release esistente non viene sovrascritta.
