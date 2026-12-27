/*
 *  lang_en.h - jezyk: angielski / English (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("en", "English")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "yes")
NAV(L_NO,              "no")
NAV(L_EMPTY,           "(empty)")
NAV(L_LIST_HELP,       "A/START=OK  B=back  MENU=game")
NAV(L_TEXT_HELP,       "A/B=back  MENU=game")
NAV(L_SAVED,           "Saved")
NAV(L_ERROR,           "Error: ")
NAV(L_MISSING,         "MISSING")
NAV(L_DISK,            "Disk:  ")
NAV(L_TAPE,            "Tape:  ")
NAV(L_CART,            "Cart:  ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Games")
NAV(L_M_DIR,           "Disk directory")
NAV(L_M_RESTART,       "Restart (autostart)")
NAV(L_M_EJECT,         "Eject / change media")
NAV(L_M_SAVE,          "Save state")
NAV(L_M_LOAD,          "Load state")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Settings")
NAV(L_M_INFO,          "Info")
NAV(L_M_BACK,          "Back to game")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=select  B=back  </>=page")
NAV(L_NO_GAMES1,       "No games. Put files in data/games")
NAV(L_NO_GAMES2,       "and run: pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "%u files, %u folders")
NAV(L_RUN_TAPE,        "Run (LOAD + PLAY on tape)")
NAV(L_RUN_DISK,        "Run (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Disk directory - choose file")
NAV(L_INSERT_TAPE,     "Only insert the tape")
NAV(L_INSERT_DISK,     "Only insert in drive (disk swap)")
NAV(L_DIR,             "Directory")
NAV(L_DIR_ERR,         "Cannot read the directory:")
NAV(L_DIR_PICK,        "  - choose a file")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Game: ")
NAV(L_SAVE_HELP,       "A=save  SELECT=delete  B=back")
NAV(L_LOAD_HELP,       "A=load  SELECT=delete  B=back")
NAV(L_SLOT,            "Slot ")
NAV(L_SLOT_USED,       "saved")
NAV(L_SLOT_FREE,       "empty")
NAV(L_SLOT_DELETED,    " deleted")
NAV(L_SAVING,          "Saving...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Eject / remove")
NAV(L_EJECT_DISK,      "Eject disk")
NAV(L_EJECT_TAPE,      "Eject tape")
NAV(L_EJECT_CART,      "Remove cartridge (reset)")
NAV(L_EJECT_ALL,       "Eject all and reset")
NAV(L_EJECT_SAVE,      "Save startup state")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "New blank disk (.d64)")
NAV(L_NEW_CREATING,    "Creating the disk...")
NAV(L_NEW_DONE,        "In drive 8: ")
NAV(L_NEW_NO_SPACE,    "Not enough free space")
NAV(L_NEW_ERR,         "Cannot create the disk")
NAV(L_TAPE_DECK,       "Datasette")
NAV(L_TAPE_PLAY,       "PLAY (and back to the game)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Rewind to the start")
NAV(L_TAPE_POS,        "Position: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=change  A=change/OK  B=back")
NAV(L_SET_VOLUME,      "Volume")
NAV(L_SET_MUTE,        "Mute")
NAV(L_SET_JOY,         "Joystick in port")
NAV(L_SET_1541,        "Accurate 1541 emulation")
NAV(L_NO_ROM,          "no ROM")
NAV(L_SET_SID,         "SID chip")
NAV(L_SID_OFF,         "off")
NAV(L_SET_PALETTE,     "Color palette")
NAV(L_SET_BRIGHT,      "LCD brightness")
NAV(L_SET_SPEED,       "Speed")
NAV(L_SET_FASTRESET,   "Fast reset")
NAV(L_SET_LANG,        "Language")
NAV(L_SET_SAVE,        "Save settings now")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u KB, PSRAM %u KB free")
NAV(L_INFO_ON,         " on ESP32-S3")
NAV(L_INFO_BUTTONS,    "Buttons: A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=sound")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "starting...")
NAV(L_WIFI_ERR,        "start error")
NAV(L_WIFI_AP_ERR,     "AP error")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "bad folder")
NAV(L_W_NO_DIR,        "no such folder")
NAV(L_W_BAD_FILE,      "bad name or file type (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "not enough space on LittleFS")
NAV(L_W_CREATE_ERR,    "cannot create the file")
NAV(L_W_WRITE_ERR,     "write error")
NAV(L_W_BAD_NAME,      "bad name")
NAV(L_W_NO_FILE,       "no such file")
NAV(L_W_DIR_NOT_EMPTY, "folder is not empty")
NAV(L_W_DEL_ERR,       "cannot delete")
NAV(L_W_TOO_MUCH,      "too much data")
NAV(L_W_SSID_LEN,      "Network name must have 1 to 32 characters")
NAV(L_W_PASS_LEN,      "Password must have 8-63 characters or be empty")
NAV(L_W_CFG_ERR,       "Cannot write wifi.cfg")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; swap sides")
WWW(fs,          "&#9974; full screen")
WWW(fsExit,      "&#9974; exit full screen")
WWW(hint,        "Turn the phone sideways")
WWW(games,       "GAMES")
WWW(kbd,         "KEYBOARD")
WWW(kbHelp,      "SHIFT, C=, CTRL: tap, they apply to the next key. &#9000; LCD = keyboard on the device screen.")
WWW(vkBtn,       "&#9000; KEYBOARD")
WWW(menuHelp,    "Joy 1 = port 1, Joy 2 = port 2 (most games), Pad = device buttons (NAVIGATION opens the menu, &#9000; KEYBOARD = keyboard on the LCD), Games = game files, Keyboard = C64 keyboard.<br>Best with the phone held sideways. Joy 1 / Joy 2 also control the NAV menu (FIRE = A, SPACE = B back).")
WWW(navSmall,    "menu")
WWW(space,       "SPACE")
WWW(spaceSmall,  "in NAV = B")
WWW(gUp,         "&#8593; up")
WWW(gRef,        "&#8635; refresh")
WWW(gAdd,        "&#8679; Upload files")
WWW(gHelp,       "Games on the device: folder games (.d64 .g64 .x64 .t64 .prg .crt .tap). Tap a folder to open it. &#9654; starts a game.")
WWW(gLoading,    "Loading...")
WWW(gFree,       "Free space: ")
WWW(gOf,         " of ")
WWW(gEmpty,      "No files")
WWW(gFolder,     "folder")
WWW(gDel,        "Delete")
WWW(gListErr,    "Cannot load the list: ")
WWW(gRunning,    "Starting: ")
WWW(gErr,        "Error: ")
WWW(gDelAsk,     "Delete ")
WWW(gDelDir,     "folder (must be empty)")
WWW(gDelFile,    "file")
WWW(gDeleted,    "Deleted: ")
WWW(gBroken,     "connection lost")
WWW(gUploading,  "Uploading ")
WWW(gUploaded,   "Files uploaded: ")
WWW(gUpErr,      "Upload error")
WWW(wMode,       "Mode")
WWW(wModeAp,     "Own network (ESP32 creates an access point)")
WWW(wModeSta,    "Connect to a router (home network)")
WWW(wSsid,       "Network name (SSID)")
WWW(wPass,       "Password <small>(empty = open network, otherwise 8-63 characters)</small>")
WWW(wShow,       "show password")
WWW(wSave,       "Save")
WWW(wRestart,    "Restart")
WWW(wHelp,       "Changes work after the device restarts. If the router connection fails (15 s), the device creates its own network. ESP32 supports 2.4 GHz networks only.")
WWW(wLoading,    "Loading...")
WWW(wLoadErr,    "Cannot load the settings")
WWW(wNow,        "Now: ")
WWW(wSsidLen,    "Network name must have 1 to 32 characters")
WWW(wPassLen,    "Password must have at least 8 characters or be empty")
WWW(wSaving,     "Saving...")
WWW(wSaved,      "Saved. Restart the device to apply the changes.")
WWW(wConnErr,    "Connection error")
WWW(wRestartAsk, "Restart the device now? Unsaved game state will be lost.")
WWW(wRestarting, "Restarting... Connect to the new network and open this page again.")
