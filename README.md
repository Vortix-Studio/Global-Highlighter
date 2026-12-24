# Global Highlighter
[![Build and Test](https://github.com/Vortix-Studio/Highlighter/actions/workflows/build.yml/badge.svg)](https://github.com/Vortix-Studio/Highlighter/actions/workflows/build.yml) ![License](https://img.shields.io/github/license/Vortix-Studio/Highlighter) ![Latest Release](https://img.shields.io/github/v/release/Vortix-Studio/Highlighter)

<p align="center">
  <img src="img/logo3.png" alt="antiX Sidebar" width="360">
</p>

Evidenziatore globale di testo per Linux (X11 + GTK3): seleziona del testo in
qualsiasi applicazione, premi una scorciatoia e il testo resta evidenziato
con un overlay trasparente, anche quando cambi finestra, si sposta o cambia
dimensione.

Le evidenziazioni sono associate alla finestra: passano in secondo piano quando
cambi applicazione e ricompaiono quando ci torni.

> **Requisiti di sistema:** X11 e un compositore attivo (picom, Compton,
> KWin, Mutter…). Su Wayland puro l'overlay trasparente e `XGrabKey` non
> funzionano. L'applicazione di destinazione deve esporre il testo via AT-SPI
> (GTK, Qt, Electron/Chromium con accessibilità attiva, Firefox con
> `GNOME_ACCESSIBILITY=1` o `ACCESSIBILITY_ENABLED=1`).

<p align="center">
  <img src="docs/screenshot.png" alt="Global Highlighter in azione" width="600">
</p>

## Funzionalità

- 8 colori pastello con bordo, ciascuno con scorciatoia dedicata
- Overlay click-through (nessun input catturato, non ruba il focus)
- Evidenziazioni persistenti e legate alla finestra X11 di origine
- Segue il testo se la finestra viene ridimensionata o il layout cambia
- Cancella evidenziazioni (mantieni il testo) o cancella anche il testo selezionato
- Icona nel system tray con menu, etichette aggiornate dinamicamente
- Finestra Opzioni per registrare le scorciatoie da tastiera
- Avvia automaticamente `picom -b` se manca un compositore

## Scorciatoie predefinite

| Azione                                     | Scorciatoia                 |
|--------------------------------------------|-----------------------------|
| Evidenzia colore 1…8                       | `Ctrl+Alt+1` … `Ctrl+Alt+8` |
| Rimuovi tutte le evidenziazioni            | `Ctrl+Alt+0`                |
| Rimuovi evidenziazioni e cancella il testo | `Shift+BackSpace`           |

Tutte riassegnabili da **tray → Opzioni**.

Colori: Giallo, Verde, Turchese, Arancione, Rosa, Viola, Rosso, Azzurro.

## Dipendenze

**Debian / Ubuntu**

```bash
sudo apt install build-essential pkg-config libgtk-3-dev libatspi2.0-dev \
                 libx11-dev libcairo2-dev
```

**Fedora**

```bash
sudo dnf install gcc-c++ pkgconf-pkg-config gtk3-devel at-spi2-core-devel \
                 libX11-devel cairo-devel
```

**Arch**

```bash
sudo pacman -S base-devel pkgconf gtk3 at-spi2-core libx11 cairo
```

A runtime servono anche il bus di accessibilità (`at-spi2-core` / `at-spi-bus-launcher`)
e, se il desktop non ne fornisce uno, un compositore come `picom`.

## Compilazione

```bash
g++ -std=c++17 -O2 \
    main.cpp overlay_ui.cpp kbd_x11.cpp atspi_text.cpp \
    $(pkg-config --cflags --libs gtk+-3.0 atspi-2 x11 cairo) \
    -o global-highlighter
```

In alternativa, se usi `make`:

```bash
make            # compila
sudo make install   # installa in /usr/local/bin
```

## Uso

```bash
./global-highlighter
```

1. Seleziona del testo in un'applicazione qualsiasi.
2. Premi `Ctrl+Alt+3` (ad esempio) per evidenziarlo di turchese.
3. `Ctrl+Alt+0` rimuove le evidenziazioni della finestra attiva;
   `Shift+BackSpace` rimuove le evidenziazioni **e** cancella il testo.

L'icona nel tray apre il menu con i colori, la pulizia, le opzioni e l'uscita.

## Struttura del progetto

| File             | Contenuto                                                              |
|------------------|------------------------------------------------------------------------|
| `state.hpp`      | Strutture condivise (`Mark`, `App`, `Pal`), palette, variabili globali |
| `main.cpp`       | Palette, inizializzazione GTK/AT-SPI, avvio del thread tastiera         |
| `atspi_text.cpp` | Ricerca della selezione via AT-SPI, geometrie del testo, disegno dei `Mark` |
| `overlay_ui.cpp` | Finestra overlay, polling della finestra attiva, tray e menu            |
| `kbd_x11.cpp`    | Grab delle scorciatoie X11 e ciclo di eventi                            |

## Risoluzione dei problemi

- **Nessun riquadro visibile** → verifica che il compositore sia attivo
  (`picom --backend glx &`), non solo avviato dal programma.
- **"Nessuna selezione di testo accessibile"** → l'app non espone AT-SPI.
  Attiva l'accessibilità nell'applicazione (per Electron/Chromium:
  `--force-renderer-accessibility`; per Firefox: variabile d'ambiente
  `GNOME_ACCESSIBILITY=1`).
- **Le scorciatoie non si attivano** → un altro programma le ha già
  registrate; riassegnale da **Opzioni**.
- **Riquadri spostati** → alcune applicazioni in sandbox o con
  accelerated compositing non riportano coordinate AT-SPI corrette; prova
  con l'accessibilità nativa abilitata.

## Licenza

Questo progetto è software libero, rilasciato sotto **GNU General Public
License v3.0** (o successiva). Vedi il file [LICENSE](LICENSE) per il testo
completo.

```
Global Highlighter
Copyright (C) 2026 <Diego Lavezzari>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
```
