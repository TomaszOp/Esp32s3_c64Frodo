/*
 *  lang_ESP32.cpp - wybor jezyka i tablica napisow (napisy sa w lang_ESP32.h)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 */

#include "sysdeps.h"
#include "board_config.h"
#include "lang_ESP32.h"

#include <strings.h>

#ifndef UI_LANGUAGE
#define UI_LANGUAGE LANG_PL
#endif

int ESP32_Lang = UI_LANGUAGE;

#define LANG_ROW(id, pl, en) { pl, en },
static const char * const lang_table[L_COUNT][LANG_COUNT] = { LANG_STRINGS(LANG_ROW) };
#undef LANG_ROW

const char * T(LangString id)
{
	const int lang = (ESP32_Lang >= 0 && ESP32_Lang < LANG_COUNT) ? ESP32_Lang : LANG_PL;
	return (id >= 0 && id < L_COUNT) ? lang_table[id][lang] : "?";
}

const char * ESP32_LangCode()
{
	return ESP32_Lang == LANG_EN ? "en" : "pl";
}

int ESP32_LangFromCode(const char * code)
{
	if (strncasecmp(code, "pl", 2) == 0) return LANG_PL;
	if (strncasecmp(code, "en", 2) == 0) return LANG_EN;
	return -1;
}
