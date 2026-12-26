/*
 *  lang_check_ESP32.h - wczytuje jeden plik jezyka i sprawdza go w czasie kompilacji
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Uzywa go tylko lang_ESP32.cpp, raz na jezyk:
 *      #define LANG_ID   de
 *      #define LANG_FILE "lang_de.h"
 *      #include "lang_check_ESP32.h"
 *  Tworzy lang_texts_de (napisy NAV) i lang_json_de (napisy WWW jako JSON). Blad kompilacji
 *  podaje nazwe napisu, np. "LangCheckNav<lang_texts_de, lang_texts_pl, L_EJECT_DISK>".
 */

#define LANG_CAT2(a, b) a##b
#define LANG_CAT(a, b) LANG_CAT2(a, b)
#define LANG_TEXTS LANG_CAT(lang_texts_, LANG_ID)
#define LANG_KEYS  LANG_CAT(lang_keys_, LANG_ID)
#define LANG_JSON  LANG_CAT(lang_json_, LANG_ID)

// 1. napisy NAV
#define LANGUAGE(code_, name_) l.code = code_; l.name = name_;
#define NAV(id, text) lang_set(l.nav[id], text);
#define WWW(key, text)
static constexpr LangTexts LANG_TEXTS = [] { LangTexts l;
#include LANG_FILE
return l; }();
#undef LANGUAGE
#undef NAV
#undef WWW

// 2. napisy WWW osobno: tylko do sprawdzenia, nie trafiaja do programu
#define LANGUAGE(code_, name_)
#define NAV(id, text)
#define WWW(key, text) lang_set(l.web[WK_##key], text);
static constexpr LangWebTexts LANG_KEYS = [] { LangWebTexts l;
#include LANG_FILE
return l; }();
#undef WWW

// 3. napisy WWW jako jeden tekst JSON
#define WWW(key, text) "\"" #key "\":\"" text "\",\n"
static constexpr char LANG_JSON[] = "{\n"
#include LANG_FILE
"\"\":\"\"}";
#undef LANGUAGE
#undef NAV
#undef WWW

static_assert(LangCheckName<LANG_TEXTS>());
#define LANG_CHECK(id, limit) static_assert(LangCheckNav<LANG_TEXTS, lang_texts_pl, id>());
LANG_STRINGS(LANG_CHECK)
#undef LANG_CHECK
#define LANG_CHECK(key) static_assert(LangCheckWeb<LANG_KEYS, WK_##key>());
LANG_WEB_KEYS(LANG_CHECK)
#undef LANG_CHECK

#undef LANG_JSON
#undef LANG_KEYS
#undef LANG_TEXTS
#undef LANG_CAT
#undef LANG_CAT2
#undef LANG_FILE
#undef LANG_ID
