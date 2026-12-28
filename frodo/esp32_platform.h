/*
 *  esp32_platform.h - interfejs miedzy kodem Frodo a sprzetem ESP32-S3
 *
 *  RetroBreadbox - Frodo 4.5 na ESP32-S3
 *  Implementacje: main_ESP32.cpp, audio_ESP32.cpp, Display_ESP32.cpp,
 *  lcd_ESP32.cpp, input_ESP32.cpp, nav_ESP32.cpp
 */

#ifndef ESP32_PLATFORM_H
#define ESP32_PLATFORM_H

#include <cstddef>
#include <cstdint>
#include <string>
#include "board_config.h"

// --- main_ESP32.cpp
void * ESP32_AllocSlow(size_t size);		// rzadko uzywane dane: PSRAM (gdy jest), inaczej SRAM
void * ESP32_AllocFast(size_t size);		// pamiec C64: wewnetrzny SRAM (gdy brak - PSRAM)
void ESP32_ROMMissing(const char * which, const char * path);	// ROM nie wczytany
void ESP32_FrameDone(int elapsed_us);		// koniec klatki (statystyki), elapsed = czas od poprzedniej
void ESP32_TypeText(const std::string & text);	// tekst -> bufor klawiatury C64 (port szeregowy)

// --- lcd_ESP32.cpp (LovyanGFX)
void ESP32_LCDStart();				// start zadania LCD (rdzen 0)
uint32_t ESP32_LCDFrames();
bool ESP32_LCDIdle();				// LCD wyslal ostatnia klatke (podwojny bufor obrazu)			// klatki wyslane na LCD od ostatniego wywolania
void ESP32_LCDSetBrightness(int level);		// 0..255
// Fragment obrazu C64 (384x272) widoczny na LCD - tam NAV rysuje menu
void ESP32_LCDViewport(int & x, int & y, int & w, int & h);

// --- input_ESP32.cpp: przyciski (board_config.h) + wejscie wirtualne (WiFi)
enum : uint32_t {
	IN_UP     = 1u << 0,
	IN_DOWN   = 1u << 1,
	IN_LEFT   = 1u << 2,
	IN_RIGHT  = 1u << 3,
	IN_A      = 1u << 4,		// FIRE
	IN_B      = 1u << 5,
	IN_SELECT = 1u << 6,
	IN_START  = 1u << 7,
	IN_MENU   = 1u << 8,
	IN_MUTE   = 1u << 9,
	IN_KBD    = 1u << 10,		// klawiatura C64 na LCD: pokaz / ukryj
};
// --- storage_ESP32.cpp: LittleFS (flash) albo karta SD (STORAGE_SOURCE w board_config.h)
bool ESP32_StorageBegin();				// montuje w FS_MOUNT_POINT
bool ESP32_StorageIsSD();				// true = pliki z karty SD
uint64_t ESP32_StorageTotal();
uint64_t ESP32_StorageUsed();

void ESP32_InputInit();
uint32_t ESP32_InputRead();			// przyciski fizyczne | wirtualne (bity IN_*, 1 = wcisniety)
void ESP32_InputSetVirtual(uint32_t mask);	// stan przyciskow z WiFi (strona WWW / joystick)
						// krotkie wcisniecie nie ginie; bez odswiezenia przez 1.5 s stan jest kasowany
void ESP32_InputSetWebJoy(int port, uint32_t bits);	// strona Joy 1 / Joy 2: port 1/2, bity 1 gora 2 dol 4 lewo 8 prawo 16 fire
uint8_t ESP32_PollJoystick(int port);		// 0 = port 1, 1 = port 2; bity aktywne 0 (jak CIA)

// Klawiatura C64: na LCD (nakladka) i ze strony WWW (vkbd_ESP32.cpp)
void ESP32_VKbdToggle();				// wlacz / wylacz klawiature na LCD (w najblizszej klatce)
bool ESP32_VKbdVisible();
void ESP32_VKbdFrame(uint32_t buttons);		// co klatke: przyciski IN_* (krzyzak, A, B)
void ESP32_VKbdKeys(uint8_t * key_matrix, uint8_t * rev_matrix);
const uint8_t * ESP32_VKbdOverlay(int & y0, int & w, int & h);	// dla LCD, 0xff = przezroczyste
void ESP32_VKbdOverlayDone();				// LCD wyslal klatke: bufor klawiatury znow wolny
void ESP32_WebKeys(uint64_t mask);		// strona Klawiatura: bity = kody klawiszy C64 0..63
void ESP32_WebType(const std::string & text);	// pole tekstowe strony Klawiatura: tekst jako kolejne klawisze C64
void ESP32_WebRestore();				// RESTORE (NMI)
void ESP32_PollKeyboard(uint8_t * key_matrix, uint8_t * rev_matrix);	// B/SELECT/START -> klawisze C64

// --- nav_ESP32.cpp: menu NAV (otwierane przyciskiem MENU, dziala w vblank przy zatrzymanej emulacji)
extern std::string ESP32_AutoStartFile;
extern volatile bool ESP32_NavOpen;		// NAV is on screen		// nazwa pliku dla LOAD"nazwa",8,1 (pusta = "*")
void ESP32_NavLoadSettings();			// glosnosc, jasnosc z SETTINGS_FILE
void ESP32_NavRequestRun(const std::string & path);	// uruchom gre (z WWW), wykonane w vblank
void ESP32_NavPoll();				// w vblank: wykonaj zlecenia z WWW
const std::string & ESP32_NavGamePath();	// plik ostatnio uruchomionej gry, pusty = zadna (tylko zadanie emulatora)

// --- wifi_ESP32.cpp: WiFi + strona WWW (joystick, przyciski, gry)
void ESP32_WiFiInit();				// w setup(), przed emulatorem: rezerwuje pamiec WiFi
void ESP32_WiFiStart();				// polaczenie z siecia / AP (zadanie logow)
std::string ESP32_WiFiInfo();			// np. "AP RetroBreadbox 192.168.4.1"

// --- audio_ESP32.cpp
using ESP32_AudioCallback = void (*)(void * userdata, uint8_t * buffer, int size);
bool ESP32_AudioOpen(int freq, ESP32_AudioCallback cb, void * userdata);
void ESP32_AudioClose();
void ESP32_AudioPause(bool pause);
void ESP32_AudioSetVolume(int volume);		// 0..12
int ESP32_AudioGetVolume();
void ESP32_AudioSetMute(bool mute);
bool ESP32_AudioGetMute();

// --- Display_ESP32.cpp: gotowa klatka VIC (384x272, 8 bit indeks koloru) i paleta RGB565.
// Pusta (slaba) funkcja w Display_ESP32.cpp; prawdziwa w lcd_ESP32.cpp.
void ESP32_DisplayFrame(const uint8_t * pixels, const uint16_t * palette);
const uint16_t * ESP32_DisplayPalette();		// aktualna paleta C64 (16 kolorow RGB565)

#endif // ndef ESP32_PLATFORM_H
