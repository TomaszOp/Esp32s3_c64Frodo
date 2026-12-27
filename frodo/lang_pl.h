/*
 *  lang_pl.h - jezyk: polski (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("pl", "Polski")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "tak")
NAV(L_NO,              "nie")
NAV(L_EMPTY,           "(pusto)")
NAV(L_LIST_HELP,       "A/START=OK  B=wstecz  MENU=gra")
NAV(L_TEXT_HELP,       "A/B=wstecz  MENU=gra")
NAV(L_SAVED,           "Zapisano")
NAV(L_ERROR,           "Błąd: ")
NAV(L_MISSING,         "BRAK")
NAV(L_DISK,            "Dysk:  ")
NAV(L_TAPE,            "Taśma: ")
NAV(L_CART,            "Cart:  ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Gry")
NAV(L_M_DIR,           "Katalog dyskietki")
NAV(L_M_RESTART,       "Uruchom ponownie (autostart)")
NAV(L_M_EJECT,         "Wysuń / zmień nośnik")
NAV(L_M_SAVE,          "Zapisz stan")
NAV(L_M_LOAD,          "Wczytaj stan")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Ustawienia")
NAV(L_M_INFO,          "Info")
NAV(L_M_BACK,          "Powrót do gry")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=wybierz  B=wstecz  </>=strona")
NAV(L_NO_GAMES1,       "Brak gier. Wgraj pliki do data/games")
NAV(L_NO_GAMES2,       "i uruchom: pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "%u plików, %u katalogów")
NAV(L_RUN_TAPE,        "Uruchom (LOAD + PLAY na taśmie)")
NAV(L_RUN_DISK,        "Uruchom (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Katalog dyskietki - wybierz plik")
NAV(L_INSERT_TAPE,     "Tylko włóż taśmę")
NAV(L_INSERT_DISK,     "Tylko włóż do stacji (zmiana dysku)")
NAV(L_DIR,             "Katalog")
NAV(L_DIR_ERR,         "Nie mogę odczytać katalogu:")
NAV(L_DIR_PICK,        "  - wybierz plik")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Gra: ")
NAV(L_SAVE_HELP,       "A=zapisz  SELECT=usuń  B=wstecz")
NAV(L_LOAD_HELP,       "A=wczytaj  SELECT=usuń  B=wstecz")
NAV(L_SLOT,            "Slot ")
NAV(L_SLOT_USED,       "zapisany")
NAV(L_SLOT_FREE,       "pusty")
NAV(L_SLOT_DELETED,    " usunięty")
NAV(L_SAVING,          "Zapisuje...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Wysuń / wyjmij")
NAV(L_EJECT_DISK,      "Wysuń dyskietkę")
NAV(L_EJECT_TAPE,      "Wysuń taśmę")
NAV(L_EJECT_CART,      "Wyjmij cartridge (reset)")
NAV(L_EJECT_ALL,       "Wysuń wszystko i reset")
NAV(L_EJECT_SAVE,      "Zapisz stan uruchomienia")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "Nowa pusta dyskietka (.d64)")
NAV(L_NEW_CREATING,    "Tworzę dyskietkę...")
NAV(L_NEW_DONE,        "W stacji 8: ")
NAV(L_NEW_NO_SPACE,    "Za mało wolnego miejsca")
NAV(L_NEW_ERR,         "Nie mogę utworzyć dyskietki")
NAV(L_TAPE_DECK,       "Magnetofon")
NAV(L_TAPE_PLAY,       "PLAY (i powrót do gry)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Przewiń na początek")
NAV(L_TAPE_POS,        "Pozycja: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=zmień  A=zmień/OK  B=wstecz")
NAV(L_SET_VOLUME,      "Głośność")
NAV(L_SET_MUTE,        "Wyciszenie (MUTE)")
NAV(L_SET_JOY,         "Joystick w porcie")
NAV(L_SET_1541,        "Dokładna emulacja 1541")
NAV(L_NO_ROM,          "brak ROM")
NAV(L_SET_SID,         "Układ SID")
NAV(L_SID_OFF,         "wyłączony")
NAV(L_SET_PALETTE,     "Paleta kolorów")
NAV(L_SET_BRIGHT,      "Jasność LCD")
NAV(L_SET_SPEED,       "Prędkość")
NAV(L_SET_FASTRESET,   "Szybki reset")
NAV(L_SET_LANG,        "Język / Language")
NAV(L_SET_SAVE,        "Zapisz ustawienia teraz")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u KB, PSRAM %u KB wolne")
NAV(L_INFO_ON,         " na ESP32-S3")
NAV(L_INFO_BUTTONS,    "Przyciski: A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=dźwięk")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "uruchamianie...")
NAV(L_WIFI_ERR,        "błąd startu")
NAV(L_WIFI_AP_ERR,     "błąd AP")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "zły katalog")
NAV(L_W_NO_DIR,        "brak katalogu")
NAV(L_W_BAD_FILE,      "zła nazwa albo typ pliku (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "za mało miejsca na LittleFS")
NAV(L_W_CREATE_ERR,    "nie mogę utworzyć pliku")
NAV(L_W_WRITE_ERR,     "błąd zapisu")
NAV(L_W_BAD_NAME,      "zła nazwa")
NAV(L_W_NO_FILE,       "brak pliku")
NAV(L_W_DIR_NOT_EMPTY, "folder nie jest pusty")
NAV(L_W_DEL_ERR,       "nie mogę usunąć")
NAV(L_W_TOO_MUCH,      "za dużo danych")
NAV(L_W_SSID_LEN,      "Nazwa sieci musi mieć od 1 do 32 znaków")
NAV(L_W_PASS_LEN,      "Hasło musi mieć 8-63 znaki albo być puste")
NAV(L_W_CFG_ERR,       "Nie mogę zapisać wifi.cfg")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; zamień strony")
WWW(fs,          "&#9974; pełny ekran")
WWW(fsExit,      "&#9974; zamknij pełny ekran")
WWW(hint,        "Obróć telefon poziomo")
WWW(games,       "GRY")
WWW(kbd,         "KLAWIATURA")
WWW(kbHelp,      "SHIFT, C=, CTRL: dotknij, działają z następnym klawiszem. &#9000; LCD = klawiatura na ekranie urządzenia.")
WWW(vkBtn,       "&#9000; KLAWIATURA")
WWW(menuHelp,    "Joy 1 = port 1, Joy 2 = port 2 (większość gier), Pad = przyciski urządzenia (NAVIGATION otwiera menu, &#9000; KLAWIATURA = klawiatura na LCD), Gry = pliki gier, Klawiatura = klawiatura C64.<br>Najwygodniej z telefonem trzymanym poziomo. Joy 1 / Joy 2 sterują też menu NAV (FIRE = A, SPACJA = B wstecz).")
WWW(navSmall,    "menu")
WWW(space,       "SPACJA")
WWW(spaceSmall,  "w NAV = B")
WWW(gUp,         "&#8593; wyżej")
WWW(gRef,        "&#8635; odśwież")
WWW(gAdd,        "&#8679; Wgraj pliki")
WWW(gHelp,       "Gry na urządzeniu: folder games (.d64 .g64 .x64 .t64 .prg .crt .tap). Dotknij folderu, żeby go otworzyć. &#9654; uruchamia grę.")
WWW(gLoading,    "Wczytuję...")
WWW(gFree,       "Wolne miejsce: ")
WWW(gOf,         " z ")
WWW(gEmpty,      "Brak plików")
WWW(gFolder,     "folder")
WWW(gDel,        "Usuń")
WWW(gListErr,    "Nie mogę wczytać listy: ")
WWW(gRunning,    "Uruchamiam: ")
WWW(gErr,        "Błąd: ")
WWW(gDelAsk,     "Usunąć ")
WWW(gDelDir,     "folder (musi być pusty)")
WWW(gDelFile,    "plik")
WWW(gDeleted,    "Usunięto: ")
WWW(gBroken,     "zerwane połączenie")
WWW(gUploading,  "Wgrywam ")
WWW(gUploaded,   "Wgrano plików: ")
WWW(gUpErr,      "Błąd wgrywania")
WWW(wMode,       "Tryb")
WWW(wModeAp,     "Własna sieć (ESP32 tworzy punkt dostępowy)")
WWW(wModeSta,    "Połącz z routerem (sieć domowa)")
WWW(wSsid,       "Nazwa sieci (SSID)")
WWW(wPass,       "Hasło <small>(puste = sieć otwarta, inaczej 8-63 znaki)</small>")
WWW(wShow,       "pokaż hasło")
WWW(wSave,       "Zapisz")
WWW(wRestart,    "Restart")
WWW(wHelp,       "Zmiany działają po restarcie urządzenia. Gdy połączenie z routerem się nie uda (15 s), urządzenie tworzy własną sieć. ESP32 obsługuje tylko sieci 2.4 GHz.")
WWW(wLoading,    "Wczytuję...")
WWW(wLoadErr,    "Nie mogę wczytać ustawień")
WWW(wNow,        "Teraz: ")
WWW(wSsidLen,    "Nazwa sieci musi mieć od 1 do 32 znaków")
WWW(wPassLen,    "Hasło musi mieć co najmniej 8 znaków albo być puste")
WWW(wSaving,     "Zapisuję...")
WWW(wSaved,      "Zapisano. Zrestartuj urządzenie, żeby zmiany zadziałały.")
WWW(wConnErr,    "Błąd połączenia")
WWW(wRestartAsk, "Zrestartować urządzenie teraz? Niezapisany stan gry zostanie utracony.")
WWW(wRestarting, "Restart... Połącz się z nową siecią i otwórz tę stronę ponownie.")
