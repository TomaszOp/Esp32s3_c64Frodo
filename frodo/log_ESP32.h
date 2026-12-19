/*
 *  log_ESP32.h - logi na port szeregowy, wlaczane osobno dla kazdej grupy
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  W board_config.h kazda grupa ma swoj przelacznik, np. #define LOG_NAV "nav".
 *  Napis jest znacznikiem w nawiasie: LOGF_NAV("otwarte\n") wypisze "[nav] otwarte".
 *  Zakomentowany przelacznik = makro jest puste, wiec w programie nie ma kodu
 *  tego logu (argumenty tez nie sa liczone).
 *
 *  Bledy (LOGE) zaleza tylko od LOG_ERRORS, zeby wylaczenie grupy nie ukrylo
 *  np. braku ROM-ow albo karty SD.
 */

#ifndef LOG_ESP32_H
#define LOG_ESP32_H

#include <cstdio>
#include "board_config.h"

#define LOG_PRINT_(tag, fmt, ...)	printf("[" tag "] " fmt, ##__VA_ARGS__)
#define LOG_NONE_(...)				do { } while (0)

#ifdef LOG_SYS
#define LOGF_SYS(fmt, ...)		LOG_PRINT_(LOG_SYS, fmt, ##__VA_ARGS__)
#else
#define LOGF_SYS(...)			LOG_NONE_()
#endif
#ifdef LOG_FS
#define LOGF_FS(fmt, ...)		LOG_PRINT_(LOG_FS, fmt, ##__VA_ARGS__)
#else
#define LOGF_FS(...)			LOG_NONE_()
#endif
#ifdef LOG_ROM
#define LOGF_ROM(fmt, ...)		LOG_PRINT_(LOG_ROM, fmt, ##__VA_ARGS__)
#else
#define LOGF_ROM(...)			LOG_NONE_()
#endif
#ifdef LOG_PREFS
#define LOGF_PREFS(fmt, ...)	LOG_PRINT_(LOG_PREFS, fmt, ##__VA_ARGS__)
#else
#define LOGF_PREFS(...)			LOG_NONE_()
#endif
#ifdef LOG_DISPLAY
#define LOGF_DISPLAY(fmt, ...)	LOG_PRINT_(LOG_DISPLAY, fmt, ##__VA_ARGS__)
#else
#define LOGF_DISPLAY(...)		LOG_NONE_()
#endif
#ifdef LOG_LCD
#define LOGF_LCD(fmt, ...)		LOG_PRINT_(LOG_LCD, fmt, ##__VA_ARGS__)
#else
#define LOGF_LCD(...)			LOG_NONE_()
#endif
#ifdef LOG_AUDIO
#define LOGF_AUDIO(fmt, ...)	LOG_PRINT_(LOG_AUDIO, fmt, ##__VA_ARGS__)
#else
#define LOGF_AUDIO(...)			LOG_NONE_()
#endif
#ifdef LOG_INPUT
#define LOGF_INPUT(fmt, ...)	LOG_PRINT_(LOG_INPUT, fmt, ##__VA_ARGS__)
#else
#define LOGF_INPUT(...)			LOG_NONE_()
#endif
#ifdef LOG_KBD
#define LOGF_KBD(fmt, ...)		LOG_PRINT_(LOG_KBD, fmt, ##__VA_ARGS__)
#else
#define LOGF_KBD(...)			LOG_NONE_()
#endif
#ifdef LOG_NAV
#define LOGF_NAV(fmt, ...)		LOG_PRINT_(LOG_NAV, fmt, ##__VA_ARGS__)
#else
#define LOGF_NAV(...)			LOG_NONE_()
#endif
#ifdef LOG_WIFI
#define LOGF_WIFI(fmt, ...)		LOG_PRINT_(LOG_WIFI, fmt, ##__VA_ARGS__)
#else
#define LOGF_WIFI(...)			LOG_NONE_()
#endif
#ifdef LOG_FRODO
#define LOGF_FRODO(fmt, ...)	LOG_PRINT_(LOG_FRODO, fmt, ##__VA_ARGS__)
#else
#define LOGF_FRODO(...)			LOG_NONE_()
#endif
#ifdef LOG_1541
#define LOGF_1541(fmt, ...)		LOG_PRINT_(LOG_1541, fmt, ##__VA_ARGS__)
#else
#define LOGF_1541(...)			LOG_NONE_()
#endif
#ifdef LOG_STAT
#define LOGF_STAT(fmt, ...)		LOG_PRINT_(LOG_STAT, fmt, ##__VA_ARGS__)
#else
#define LOGF_STAT(...)			LOG_NONE_()
#endif
#ifdef LOG_SCREEN
#define LOGF_SCREEN(fmt, ...)	LOG_PRINT_(LOG_SCREEN, fmt, ##__VA_ARGS__)
#else
#define LOGF_SCREEN(...)		LOG_NONE_()
#endif

// Errors and warnings: LOGE("wifi", "BLAD: ...\n")
#ifdef LOG_ERRORS
#define LOGE(tag, fmt, ...)		LOG_PRINT_(tag, fmt, ##__VA_ARGS__)
#else
#define LOGE(...)				LOG_NONE_()
#endif

#endif // ndef LOG_ESP32_H
