/*
 *  lang_ESP32.h - napisy programu (NAV, Info, odpowiedzi serwera WWW) w wersji PL i EN
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Kazdy wiersz: X(ID, "polski", "english"). Zeby dodac napis, dopisz wiersz
 *  i uzyj w kodzie T(L_ID). Czcionka NAV to char ROM C64: bez polskich znakow.
 *  Napisy strony WWW sa w webpage_lang_ESP32.h.
 *
 *  Jezyk domyslny: UI_LANGUAGE w board_config.h. Wybor z NAV (Ustawienia ->
 *  Jezyk) jest zapisywany w esp32.cfg ("lang = pl" / "lang = en") i ma
 *  pierwszenstwo przed domyslnym.
 */

#ifndef LANG_ESP32_H
#define LANG_ESP32_H

enum {
	LANG_PL = 0,
	LANG_EN = 1,
	LANG_COUNT
};

#define LANG_STRINGS(X) \
	/* ---- ogolne ---- */ \
	X(L_YES,            "tak",                                  "yes") \
	X(L_NO,             "nie",                                  "no") \
	X(L_EMPTY,          "(pusto)",                              "(empty)") \
	X(L_LIST_HELP,      "A/START=OK  B=wstecz  MENU=gra",       "A/START=OK  B=back  MENU=game") \
	X(L_TEXT_HELP,      "A/B=wstecz  MENU=gra",                 "A/B=back  MENU=game") \
	X(L_SAVED,          "Zapisano",                             "Saved") \
	X(L_ERROR,          "Blad: ",                               "Error: ") \
	X(L_MISSING,        "BRAK",                                 "MISSING") \
	X(L_DISK,           "Dysk:  ",                              "Disk:  ") \
	X(L_TAPE,           "Tasma: ",                              "Tape:  ") \
	X(L_CART,           "Cart:  ",                              "Cart:  ") \
	/* ---- menu glowne ---- */ \
	X(L_M_GAMES,        "Gry",                                  "Games") \
	X(L_M_DIR,          "Katalog dyskietki",                    "Disk directory") \
	X(L_M_RESTART,      "Uruchom ponownie (autostart)",         "Restart (autostart)") \
	X(L_M_EJECT,        "Wysun / zmien nosnik",                 "Eject / change media") \
	X(L_M_SAVE,         "Zapisz stan",                          "Save state") \
	X(L_M_LOAD,         "Wczytaj stan",                         "Load state") \
	X(L_M_RESET,        "Reset (BASIC)",                        "Reset (BASIC)") \
	X(L_M_SETTINGS,     "Ustawienia",                           "Settings") \
	X(L_M_INFO,         "Info",                                 "Info") \
	X(L_M_BACK,         "Powrot do gry",                        "Back to game") \
	/* ---- gry i katalog ---- */ \
	X(L_GAMES_HELP,     "A=wybierz  B=wstecz  </>=strona",      "A=select  B=back  </>=page") \
	X(L_NO_GAMES1,      "Brak gier. Wgraj pliki do data/games", "No games. Put files in data/games") \
	X(L_NO_GAMES2,      "i uruchom: pio run -t uploadfs",       "and run: pio run -t uploadfs") \
	X(L_GAMES_COUNT,    "%u plikow, %u katalogow",              "%u files, %u folders") \
	X(L_RUN_TAPE,       "Uruchom (LOAD + PLAY na tasmie)",      "Run (LOAD + PLAY on tape)") \
	X(L_RUN_DISK,       "Uruchom (LOAD\"*\",8,1 + RUN)",        "Run (LOAD\"*\",8,1 + RUN)") \
	X(L_PICK_FILE,      "Katalog dyskietki - wybierz plik",     "Disk directory - choose file") \
	X(L_INSERT_TAPE,    "Tylko wloz tasme",                     "Only insert the tape") \
	X(L_INSERT_DISK,    "Tylko wloz do stacji (zmiana dysku)",  "Only insert in drive (disk swap)") \
	X(L_DIR,            "Katalog",                              "Directory") \
	X(L_DIR_ERR,        "Nie moge odczytac katalogu:",          "Cannot read the directory:") \
	X(L_DIR_PICK,       "  - wybierz plik do LOAD",             "  - choose a file to LOAD") \
	/* ---- zapis / odczyt stanu ---- */ \
	X(L_GAME,           "Gra: ",                                "Game: ") \
	X(L_SAVE_HELP,      "A=zapisz  SELECT=usun  B=wstecz",      "A=save  SELECT=delete  B=back") \
	X(L_LOAD_HELP,      "A=wczytaj  SELECT=usun  B=wstecz",     "A=load  SELECT=delete  B=back") \
	X(L_SLOT,           "Slot ",                                "Slot ") \
	X(L_SLOT_USED,      "zapisany",                             "saved") \
	X(L_SLOT_FREE,      "pusty",                                "empty") \
	X(L_SLOT_DELETED,   " usuniety",                            " deleted") \
	X(L_SAVING,         "Zapisuje...",                          "Saving...") \
	/* ---- wysuwanie ---- */ \
	X(L_EJECT_TITLE,    "Wysun / wyjmij",                       "Eject / remove") \
	X(L_EJECT_DISK,     "Wysun dyskietke (stacja 8)",           "Eject disk (drive 8)") \
	X(L_EJECT_TAPE,     "Wysun tasme",                          "Eject tape") \
	X(L_EJECT_CART,     "Wyjmij cartridge (reset)",             "Remove cartridge (reset)") \
	X(L_EJECT_ALL,      "Wysun wszystko i reset",               "Eject all and reset") \
	X(L_EJECT_SAVE,     "Zapisz stan uruchomienia",             "Save startup state") \
	/* ---- ustawienia ---- */ \
	X(L_SET_HELP,       "</>=zmien  A=zmien/OK  B=wstecz",      "</>=change  A=change/OK  B=back") \
	X(L_SET_VOLUME,     "Glosnosc",                             "Volume") \
	X(L_SET_MUTE,       "Wyciszenie (MUTE)",                    "Mute") \
	X(L_SET_JOY,        "Joystick w porcie",                    "Joystick in port") \
	X(L_SET_1541,       "Dokladna emulacja 1541",               "Accurate 1541 emulation") \
	X(L_NO_ROM,         "brak ROM",                             "no ROM") \
	X(L_SET_SID,        "Uklad SID",                            "SID chip") \
	X(L_SID_OFF,        "wylaczony",                            "off") \
	X(L_SET_PALETTE,    "Paleta kolorow",                       "Color palette") \
	X(L_SET_BRIGHT,     "Jasnosc LCD",                          "LCD brightness") \
	X(L_SET_SPEED,      "Predkosc",                             "Speed") \
	X(L_SET_FASTRESET,  "Szybki reset",                         "Fast reset") \
	X(L_SET_LANG,       "Jezyk / Language",                     "Language / Jezyk") \
	X(L_LANG_NAME,      "Polski",                               "English") \
	X(L_SET_SAVE,       "Zapisz ustawienia teraz",              "Save settings now") \
	/* ---- info ---- */ \
	X(L_INFO_MEM,       "SRAM %u KB, PSRAM %u KB wolne",        "SRAM %u KB, PSRAM %u KB free") \
	X(L_INFO_ON,        " na ESP32-S3",                         " on ESP32-S3") \
	X(L_INFO_BUTTONS,   "Przyciski: A=FIRE B=",                 "Buttons: A=FIRE B=") \
	X(L_INFO_SOUND,     " MENU=NAV MUTE=dzwiek",                " MENU=NAV MUTE=sound") \
	/* ---- WiFi (Info, strona WWW) ---- */ \
	X(L_WIFI_STARTING,  "uruchamianie...",                      "starting...") \
	X(L_WIFI_ERR,       "blad startu",                          "start error") \
	X(L_WIFI_AP_ERR,    "blad AP",                              "AP error") \
	/* ---- odpowiedzi serwera WWW ---- */ \
	X(L_W_BAD_DIR,      "zly katalog",                          "bad folder") \
	X(L_W_NO_DIR,       "brak katalogu",                        "no such folder") \
	X(L_W_BAD_FILE,     "zla nazwa albo typ pliku (.d64 .g64 .x64 .t64 .prg .crt .tap)", "bad name or file type (.d64 .g64 .x64 .t64 .prg .crt .tap)") \
	X(L_W_NO_SPACE,     "za malo miejsca na LittleFS",          "not enough space on LittleFS") \
	X(L_W_CREATE_ERR,   "nie moge utworzyc pliku",              "cannot create the file") \
	X(L_W_WRITE_ERR,    "blad zapisu",                          "write error") \
	X(L_W_BAD_NAME,     "zla nazwa",                            "bad name") \
	X(L_W_NO_FILE,      "brak pliku",                           "no such file") \
	X(L_W_DIR_NOT_EMPTY,"folder nie jest pusty",                "folder is not empty") \
	X(L_W_DEL_ERR,      "nie moge usunac",                      "cannot delete") \
	X(L_W_TOO_MUCH,     "za duzo danych",                       "too much data") \
	X(L_W_SSID_LEN,     "Nazwa sieci musi miec od 1 do 32 znakow", "Network name must have 1 to 32 characters") \
	X(L_W_PASS_LEN,     "Haslo musi miec 8-63 znaki albo byc puste", "Password must have 8-63 characters or be empty") \
	X(L_W_CFG_ERR,      "Nie moge zapisac wifi.cfg",            "Cannot write wifi.cfg")

#define LANG_ENUM(id, pl, en) id,
enum LangString { LANG_STRINGS(LANG_ENUM) L_COUNT };
#undef LANG_ENUM

extern int ESP32_Lang;				// LANG_PL / LANG_EN
const char * T(LangString id);		// napis w biezacym jezyku
const char * ESP32_LangCode();		// "pl" / "en"
int ESP32_LangFromCode(const char * code);	// "pl" / "en" -> LANG_*, -1 = nieznany

#endif // LANG_ESP32_H
