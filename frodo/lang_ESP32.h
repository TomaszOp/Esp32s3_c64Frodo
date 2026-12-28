/*
 *  lang_ESP32.h - napisy programu (NAV, Info, strona WWW): lista jezykow i lista napisow
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Kazdy jezyk to jeden plik lang_xx.h (UTF-8): NAV(L_ID, "tekst") = napisy menu na LCD
 *  i odpowiedzi serwera, WWW(klucz, "tekst") = napisy strony WWW.
 *
 *  Nowy jezyk:
 *    1. skopiuj lang_en.h jako lang_xx.h i przetlumacz,
 *    2. dopisz X(LANG_XX, xx) na koncu LANG_LIST ponizej,
 *    3. dopisz dwa wiersze (LANG_ID, #include) w lang_ESP32.cpp.
 *  Nowy napis: dopisz X(L_ID, limit) w LANG_STRINGS (albo klucz w webpage_lang_ESP32.h)
 *  i tekst w kazdym lang_xx.h, w kodzie uzyj T(L_ID).
 *
 *  Kompilator sprawdza kazdy jezyk (lang_check_ESP32.h): brak napisu, napis podany dwa razy,
 *  napis za dlugi, znak, ktorego nie ma w czcionce NAV (navfont_ESP32.h), inne %u niz w PL.
 *
 *  Jezyk domyslny: UI_LANGUAGE w board_config.h. Wybor z NAV (Ustawienia -> Jezyk) jest
 *  zapisywany w esp32.cfg ("lang = pl", "en", "es", "fr", "de", "cs") i ma pierwszenstwo.
 */

#ifndef LANG_ESP32_H
#define LANG_ESP32_H

// X(stala, kod): kolejnosc = kolejnosc wyboru w Ustawieniach
#define LANG_LIST(X) \
	X(LANG_PL, pl) \
	X(LANG_EN, en) \
	X(LANG_ES, es) \
	X(LANG_FR, fr) \
	X(LANG_DE, de) \
	X(LANG_CS, cs)

