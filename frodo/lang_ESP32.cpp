/*
 *  lang_ESP32.cpp - wybor jezyka i tablice napisow (teksty sa w lang_xx.h)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 */

#include "sysdeps.h"
#include "board_config.h"
#include "lang_ESP32.h"
#include "webpage_lang_ESP32.h"
#include "navfont_ESP32.h"

#include <strings.h>

#ifndef UI_LANGUAGE
#define UI_LANGUAGE LANG_PL
#endif

int ESP32_Lang = UI_LANGUAGE;


/*
 *  Napisy jednego jezyka i sprawdzanie ich w czasie kompilacji
 */

#define LANG_ENUM(key) WK_##key,
enum LangWebKey { LANG_WEB_KEYS(LANG_ENUM) WK_COUNT };
#undef LANG_ENUM

#define LANG_LIMIT(id, limit) limit,
static constexpr int lang_limit[L_COUNT] = { LANG_STRINGS(LANG_LIMIT) };
#undef LANG_LIMIT

struct LangTexts {
	const char * code = nullptr;
	const char * name = nullptr;
	const char * nav[L_COUNT] = {};
};

struct LangWebTexts {
	const char * web[WK_COUNT] = {};
};

static constexpr void lang_set(const char * & slot, const char * text)
{
	if (slot != nullptr) throw "napis podany dwa razy";
	slot = text;
}

static constexpr bool lang_in_font(const char * s)
{
	while (*s) {
		if (! NavFontHas(NavNextChar(s))) return false;
	}
	return true;
}

// Czy oba napisy maja te same pola printf (%u, %s) w tej samej kolejnosci
static constexpr bool lang_same_format(const char * a, const char * b)
{
	while (true) {
		while (*a && *a != '%') ++a;
		while (*b && *b != '%') ++b;
		if (*a == 0 || *b == 0) return *a == *b;
		if (*++a != *++b) return false;
		if (*a) { ++a; ++b; }
	}
}

static constexpr bool lang_json_safe(const char * s)
{
	for (; *s; ++s) {
		if (*s == '"' || *s == '\\' || (uint8_t) *s < 0x20) return false;
	}
	return true;
}

template <const LangTexts & L> constexpr bool LangCheckName()
{
	static_assert(L.code != nullptr && L.name != nullptr, "brak wiersza LANGUAGE(kod, nazwa)");
	static_assert(NavTextWidth(L.name) <= 14, "nazwa jezyka za dluga");
	static_assert(lang_in_font(L.name), "nazwa jezyka: znaku nie ma w navfont_ESP32.h");
	return true;
}

// Ref = lang_texts_pl (wzorzec pol printf)
template <const LangTexts & L, const LangTexts & Ref, LangString I> constexpr bool LangCheckNav()
{
	static_assert(L.nav[I] != nullptr, "brak napisu NAV w pliku jezyka");
	if constexpr (L.nav[I] != nullptr) {
		static_assert(lang_limit[I] == 0 || NavTextWidth(L.nav[I]) <= lang_limit[I], "napis za dlugi (limit w LANG_STRINGS)");
		static_assert(lang_limit[I] == 0 || lang_in_font(L.nav[I]), "znaku nie ma w czcionce NAV (navfont_ESP32.h)");
		static_assert(lang_same_format(L.nav[I], Ref.nav[I]), "inne pola %u / %s niz w lang_pl.h");
	}
	return true;
}

template <const LangWebTexts & L, LangWebKey K> constexpr bool LangCheckWeb()
{
	static_assert(L.web[K] != nullptr, "brak napisu WWW w pliku jezyka");
	if constexpr (L.web[K] != nullptr) {
		static_assert(lang_json_safe(L.web[K]), "napis WWW: niedozwolony cudzyslow, \\ albo nowa linia");
	}
	return true;
}


/*
 *  Jezyki
 */

#define LANG_ID   pl
#define LANG_FILE "lang_pl.h"
#include "lang_check_ESP32.h"

#define LANG_ID   en
#define LANG_FILE "lang_en.h"
#include "lang_check_ESP32.h"

#define LANG_ID   es
#define LANG_FILE "lang_es.h"
#include "lang_check_ESP32.h"

#define LANG_ID   fr
#define LANG_FILE "lang_fr.h"
#include "lang_check_ESP32.h"

#define LANG_ID   de
#define LANG_FILE "lang_de.h"
#include "lang_check_ESP32.h"

#define LANG_ID   cs
#define LANG_FILE "lang_cs.h"
#include "lang_check_ESP32.h"

struct LangEntry {
	const LangTexts * texts;
	const char * web_json;
};

#define LANG_ROW(id, code) { &lang_texts_##code, lang_json_##code },
static constexpr LangEntry lang_table[LANG_COUNT] = { LANG_LIST(LANG_ROW) };
#undef LANG_ROW


/*
 *  Biezacy jezyk
 */

static const LangEntry & lang_current()
{
	const int lang = ESP32_Lang;		// NAV moze go zmienic w trakcie (serwer WWW dziala na drugim rdzeniu)
	return lang_table[(lang >= 0 && lang < LANG_COUNT) ? lang : LANG_PL];
}

const char * T(LangString id)
{
	return (id >= 0 && id < L_COUNT) ? lang_current().texts->nav[id] : "?";
}

const char * ESP32_LangCode()
{
	return lang_current().texts->code;
}

const char * ESP32_LangName()
{
	return lang_current().texts->name;
}

const char * ESP32_LangWebJson()
{
	return lang_current().web_json;
}

int ESP32_LangFromCode(const char * code)
{
	for (int i = 0; i < LANG_COUNT; ++i) {
		if (strncasecmp(code, lang_table[i].texts->code, 2) == 0) return i;
	}
	return -1;
}
