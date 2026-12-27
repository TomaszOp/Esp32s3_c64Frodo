/*
 *  lang_cs.h - jezyk: czeski / Czech (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("cs", "Čeština")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "ano")
NAV(L_NO,              "ne")
NAV(L_EMPTY,           "(prázdné)")
NAV(L_LIST_HELP,       "A/START=OK  B=zpět  MENU=hra")
NAV(L_TEXT_HELP,       "A/B=zpět  MENU=hra")
NAV(L_SAVED,           "Uloženo")
NAV(L_ERROR,           "Chyba: ")
NAV(L_MISSING,         "CHYBÍ")
NAV(L_DISK,            "Disk:  ")
NAV(L_TAPE,            "Páska: ")
NAV(L_CART,            "Cart:  ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Hry")
NAV(L_M_DIR,           "Obsah diskety")
NAV(L_M_RESTART,       "Spustit znovu (autostart)")
NAV(L_M_EJECT,         "Vysunout / vyměnit médium")
NAV(L_M_SAVE,          "Uložit stav")
NAV(L_M_LOAD,          "Načíst stav")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Nastavení")
NAV(L_M_INFO,          "Info")
NAV(L_M_BACK,          "Zpět do hry")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=vybrat  B=zpět  </>=strana")
NAV(L_NO_GAMES1,       "Žádné hry. Soubory dejte do data/games")
NAV(L_NO_GAMES2,       "a spusťte: pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "Soubory: %u, složky: %u")
NAV(L_RUN_TAPE,        "Spustit (LOAD + PLAY na kazetě)")
NAV(L_RUN_DISK,        "Spustit (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Obsah diskety - vybrat soubor")
NAV(L_INSERT_TAPE,     "Jen vložit kazetu")
NAV(L_INSERT_DISK,     "Jen vložit (výměna diskety)")
NAV(L_DIR,             "Obsah")
NAV(L_DIR_ERR,         "Obsah diskety nelze přečíst:")
NAV(L_DIR_PICK,        "  - vyberte soubor")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Hra: ")
NAV(L_SAVE_HELP,       "A=uložit  SELECT=smazat  B=zpět")
NAV(L_LOAD_HELP,       "A=načíst  SELECT=smazat  B=zpět")
NAV(L_SLOT,            "Slot ")
NAV(L_SLOT_USED,       "uložený")
NAV(L_SLOT_FREE,       "prázdný")
NAV(L_SLOT_DELETED,    " smazán")
NAV(L_SAVING,          "Ukládám...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Vysunout / vyjmout")
NAV(L_EJECT_DISK,      "Vysunout disketu")
NAV(L_EJECT_TAPE,      "Vysunout kazetu")
NAV(L_EJECT_CART,      "Vyjmout modul (reset)")
NAV(L_EJECT_ALL,       "Vysunout vše a reset")
NAV(L_EJECT_SAVE,      "Uložit stav pro spuštění")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "Nová prázdná disketa (.d64)")
NAV(L_NEW_CREATING,    "Vytvářím disketu...")
NAV(L_NEW_DONE,        "V jednotce 8: ")
NAV(L_NEW_NO_SPACE,    "Málo volného místa")
NAV(L_NEW_ERR,         "Disketu nelze vytvořit")
NAV(L_TAPE_DECK,       "Magnetofon")
NAV(L_TAPE_PLAY,       "PLAY (a zpět do hry)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Přetočit na začátek")
NAV(L_TAPE_POS,        "Pozice: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=změnit  A=změnit/OK  B=zpět")
NAV(L_SET_VOLUME,      "Hlasitost")
NAV(L_SET_MUTE,        "Ztlumit (MUTE)")
NAV(L_SET_JOY,         "Joystick v portu")
NAV(L_SET_1541,        "Přesná emulace 1541")
NAV(L_NO_ROM,          "chybí ROM")
NAV(L_SET_SID,         "Čip SID")
NAV(L_SID_OFF,         "vypnutý")
NAV(L_SET_PALETTE,     "Paleta barev")
NAV(L_SET_BRIGHT,      "Jas LCD")
NAV(L_SET_SPEED,       "Rychlost")
NAV(L_SET_FASTRESET,   "Rychlý reset")
NAV(L_SET_LANG,        "Jazyk / Language")
NAV(L_SET_SAVE,        "Uložit nastavení")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u KB, PSRAM %u KB volné")
NAV(L_INFO_ON,         " na ESP32-S3")
NAV(L_INFO_BUTTONS,    "Tlačítka: A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=zvuk")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "spouští se...")
NAV(L_WIFI_ERR,        "chyba spuštění")
NAV(L_WIFI_AP_ERR,     "chyba AP")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "neplatná složka")
NAV(L_W_NO_DIR,        "složka neexistuje")
NAV(L_W_BAD_FILE,      "neplatný název nebo typ souboru (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "málo místa na LittleFS")
NAV(L_W_CREATE_ERR,    "soubor nelze vytvořit")
NAV(L_W_WRITE_ERR,     "chyba zápisu")
NAV(L_W_BAD_NAME,      "neplatný název")
NAV(L_W_NO_FILE,       "soubor neexistuje")
NAV(L_W_DIR_NOT_EMPTY, "složka není prázdná")
NAV(L_W_DEL_ERR,       "nelze smazat")
NAV(L_W_TOO_MUCH,      "příliš mnoho dat")
NAV(L_W_SSID_LEN,      "Název sítě musí mít 1 až 32 znaků")
NAV(L_W_PASS_LEN,      "Heslo musí mít 8 až 63 znaků nebo být prázdné")
NAV(L_W_CFG_ERR,       "wifi.cfg nelze uložit")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; prohodit strany")
WWW(fs,          "&#9974; celá obrazovka")
WWW(fsExit,      "&#9974; zavřít")
WWW(hint,        "Otočte telefon na šířku")
WWW(games,       "HRY")
WWW(kbd,         "KLÁVESNICE")
WWW(kbHelp,      "SHIFT, C=, CTRL: klepněte, platí pro další klávesu. &#9000; LCD = klávesnice na displeji zařízení.")
WWW(vkBtn,       "&#9000; KLÁVESNICE")
WWW(menuHelp,    "Joy 1 = port 1, Joy 2 = port 2 (většina her), Pad = tlačítka zařízení (NAVIGATION otevře menu, &#9000; KLÁVESNICE = klávesnice na LCD), Hry = soubory her, Klávesnice = klávesnice C64.<br>Nejpohodlnější je telefon na šířku. Joy 1 / Joy 2 ovládají i menu NAV (FIRE = A, MEZERA = B zpět).")
WWW(navSmall,    "menu")
WWW(space,       "MEZERA")
WWW(spaceSmall,  "v NAV = B")
WWW(gUp,         "&#8593; nahoru")
WWW(gRef,        "&#8635; obnovit")
WWW(gAdd,        "&#8679; Nahrát soubory")
WWW(gHelp,       "Hry v zařízení: složka games (.d64 .g64 .x64 .t64 .prg .crt .tap). Složku otevřete klepnutím. &#9654; spustí hru.")
WWW(gLoading,    "Načítám...")
WWW(gFree,       "Volné místo: ")
WWW(gOf,         " z ")
WWW(gEmpty,      "Žádné soubory")
WWW(gFolder,     "složka")
WWW(gDel,        "Smazat")
WWW(gListErr,    "Seznam nelze načíst: ")
WWW(gRunning,    "Spouštím: ")
WWW(gErr,        "Chyba: ")
WWW(gDelAsk,     "Smazat ")
WWW(gDelDir,     "složku (musí být prázdná)")
WWW(gDelFile,    "soubor")
WWW(gDeleted,    "Smazáno: ")
WWW(gBroken,     "spojení přerušeno")
WWW(gUploading,  "Nahrávám ")
WWW(gUploaded,   "Nahrané soubory: ")
WWW(gUpErr,      "Chyba nahrávání")
WWW(wMode,       "Režim")
WWW(wModeAp,     "Vlastní síť (ESP32 vytvoří přístupový bod)")
WWW(wModeSta,    "Připojit k routeru (domácí síť)")
WWW(wSsid,       "Název sítě (SSID)")
WWW(wPass,       "Heslo <small>(prázdné = otevřená síť, jinak 8-63 znaků)</small>")
WWW(wShow,       "zobrazit heslo")
WWW(wSave,       "Uložit")
WWW(wRestart,    "Restart")
WWW(wHelp,       "Změny platí po restartu zařízení. Když se připojení k routeru nezdaří (15 s), zařízení vytvoří vlastní síť. ESP32 podporuje jen sítě 2.4 GHz.")
WWW(wLoading,    "Načítám...")
WWW(wLoadErr,    "Nastavení nelze načíst")
WWW(wNow,        "Nyní: ")
WWW(wSsidLen,    "Název sítě musí mít 1 až 32 znaků")
WWW(wPassLen,    "Heslo musí mít alespoň 8 znaků nebo být prázdné")
WWW(wSaving,     "Ukládám...")
WWW(wSaved,      "Uloženo. Restartujte zařízení, aby se změny projevily.")
WWW(wConnErr,    "Chyba připojení")
WWW(wRestartAsk, "Restartovat zařízení nyní? Neuložený stav hry bude ztracen.")
WWW(wRestarting, "Restart... Připojte se k nové síti a otevřete tuto stránku znovu.")
