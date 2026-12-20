# Promise

Plugin VST3 per FL Studio: sequencer a 16 step con 8 effetti combinabili su ogni step
(Loop, Stretch, Varispeed, Spread, Blur, Distort, Color, Space). JUCE 8 + C++20.

## Ottenere il file .vst3 senza installare nulla (consigliato)

1. Crea un repository su GitHub (anche privato) e caricaci tutto il contenuto di questa cartella,
   compresa la cartella nascosta `.github`.
2. Apri la scheda **Actions**, scegli **Build Promise VST3** e premi **Run workflow**
   (parte da solo anche a ogni push).
3. Dopo qualche minuto, in fondo alla pagina del run trovi gli artefatti
   **Promise-VST3-Windows** e **Promise-VST3-macOS**. Scarica lo zip.
4. Windows: copia la cartella `Promise.vst3` in `C:\Program Files\Common Files\VST3`.
5. FL Studio: Options > Manage plugins > Find installed plugins, poi carica Promise
   come effetto su un canale del Mixer.

Se la build fallisce, apri il log del passaggio "Build", copia l'errore e mandamelo.

## Compilare in locale (Windows, Visual Studio 2022)

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Il plugin esce in `build/Promise_artefacts/Release/VST3/Promise.vst3`.

## Come funziona

- **MAIN**: 8 pulsanti, accendono l'effetto in modo fisso. Il LED si accende quando
  l'effetto e' attivo (a mano o dal sequencer).
- **TABLE**: griglia 16 x 8, ogni cella accende un effetto su quello step. Segue la
  posizione della DAW; a transport fermo gira libero, per provare il suono.
- **FX**: parametri degli effetti, lunghezza dello step (1/8, 1/16, 1/32) e Mix globale.
- Se sullo stesso step ci sono piu' effetti "di lettura", vince Loop, poi Varispeed,
  poi Stretch. Distort, Color, Blur, Spread e Space si sommano, in quest'ordine.
- **Distort**: il volume viene riportato automaticamente a quello del segnale originale.
  "Dist level" (-18/+6 dB) regola a gusto.

## Preset (menu in alto, frecce o cambio programma della DAW)

- Dark Trap - Tape Stop: Varispeed + Distort sugli ultimi 4 step
- Lo-Fi Hop - Half Time: Stretch + Blur + Space
- Trap / EDM - Stutter: Loop + Spread su singoli step
- Boom Bap - Radio Lo-Fi: Color + Space sui controtempi
- Ambient - Cloud: Stretch + Blur + Space continui
- Industrial - Crush: Distort + Color + Loop + tape stop corto

## Preset personali, finestra, vendor

- **SAVE** salva lo stato attuale (griglia + parametri) come preset personale; **DEL** elimina quello selezionato.
  I preset compaiono nel menu sotto "I TUOI PRESET". Sono file `.promisepreset` in:
  Windows `%APPDATA%\ymMatyy\Promise\Presets`, macOS `~/Library/ymMatyy/Promise/Presets`.
  Per condividerli basta copiare questi file.
- La finestra si ridimensiona dalla maniglia in basso a destra (da 75% a 250%, proporzioni bloccate)
  e ricorda l'ultima dimensione. Lo spostamento sullo schermo lo gestisce FL Studio con la sua barra del titolo.
- Vendor del plugin: ymMatyy.
