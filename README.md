1) ./tools/install.sh       (oppure: ./build.sh && ./build/global-highlighter)

Uso in qualsiasi app (gedit, Firefox, LibreOffice, terminale...):
  - Tieni premuto Spazio, premi ← o → : la selezione si estende parola per parola
    (rilasciando Spazio senza frecce si ottiene uno spazio normale)
  - Backspace / Delete con la selezione attiva: cancella il gruppo
  - Ctrl+Alt+1…8 : sfondo + riquadro colorato sulla selezione
  - Ctrl+Alt+0   : pulisce tutte le evidenziazioni

Requisiti e limiti reali:
  - Sessione X11 (su Wayland funziona solo con finestre XWayland)
  - Un compositore attivo (GNOME, KDE, Xfce con compositing, MATE, Cinnamon...)
  - at-spi2-core attivo e toolkit accessibile (GTK3/GTK4, Qt, Firefox,
    Chromium con accessibilità abilitata; niente terminali, Electron senza
    accessibilità, giochi)
  - I colori sono un overlay di schermo: restano dove li disegni, non sono
    salvati nel testo e non seguono lo scorrimento della finestra
  - Ctrl+Alt+1…8 può essere già usato dal tuo window manager: in quel caso
    cambia HK_MOD in cima al sorgente

Il principio di funzionamento: il daemon prende un passive grab solo su Spazio (e su Ctrl+Alt+1…8); 
quando Spazio è premuto diventa lui l'unico destinatario della tastiera finché non lo rilasci. Se arriva una freccia, 
rilascia temporaneamente il grab e inietta con XTest Ctrl+Shift+freccia,
 così è l'applicazione stessa a fare la selezione nativa (e quindi Backspace funziona nativamente); 
 se Spazio viene rilasciato senza frecce, inietta uno spazio normale.
