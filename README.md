# Global Highlighter

Evidenziatore di testo globale per Linux (X11 + AT-SPI2) con estensione browser inclusa.

## Installazione (App Desktop)

- **Script di installazione**:
  ```bash
  ./tools/install.sh
  ```
- **Compilazione manuale**:
  ```bash
  ./build.sh && ./build/global-highlighter
  ```
- **Pacchetto Debian / antiX / Ubuntu (`.deb`)**:
  ```bash
  sudo apt install ./build/global-highlighter_1.0.0_amd64.deb
  ```
- **Arch Linux (`pacman`)**:
  ```bash
  cd arch && makepkg -si
  ```
- **Disinstallazione**:
  ```bash
  ./tools/uninstall.sh
  ```

## Utilizzo (App Desktop)

- Avvia l'app: compare l'icona nella **system tray** (se manca un compositore, avvia automaticamente `picom -b`).
- **Seleziona il testo** in qualsiasi applicazione accessibile (`gedit`, LibreOffice, Firefox, ecc.).
- **Ctrl+Alt+1…8** : evidenzia la selezione (Yellow, Green, Turquoise, Orange, Pink, Purple, Red, Blue).
- **Ctrl+Alt+0** : rimuove tutte le evidenziazioni.
- **Shift+BackSpace** : elimina l'ultimo blocco evidenziato e il relativo testo.
- **Clic destro sull'icona nella tray** : menù rapido con colori, pulizia, **Options** (scorciatoie personalizzabili e tema **Light / Dark**) e **Quit**.

## Estensione Browser (`browser-extension/`)

Funziona su Firefox e browser Chromium (sia su X11 che su Wayland):
- Evidenzia il testo nei campi rich-text (`contenteditable`) direttamente nel DOM, restando agganciato alle parole durante lo scorrimento.
- Include popup rapido, pagina **Options** con scorciatoie personalizzabili e tema **Light / Dark**.

## Requisiti e limiti (App Desktop)

- Sessione **X11** (su Wayland funziona solo con finestre XWayland; per i browser usa l'estensione in `browser-extension/`).
- Compositore attivo (`picom` viene avviato automaticamente all'avvio se necessario).
- `at-spi2-core` attivo e toolkit accessibile (GTK3/GTK4, Qt, LibreOffice, Firefox).
