/*
 *  lang_de.h - jezyk: niemiecki / German (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("de", "Deutsch")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "ja")
NAV(L_NO,              "nein")
NAV(L_EMPTY,           "(leer)")
NAV(L_LIST_HELP,       "A/START=OK  B=zurück  MENU=Spiel")
NAV(L_TEXT_HELP,       "A/B=zurück  MENU=Spiel")
NAV(L_SAVED,           "Gespeichert")
NAV(L_ERROR,           "Fehler: ")
NAV(L_MISSING,         "FEHLT")
NAV(L_DISK,            "Disk:  ")
NAV(L_TAPE,            "Band:  ")
NAV(L_CART,            "Modul: ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Spiele")
NAV(L_M_DIR,           "Disketteninhalt")
NAV(L_M_RESTART,       "Neustart (Autostart)")
NAV(L_M_EJECT,         "Auswerfen / Medium wechseln")
NAV(L_M_SAVE,          "Spielstand speichern")
NAV(L_M_LOAD,          "Spielstand laden")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Einstellungen")
NAV(L_M_INFO,          "Info")
NAV(L_M_BACK,          "Zurück zum Spiel")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=wählen  B=zurück  </>=Seite")
NAV(L_NO_GAMES1,       "Keine Spiele. Dateien in data/games")
NAV(L_NO_GAMES2,       "ablegen, dann: pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "%u Dateien, %u Ordner")
NAV(L_RUN_TAPE,        "Starten (LOAD + PLAY auf Kassette)")
NAV(L_RUN_DISK,        "Starten (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Disketteninhalt - Datei wählen")
NAV(L_INSERT_TAPE,     "Nur Kassette einlegen")
NAV(L_INSERT_DISK,     "Nur einlegen (Diskettenwechsel)")
NAV(L_DIR,             "Inhalt")
NAV(L_DIR_ERR,         "Inhalt kann nicht gelesen werden:")
NAV(L_DIR_PICK,        "  - Datei wählen")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Spiel: ")
NAV(L_SAVE_HELP,       "A=speichern  SELECT=löschen  B=zurück")
NAV(L_LOAD_HELP,       "A=laden  SELECT=löschen  B=zurück")
NAV(L_SLOT,            "Slot ")
NAV(L_SLOT_USED,       "belegt")
NAV(L_SLOT_FREE,       "leer")
NAV(L_SLOT_DELETED,    " gelöscht")
NAV(L_SAVING,          "Speichern...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Auswerfen / entfernen")
NAV(L_EJECT_DISK,      "Diskette auswerfen")
NAV(L_EJECT_TAPE,      "Kassette auswerfen")
NAV(L_EJECT_CART,      "Modul entfernen (Reset)")
NAV(L_EJECT_ALL,       "Alles auswerfen und Reset")
NAV(L_EJECT_SAVE,      "Startzustand speichern")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "Neue leere Diskette (.d64)")
NAV(L_NEW_CREATING,    "Diskette wird erstellt...")
NAV(L_NEW_DONE,        "In Laufwerk 8: ")
NAV(L_NEW_NO_SPACE,    "Zu wenig freier Speicher")
NAV(L_NEW_ERR,         "Diskette nicht erstellt")
NAV(L_TAPE_DECK,       "Datasette")
NAV(L_TAPE_PLAY,       "PLAY (und zurück zum Spiel)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Zum Anfang spulen")
NAV(L_TAPE_POS,        "Position: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=ändern  A=ändern/OK  B=zurück")
NAV(L_SET_VOLUME,      "Lautstärke")
NAV(L_SET_MUTE,        "Stumm (MUTE)")
NAV(L_SET_JOY,         "Joystick in Port")
NAV(L_SET_1541,        "Genaue 1541-Emulation")
NAV(L_NO_ROM,          "kein ROM")
NAV(L_SET_SID,         "SID-Chip")
NAV(L_SID_OFF,         "aus")
NAV(L_SET_PALETTE,     "Farbpalette")
NAV(L_SET_BRIGHT,      "LCD-Helligkeit")
NAV(L_SET_SPEED,       "Geschwindigkeit")
NAV(L_SET_FASTRESET,   "Schneller Reset")
NAV(L_SET_LANG,        "Sprache / Language")
NAV(L_SET_SAVE,        "Einstellungen jetzt speichern")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u KB, PSRAM %u KB frei")
NAV(L_INFO_ON,         " auf ESP32-S3")
NAV(L_INFO_BUTTONS,    "Tasten: A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=Ton")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "startet...")
NAV(L_WIFI_ERR,        "Startfehler")
NAV(L_WIFI_AP_ERR,     "AP-Fehler")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "ungültiger Ordner")
NAV(L_W_NO_DIR,        "Ordner nicht gefunden")
NAV(L_W_BAD_FILE,      "ungültiger Name oder Dateityp (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "nicht genug Platz auf LittleFS")
NAV(L_W_CREATE_ERR,    "Datei kann nicht erstellt werden")
NAV(L_W_WRITE_ERR,     "Schreibfehler")
NAV(L_W_BAD_NAME,      "ungültiger Name")
NAV(L_W_NO_FILE,       "Datei nicht gefunden")
NAV(L_W_DIR_NOT_EMPTY, "Ordner ist nicht leer")
NAV(L_W_DEL_ERR,       "kann nicht gelöscht werden")
NAV(L_W_TOO_MUCH,      "zu viele Daten")
NAV(L_W_SSID_LEN,      "Der Netzwerkname muss 1 bis 32 Zeichen lang sein")
NAV(L_W_PASS_LEN,      "Das Passwort muss 8 bis 63 Zeichen lang oder leer sein")
NAV(L_W_CFG_ERR,       "wifi.cfg kann nicht gespeichert werden")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; Seiten tauschen")
WWW(fs,          "&#9974; Vollbild")
WWW(fsExit,      "&#9974; Vollbild beenden")
WWW(hint,        "Telefon quer halten")
WWW(games,       "SPIELE")
WWW(kbd,         "TASTATUR")
WWW(kbHelp,      "SHIFT, C=, CTRL: antippen, sie wirken auf die nächste Taste. &#9000; LCD = Tastatur auf dem Gerätedisplay.")
WWW(vkBtn,       "&#9000; TASTATUR")
WWW(menuHelp,    "Joy 1 = Port 1, Joy 2 = Port 2 (die meisten Spiele), Pad = Gerätetasten (NAVIGATION öffnet das Menü, &#9000; TASTATUR = Tastatur auf dem LCD), Spiele = Spieldateien, Tastatur = C64-Tastatur.<br>Am besten das Telefon quer halten. Joy 1 / Joy 2 steuern auch das NAV-Menü (FIRE = A, LEERTASTE = B zurück).")
WWW(navSmall,    "Menü")
WWW(space,       "LEERTASTE")
WWW(spaceSmall,  "in NAV = B")
WWW(gUp,         "&#8593; nach oben")
WWW(gRef,        "&#8635; aktualisieren")
WWW(gAdd,        "&#8679; Dateien hochladen")
WWW(gHelp,       "Spiele auf dem Gerät: Ordner games (.d64 .g64 .x64 .t64 .prg .crt .tap). Ordner antippen, um ihn zu öffnen. &#9654; startet das Spiel.")
WWW(gLoading,    "Wird geladen...")
WWW(gFree,       "Freier Speicher: ")
WWW(gOf,         " von ")
WWW(gEmpty,      "Keine Dateien")
WWW(gFolder,     "Ordner")
WWW(gDel,        "Löschen")
WWW(gListErr,    "Liste kann nicht geladen werden: ")
WWW(gRunning,    "Wird gestartet: ")
WWW(gErr,        "Fehler: ")
WWW(gDelAsk,     "Löschen: ")
WWW(gDelDir,     "Ordner (muss leer sein)")
WWW(gDelFile,    "Datei")
WWW(gDeleted,    "Gelöscht: ")
WWW(gBroken,     "Verbindung verloren")
WWW(gUploading,  "Hochladen ")
WWW(gUploaded,   "Hochgeladene Dateien: ")
WWW(gUpErr,      "Fehler beim Hochladen")
WWW(wMode,       "Modus")
WWW(wModeAp,     "Eigenes Netz (ESP32 erstellt einen Access Point)")
WWW(wModeSta,    "Mit Router verbinden (Heimnetz)")
WWW(wSsid,       "Netzwerkname (SSID)")
WWW(wPass,       "Passwort <small>(leer = offenes Netz, sonst 8-63 Zeichen)</small>")
WWW(wShow,       "Passwort anzeigen")
WWW(wSave,       "Speichern")
WWW(wRestart,    "Neustart")
WWW(wHelp,       "Änderungen gelten nach dem Neustart des Geräts. Wenn die Verbindung zum Router fehlschlägt (15 s), erstellt das Gerät ein eigenes Netz. ESP32 unterstützt nur 2.4-GHz-Netze.")
WWW(wLoading,    "Wird geladen...")
WWW(wLoadErr,    "Einstellungen können nicht geladen werden")
WWW(wNow,        "Jetzt: ")
WWW(wSsidLen,    "Der Netzwerkname muss 1 bis 32 Zeichen lang sein")
WWW(wPassLen,    "Das Passwort muss mindestens 8 Zeichen lang oder leer sein")
WWW(wSaving,     "Wird gespeichert...")
WWW(wSaved,      "Gespeichert. Gerät neu starten, um die Änderungen zu übernehmen.")
WWW(wConnErr,    "Verbindungsfehler")
WWW(wRestartAsk, "Gerät jetzt neu starten? Nicht gespeicherter Spielstand geht verloren.")
WWW(wRestarting, "Neustart... Mit dem neuen Netz verbinden und diese Seite erneut öffnen.")
