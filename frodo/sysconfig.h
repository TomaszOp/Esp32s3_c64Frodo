/*
 *  sysconfig.h - konfiguracja kompilacji dla ESP32-S3 (zamiast pliku z autoconf)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 */

#ifndef SYSCONFIG_H
#define SYSCONFIG_H

#define HAVE_SDL 0			// brak SDL, wejscie/wyjscie w plikach *_ESP32
#undef HAVE_GTK				// brak edytora ustawien GTK (Prefs_none.h)

#include "board_config.h"

#endif // ndef SYSCONFIG_H
