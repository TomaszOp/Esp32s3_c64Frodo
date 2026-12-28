/*
 *  shot_ESP32.h - print screen gry (okladka) jako PNG w SHOTS_DIR
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  games/Great_Giana.d64 -> screenshots/Great_Giana.d64.png (podfoldery jak w games/), 320x240, 16 kolorow.
 *  Nowy obrazek zastepuje stary. Obraz jest czysty: bez menu NAV i bez klawiatury LCD.
 */

#ifndef SHOT_ESP32_H
#define SHOT_ESP32_H

#include <cstdint>
#include <string>

enum ShotResult {
	SHOT_OK,
	SHOT_NO_GAME,		// od wlaczenia nie uruchomiono zadnej gry
	SHOT_BASIC,			// gra sie skonczyla, C64 czeka w BASIC-u (force = zapisz mimo to)
	SHOT_NAV_OPEN,		// tylko WWW: NAV zatrzymuje emulacje, nie ma nowej klatki
	SHOT_ERROR,			// brak pamieci, miejsca albo blad zapisu
};

// NAV (zadanie emulatora, vblank): od razu zapisuje obraz spod menu
ShotResult ESP32_ShotTake(bool force, std::string & name);

// Strona WWW (zadanie serwera): czeka na najblizsza gotowa klatke, koduje i zapisuje
ShotResult ESP32_ShotRequest(bool force);

// Display::Update() (zadanie emulatora): gotowa klatka VIC dla ESP32_ShotRequest()
void ESP32_ShotPoll(const uint8_t * vic_pixels);

#endif // SHOT_ESP32_H