// X(ID, limit): limit = najwieksza liczba znakow, ktora miesci sie w NAV na LCD 320x240
// (39 kolumn); 25 = napis jest tez tytulem okna, za slowem "NAVIGATION";
// 0 = napis tylko dla strony WWW, bez limitu i bez sprawdzania czcionki
#define LANG_STRINGS(X) \
	/* ---- ogolne ---- */ \
	X(L_YES,             8) \
	X(L_NO,              8) \
	X(L_EMPTY,           37) \
	X(L_LIST_HELP,       38) \
	X(L_TEXT_HELP,       38) \
	X(L_SAVED,           38) \
	X(L_ERROR,           12) \
	X(L_MISSING,         20) \
	X(L_DISK,            10) \
	X(L_TAPE,            10) \
	X(L_CART,            10) \
	/* ---- menu glowne ---- */ \
	X(L_M_GAMES,         25) \
	X(L_M_DIR,           32) \
	X(L_M_RESTART,       32) \
	X(L_M_EJECT,         32) \
	X(L_M_SAVE,          25) \
	X(L_M_LOAD,          25) \
	X(L_M_SHOT,          25) \
	X(L_M_RESET,         32) \
	X(L_M_SETTINGS,      25) \
	X(L_M_INFO,          25) \
	X(L_M_BACK,          32) \
	/* ---- gry i katalog ---- */ \
	X(L_GAMES_HELP,      38) \
	X(L_NO_GAMES1,       38) \
	X(L_NO_GAMES2,       38) \
	X(L_GAMES_COUNT,     32) \
	X(L_RUN_TAPE,        37) \
	X(L_RUN_DISK,        37) \
	X(L_PICK_FILE,       37) \
	X(L_INSERT_TAPE,     37) \
	X(L_INSERT_DISK,     37) \
	X(L_DIR,             12) \
	X(L_DIR_ERR,         37) \
	X(L_DIR_PICK,        20) \
	/* ---- zapis / odczyt stanu ---- */ \
	X(L_GAME,            14) \
	X(L_SAVE_HELP,       38) \
	X(L_LOAD_HELP,       38) \
	X(L_SLOT,            12) \
	X(L_SLOT_USED,       14) \
	X(L_SLOT_FREE,       14) \
	X(L_SLOT_DELETED,    20) \
	X(L_SAVING,          38) \
	/* ---- print screen (okladka gry) ---- */ \
	X(L_SHOT_BASIC,      38) \
	X(L_SHOT_ANYWAY,     37) \
	X(L_SHOT_CANCEL,     37) \
	X(L_SHOT_ERR,        38) \
	/* ---- wysuwanie ---- */ \
	X(L_EJECT_TITLE,     25) \
	X(L_EJECT_DISK,      24) \
	X(L_EJECT_TAPE,      24) \
	X(L_EJECT_CART,      24) \
	X(L_EJECT_ALL,       37) \
	X(L_EJECT_SAVE,      37) \
	/* ---- nowa dyskietka, magnetofon ---- */ \
	X(L_NEW_DISK,        37) \
	X(L_NEW_CREATING,    38) \
	X(L_NEW_DONE,        24) \
	X(L_NEW_NO_SPACE,    38) \
	X(L_NEW_ERR,         38) \
	X(L_TAPE_DECK,       25) \
	X(L_TAPE_PLAY,       37) \
	X(L_TAPE_STOP,       37) \
	X(L_TAPE_REWIND,     37) \
	X(L_TAPE_POS,        20) \
	/* ---- ustawienia ---- */ \
	X(L_SET_HELP,        38) \
	X(L_SET_VOLUME,      21) \
	X(L_SET_MUTE,        27) \
	X(L_SET_JOY,         34) \
	X(L_SET_1541,        24) \
	X(L_NO_ROM,          12) \
	X(L_SET_SID,         22) \
	X(L_SID_OFF,         14) \
	X(L_SET_PALETTE,     27) \
	X(L_SET_BRIGHT,      23) \
	X(L_SET_SPEED,       30) \
	X(L_SET_FASTRESET,   27) \
	X(L_SET_LANG,        22) \
	X(L_SET_SAVE,        36) \
	/* ---- info ---- */ \
	X(L_INFO_MEM,        35) \
	X(L_INFO_VERSION,    20) \
	X(L_INFO_ON,         20) \
	X(L_INFO_BUTTONS,    22) \
	X(L_INFO_SOUND,      24) \
	/* ---- WiFi (Info, strona WWW) ---- */ \
	X(L_WIFI_STARTING,   30) \
	X(L_WIFI_ERR,        30) \
	X(L_WIFI_AP_ERR,     30) \
	/* ---- odpowiedzi serwera WWW ---- */ \
	X(L_W_BAD_DIR,       0) \
	X(L_W_NO_DIR,        0) \
	X(L_W_BAD_FILE,      0) \
	X(L_W_NO_SPACE,      0) \
	X(L_W_CREATE_ERR,    0) \
	X(L_W_WRITE_ERR,     0) \
	X(L_W_BAD_NAME,      0) \
	X(L_W_NO_FILE,       0) \
	X(L_W_DIR_NOT_EMPTY, 0) \
	X(L_W_DEL_ERR,       0) \
	X(L_W_TOO_MUCH,      0) \
	X(L_W_SSID_LEN,      0) \
	X(L_W_PASS_LEN,      0) \
	X(L_W_CFG_ERR,       0) \
	X(L_W_SHOT_NOGAME,   0) \
	X(L_W_SHOT_NAV,      0) \
	X(L_W_SET_ERR,       0)

#define LANG_ENUM(id, code) id,
enum { LANG_LIST(LANG_ENUM) LANG_COUNT };
#undef LANG_ENUM

#define LANG_ENUM(id, limit) id,
enum LangString { LANG_STRINGS(LANG_ENUM) L_COUNT };
#undef LANG_ENUM

extern int ESP32_Lang;				// LANG_PL, LANG_EN, ...
const char * T(LangString id);		// napis w biezacym jezyku (UTF-8)
const char * ESP32_LangCode();		// "pl", "en", ...
const char * ESP32_LangName();		// "Polski", "English", ...
const char * ESP32_LangWebJson();	// napisy strony WWW: obiekt JSON (UTF-8, w pamieci flash)
int ESP32_LangFromCode(const char * code);	// "pl", "en", ... -> LANG_*, -1 = nieznany

#endif // LANG_ESP32_H
