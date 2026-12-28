/*
 *  board_config.h - piny i opcje sprzetu (ESP32-S3-DevKitC-1 N16R8)
 *                   EN: hardware pins and options (ESP32-S3-DevKitC-1 N16R8)
 *
 *  RetroBreadbox - Frodo 4.5 na ESP32-S3
 *  Wszystkie zmiany pinow i opcji robimy tylko tutaj.
 *  EN: all pin and option changes are made only here.
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

// ---------------------------------------------------------------- plytka / EN: board
// Wybor plytki = piny LCD (TFT_*), karty SD (SD_*) i przycisku START. Reszta (inne przyciski, I2S) jest wspolna.
// EN: board selection = pins of the LCD (TFT_*), SD card (SD_*) and the START button. The rest (other buttons, I2S) is shared.
//   BOARD_DEVKITC - ESP32-S3-DevKitC-1 N16R8, karta SD przez SD_MMC / EN: SD card over SD_MMC
//   BOARD_SECOND  - drugie urzadzenie: bez przyciskow (sterowanie ze strony WWW), karta SD przez SPI
//                   EN: second device: no buttons (controlled from the web page), SD card over SPI
#define BOARD_DEVKITC    0
#define BOARD_SECOND     1
#define BOARD_TYPE       BOARD_SECOND

#define DPAD_DIGITAL 0
#define DPAD_ANALOG  1

// ---------------------------------------------------------------- LCD (SPI, LovyanGFX)
// Zmiana wyswietlacza = zmiana tylko tych linii.
// EN: to change the display, change only these lines.
// LCD_PANEL: klasa panelu z LovyanGFX, np. / EN: LovyanGFX panel class, e.g.
//   Panel_ILI9341  (240x320)    Panel_ILI9342 (320x240)   Panel_ST7789 (240x240 / 240x320)
//   Panel_ST7735S  (128x160)    Panel_ILI9488 (320x480)   Panel_ST7796 (320x480)
//   Panel_ILI9486  (320x480)    Panel_GC9A01  (240x240 okragly / round)
#define LCD_ENABLED      1
#define LCD_PANEL        Panel_ILI9341
#define LCD_WIDTH        240		// szerokosc panelu w pozycji naturalnej (pionowo) / EN: panel width in native (portrait) orientation
#define LCD_HEIGHT       320		// wysokosc panelu w pozycji naturalnej / EN: panel height in native orientation
#define LCD_MEM_WIDTH    LCD_WIDTH	// pamiec kontrolera (ST7789 240x240: 240) / EN: controller memory size
#define LCD_MEM_HEIGHT   LCD_HEIGHT	// (ST7789 240x240: 320)
#define LCD_OFFSET_X     0			// przesuniecie obrazu w pamieci kontrolera / EN: picture offset in controller memory
#define LCD_OFFSET_Y     0
#define LCD_ROTATION     1			// 0..3, 1 i 3 = poziomo (lustrzane: 4..7) / EN: 1 and 3 = landscape (mirrored: 4..7)
#define LCD_INVERT       0			// 1 = odwrocone kolory (czesto ST7789 / IPS) / EN: 1 = inverted colors (often ST7789 / IPS)
#define LCD_BGR          0			// 1 = zamienione R i B / EN: 1 = red and blue swapped
#define LCD_SPI_HOST     SPI2_HOST
#define LCD_SPI_FREQ     40000000	// 40 MHz ~ 32 kl/s na 320x240; 80 MHz ~ 50 kl/s (jesli panel wytrzyma) / EN: 40 MHz ~ 32 fps, 80 MHz ~ 50 fps (if the panel can take it)
#define LCD_BRIGHTNESS   255		// 0..255 (PWM na TFT_BL) / EN: 0..255 (PWM on TFT_BL)

// Piny LCD osobno dla kazdej plytki (BOARD_TYPE). Podswietlenie wlacza stan wysoki.
// EN: LCD pins for each board (BOARD_TYPE). The backlight is active high.
#if BOARD_TYPE == BOARD_DEVKITC
#define TFT_MOSI        11
#define TFT_SCLK        12
#define TFT_MISO        13			// -1 gdy nie podlaczony / EN: -1 = not connected
#define TFT_CS          46
#define TFT_DC          10
#define TFT_RST          9			// -1 gdy brak / EN: -1 = none
#define TFT_BL          14			// -1 gdy podswietlenie na stale / EN: -1 = backlight always on
#elif BOARD_TYPE == BOARD_SECOND
#define TFT_MOSI        11
#define TFT_SCLK        12
#define TFT_MISO        -1			// -1 gdy nie podlaczony / EN: -1 = not connected
#define TFT_CS          10
#define TFT_DC           9
#define TFT_RST         14			// -1 gdy brak / EN: -1 = none
#define TFT_BL          21			// -1 gdy podswietlenie na stale / EN: -1 = backlight always on
#else
#error "Nieznana plytka: ustaw BOARD_TYPE w board_config.h / Unknown board: set BOARD_TYPE in board_config.h"
#endif

// Obraz C64 ma 384x272 (z ramka). Na mniejszym LCD wycinany jest srodek,
// na wiekszym obraz jest wysrodkowany. Przesuniecie wycinka:
// EN: the C64 picture is 384x272 (with border). A smaller LCD shows the cut-out centre,
//     a bigger one shows it centred. Shift of the cut-out:
#define LCD_SRC_SHIFT_X  0
#define LCD_SRC_SHIFT_Y  0
// 1 = podwojny bufor obrazu (drugi bufor 104 KB w PSRAM): LCD wysyla gotowa klatke,
//     a VIC rysuje nastepna w drugim buforze - bez "rwania" obrazu i kresek przy przewijaniu
//     (tak dzialal stary Esp32C64Emulator); 0 = jeden bufor (LCD czyta w trakcie rysowania)
// EN: 1 = double buffer (second 104 KB buffer in PSRAM): the LCD sends a finished frame while
//     VIC draws the next one - no tearing or stripes when scrolling (as in the old Esp32C64Emulator);
//     0 = single buffer (the LCD reads while VIC is drawing)
#define LCD_DOUBLE_BUFFER 1

// ---------------------------------------------------------------- przyciski / EN: buttons
// Przycisk = pin GPIO do GND (wewnetrzny pull-up), -1 = brak przycisku.
// Unikaj pinow zajetych: 4,5,6 (I2S), piny LCD (TFT_* wyzej), 19/20 (USB), 26..37 (flash/PSRAM).
// EN: button = GPIO pin to GND (internal pull-up), -1 = no button.
//     Avoid used pins: 4,5,6 (I2S), LCD pins (TFT_* above), 19/20 (USB), 26..37 (flash/PSRAM).
#define DPAD_MODE        DPAD_DIGITAL	// DPAD_DIGITAL (4 przyciski) / DPAD_ANALOG (2 piny ADC jak Odroid-GO) / EN: 4 buttons or 2 ADC pins like Odroid-GO
#define BTN_UP            1
#define BTN_DOWN          2
#define BTN_LEFT         39
#define BTN_RIGHT        40
#define DPAD_ADC_X        1				// tylko DPAD_ANALOG: os X (ADC1, GPIO1..10) / EN: DPAD_ANALOG only: X axis
#define DPAD_ADC_Y        2				// os Y / EN: Y axis
#define BTN_A            16				// FIRE
#define BTN_B            18
#define BTN_SELECT       41
#if BOARD_TYPE == BOARD_SECOND
#define BTN_START         8				// 7 = SCLK karty SD / EN: 7 = SD card SCLK
#else
#define BTN_START         7
#endif
#define BTN_MENU         15				// otwiera / zamyka NAV / EN: opens / closes NAV
#define BTN_MUTE          0				// wycisza / wlacza dzwiek (GPIO0 = przycisk BOOT na DevKitC) / EN: sound off / on (GPIO0 = BOOT button)
#define BTN_KBD          17				// klawiatura C64 na LCD: pokaz / ukryj (tylko w trakcie emulacji), -1 = brak / EN: show / hide the LCD keyboard (only while a game runs), -1 = none

// Klawisze C64 pod przyciskami (nazwy jak w Frodo: "SPACE", "RETURN", "F1", "RUN/STOP", "Y", ...)
// EN: C64 keys on the buttons (Frodo key names: "SPACE", "RETURN", "F1", "RUN/STOP", "Y", ...)
#define BTN_B_KEY        "SPACE"
#define BTN_SELECT_KEY   "F1"
#define BTN_START_KEY    "RETURN"

// ---------------------------------------------------------------- WiFi (strona WWW: joystick, przyciski, gry / EN: web page: joystick, buttons, games)
// Gdy WIFI_SSID jest pusty albo polaczenie sie nie uda w 15 s, ESP32 tworzy wlasna siec (AP).
// SSID/haslo mozna tez wpisac w data/64Emu/wifi.cfg (ssid = ..., password = ...), wtedy nie ma ich w kodzie.
// EN: when WIFI_SSID is empty or the connection fails within 15 s, the ESP32 creates its own network (AP).
//     SSID/password can also be put in data/64Emu/wifi.cfg (ssid = ..., password = ...), then they are not in the code.
#define WIFI_ENABLED      1
#define WIFI_SSID         ""			// Twoja siec WiFi (puste = tylko AP) / EN: your WiFi network (empty = AP only)
#define WIFI_PASSWORD     ""
#define WIFI_AP_SSID      "RetroBreadbox"	// siec tworzona przez ESP32 / EN: network created by the ESP32
#define WIFI_AP_PASSWORD  ""	// min. 8 znakow, puste = siec otwarta / EN: min. 8 characters, empty = open network
#define WIFI_HOSTNAME     "c64"			// http://c64.local
#define WIFI_CONFIG_FILE  MAIN_PATH "/wifi.cfg"
// 1 = strona PAD (przyciski urzadzenia) jest w menu i w skrotach na gorze strony WWW,
// 0 = ukryta, do sterowania zostaja JOY 1 i JOY 2 (i KLAWIATURA)
// EN: 1 = the PAD page (device buttons) is in the web menu and header shortcuts,
//     0 = hidden, JOY 1 and JOY 2 (and KEYBOARD) remain
#define WEB_PAD_ENABLED   1
#define WEB_CONFIG_FILE   MAIN_PATH "/web.cfg"	// ustawienia JOY 1 / JOY 2 / PAD (przycisk Zapamietaj) / EN: JOY 1 / JOY 2 / PAD page settings (Remember button)

// ---------------------------------------------------------------- dzwiek (zewnetrzny DAC I2S, np. MAX98357A / PCM5102A) / EN: sound (external I2S DAC)
#define I2S_DOUT         4
#define I2S_BCLK         5
#define I2S_LRC          6
#define AUDIO_ENABLED    1		// 0 = SID liczony, ale bez wyjscia I2S / EN: 0 = SID emulated, but no I2S output
#define ESP32_SAMPLE_FREQ 22050	// czestotliwosc probkowania SID (Hz) / EN: SID sample rate (Hz)
#define AUDIO_VOLUME_DEFAULT 9		// glosnosc 0..12 (zmiana w NAV -> Ustawienia) / EN: volume 0..12 (change in NAV -> Settings)

// ---------------------------------------------------------------- jezyk / EN: language
// Jezyk NAV i strony WWW: LANG_PL, LANG_EN, LANG_ES, LANG_FR, LANG_DE albo LANG_CS (napisy: lang_xx.h).
// To jest jezyk domyslny: gdy w esp32.cfg jest "lang = ..." (zmiana w NAV -> Ustawienia), wygrywa esp32.cfg.
// EN: language of NAV and the web page: LANG_PL, LANG_EN, LANG_ES, LANG_FR, LANG_DE or LANG_CS (strings: lang_xx.h).
//     This is the default: when esp32.cfg has "lang = ..." (changed in NAV -> Settings), esp32.cfg wins.
#define UI_LANGUAGE      LANG_PL

// ---------------------------------------------------------------- pliki / EN: files
// Skad program bierze pliki (ROM-y, gry, zapisy, ustawienia):
//   STORAGE_FLASH - LittleFS we flash, obraz z katalogu data/ (pio run -t buildfs / uploadfs)
//   STORAGE_SD    - karta SD (FAT32) przez SD_MMC albo SPI (SD_BUS); na karte skopiuj zawartosc data/
//                   (katalog MAIN_DIR). Bez karty program uzywa LittleFS z flash.
// EN: where the program takes its files from (ROMs, games, save states, settings):
//   STORAGE_FLASH - LittleFS in flash, image from the data/ folder (pio run -t buildfs / uploadfs)
//   STORAGE_SD    - SD card (FAT32) over SD_MMC or SPI (SD_BUS); copy the contents of data/ to the card
//                   (the MAIN_DIR folder). Without a card the program uses LittleFS in flash.
#define STORAGE_FLASH    0
#define STORAGE_SD       1
#define STORAGE_SOURCE   STORAGE_SD

// Katalog programu na karcie SD i we flash: sa w nim roms/, games/, saves/, screenshots/, wifi.cfg i pozostale .cfg.
// Zaczyna sie od "/", np. "/64Emu"; "" = katalog glowny. Katalog w data/ musi miec te sama nazwe (data/64Emu).
// EN: program folder on the SD card and in flash: it holds roms/, games/, saves/, screenshots/, wifi.cfg and the other .cfg files.
//     Starts with "/", e.g. "/64Emu"; "" = root folder. The folder in data/ must have the same name (data/64Emu).
#define MAIN_DIR         "/64Emu"

// Karta SD (tylko STORAGE_SD), osobno dla kazdej plytki (BOARD_TYPE). SD_BUS = sposob podlaczenia:
//   SD_BUS_MMC - SD_MMC, 1 albo 4 bity (CLK, CMD, D0..D3); dziala na dowolnych pinach GPIO.
//                Karta potrzebuje pull-up ~10k na CMD i D0..D3 (wiekszosc modulow SD je ma).
//   SD_BUS_SPI - SPI (SCLK, MOSI, MISO, CS) na osobnej magistrali SPI3, LCD zostaje na SPI2.
// Wolne piny DevKitC-1: 3, 8, 21, 38, 42, 45, 47, 48 (38 albo 48 = dioda RGB na DevKitC-1,
// 3 i 45 to piny "strapping" - nie podciagaj ich do GND przy starcie).
// EN: SD card (STORAGE_SD only), separate for each board (BOARD_TYPE). SD_BUS = how it is wired:
//       SD_BUS_MMC - SD_MMC, 1 or 4 bits (CLK, CMD, D0..D3); works on any GPIO pins.
//                    The card needs ~10k pull-ups on CMD and D0..D3 (most SD modules have them).
//       SD_BUS_SPI - SPI (SCLK, MOSI, MISO, CS) on its own bus SPI3, the LCD stays on SPI2.
//     Free pins on the DevKitC-1: 3, 8, 21, 38, 42, 45, 47, 48 (38 or 48 = RGB LED on DevKitC-1,
//     3 and 45 are strapping pins - do not pull them to GND at boot).
#define SD_BUS_MMC       0
#define SD_BUS_SPI       1
#if BOARD_TYPE == BOARD_DEVKITC
#define SD_BUS           SD_BUS_MMC
#define SD_MMC_1BIT       1		// 1 = tryb 1-bitowy (CLK, CMD, D0), 0 = 4-bitowy (szybszy, + D1..D3) / EN: 1 = 1-bit mode, 0 = 4-bit (faster, + D1..D3)
#define SD_MMC_CLK       21
#define SD_MMC_CMD       42
#define SD_MMC_D0        47
#define SD_MMC_D1         8		// tylko tryb 4-bitowy / EN: 4-bit mode only
#define SD_MMC_D2         3		// tylko tryb 4-bitowy / EN: 4-bit mode only
#define SD_MMC_D3        48		// tylko tryb 4-bitowy / EN: 4-bit mode only
#define SD_MMC_FREQ_KHZ  20000		// 20000 = 20 MHz (pewne), 40000 = 40 MHz (szybsze, krotkie przewody) / EN: 20 MHz (safe), 40 MHz (faster, short wires)
#elif BOARD_TYPE == BOARD_SECOND
#define SD_BUS           SD_BUS_SPI
#define SD_SPI_SCLK       7
#define SD_SPI_MOSI      38
#define SD_SPI_MISO      13
#define SD_SPI_CS         3
#define SD_SPI_FREQ_KHZ  20000		// 20 MHz; przy bledach karty zmniejsz, np. 10000 / EN: 20 MHz; lower it on card errors, e.g. 10000
#endif

// Pin karty SD zajety przez LCD, dzwiek albo przycisk = blad kompilacji
// EN: SD card pin already used by the LCD, sound or a button = compile error
#if STORAGE_SOURCE == STORAGE_SD
#define PIN_IS_LCD(p)  (LCD_ENABLED && ((p) == TFT_MOSI || (p) == TFT_SCLK || (p) == TFT_MISO || (p) == TFT_CS || \
                        (p) == TFT_DC || (p) == TFT_RST || (p) == TFT_BL))
#define PIN_IS_I2S(p)  (AUDIO_ENABLED && ((p) == I2S_DOUT || (p) == I2S_BCLK || (p) == I2S_LRC))
#define PIN_IS_DPAD(p) ((DPAD_MODE == DPAD_DIGITAL && ((p) == BTN_UP || (p) == BTN_DOWN || (p) == BTN_LEFT || (p) == BTN_RIGHT)) || \
                        (DPAD_MODE == DPAD_ANALOG && ((p) == DPAD_ADC_X || (p) == DPAD_ADC_Y)))
#define PIN_IS_BTN(p)  (PIN_IS_DPAD(p) || (p) == BTN_A || (p) == BTN_B || (p) == BTN_SELECT || (p) == BTN_START || \
                        (p) == BTN_MENU || (p) == BTN_MUTE || (p) == BTN_KBD)
#define PIN_IS_USED(p) (PIN_IS_LCD(p) || PIN_IS_I2S(p) || PIN_IS_BTN(p))
#if SD_BUS == SD_BUS_SPI
#if PIN_IS_USED(SD_SPI_SCLK) || PIN_IS_USED(SD_SPI_MOSI) || PIN_IS_USED(SD_SPI_MISO) || PIN_IS_USED(SD_SPI_CS)
#error "Pin karty SD (SD_SPI_*) jest zajety przez LCD, I2S albo przycisk - zmien go w board_config.h / SD card pin is already used"
#endif
#elif PIN_IS_USED(SD_MMC_CLK) || PIN_IS_USED(SD_MMC_CMD) || PIN_IS_USED(SD_MMC_D0) || \
    (! SD_MMC_1BIT && (PIN_IS_USED(SD_MMC_D1) || PIN_IS_USED(SD_MMC_D2) || PIN_IS_USED(SD_MMC_D3)))
#error "Pin karty SD (SD_MMC_*) jest zajety przez LCD, I2S albo przycisk - zmien go w board_config.h / SD card pin is already used"
#endif
#endif

#if STORAGE_SOURCE == STORAGE_SD
#define FS_MOUNT_POINT  "/sd"				// karta SD (albo LittleFS, gdy karty brak) / EN: SD card (or LittleFS when there is no card)
#else
#define FS_MOUNT_POINT  "/littlefs"			// LittleFS z katalogu data/ / EN: LittleFS from the data/ folder
#endif
#define MAIN_PATH       FS_MOUNT_POINT MAIN_DIR		// wszystkie pliki programu / EN: all files of the program
#define ROM_DIR         MAIN_PATH "/roms"	// tu szukamy Basic/Kernal/Char/1541 / EN: where Basic/Kernal/Char/1541 are searched
#define PREFS_FILE      MAIN_PATH "/frodo.cfg"	// ustawienia Frodo (zapisuje NAV) / EN: Frodo settings (saved by NAV)
#define SETTINGS_FILE   MAIN_PATH "/esp32.cfg"	// ustawienia ESP32: glosnosc, jasnosc, jezyk (zapisuje NAV) / EN: ESP32 settings: volume, brightness, language (saved by NAV)
#define GAMES_DIR       MAIN_PATH "/games"		// gry: .d64 .g64 .x64 .t64 .prg .crt .tap (data/64Emu/games) / EN: games
#define SAVES_DIR       MAIN_PATH "/saves"		// zapisy stanu z NAV / EN: save states from NAV
#define NAV_SAVE_SLOTS   4
#define SHOTS_DIR       MAIN_PATH "/screenshots"	// okladki gier: <plik gry>.png, np. Giana.d64.png / EN: game covers: <game file>.png, e.g. Giana.d64.png

// 1 = gdy brak plikow, uzyj ROM-ow wbudowanych w kod (src/*_ROM.h z github.com/cebix/frodo4 trzeba
//     wtedy skopiowac do frodo/); 0 = tylko pliki z data/64Emu/roms
// EN: 1 = when ROM files are missing, use ROMs built into the code (copy src/*_ROM.h from github.com/cebix/frodo4
//     to frodo/ first); 0 = only files from data/64Emu/roms
#define FRODO_BUILTIN_ROMS 0

// ---------------------------------------------------------------- emulacja / EN: emulation
#define EMU_CORE            1		// rdzen dla emulatora (rdzen 0: audio, logi, potem LCD/WiFi) / EN: CPU core for the emulator (core 0: audio, logs, LCD, WiFi)
#define EMU_TASK_STACK  16384

// ---------------------------------------------------------------- logi na port szeregowy / EN: serial console logs
// Kazda grupa logow ma swoj przelacznik. Napis to znacznik w logu: LOG_NAV "nav" -> "[nav] otwarte".
// Zakomentuj linie (//#define ...), a program nie bedzie mial w ogole kodu tej grupy logow.
// EN: every log group has its own switch. The string is the tag in the log: LOG_NAV "nav" -> "[nav] otwarte".
//     Comment out a line (//#define ...) and the program has no code at all for that log group.
#define LOG_SYS      "sys"		// start: CPU, pamiec SRAM/PSRAM, rdzen emulatora, naglowek z wersja / EN: boot: CPU, SRAM/PSRAM, emulator core, version banner
#define LOG_FS       "fs"		// LittleFS / karta SD: zamontowane, rozmiar / EN: LittleFS / SD card mounted, size
#define LOG_ROM      "rom"		// lista plikow w roms/, wybrane ROM-y / EN: files in roms/, chosen ROMs
#define LOG_PREFS    "prefs"	// wczytanie frodo.cfg / EN: frodo.cfg loaded
#define LOG_DISPLAY  "display"	// bufor VIC, podwojny bufor / EN: VIC buffer, double buffer
#define LOG_LCD      "lcd"		// panel, rozdzielczosc, SPI / EN: panel, resolution, SPI
#define LOG_AUDIO    "audio"	// I2S, MUTE wlaczony / wylaczony / EN: I2S, mute on / off
#define LOG_INPUT    "input"	// piny przyciskow przy starcie / EN: button pins at boot
//#define LOG_KBD      "klaw"		// klawiatura na LCD wlaczona / wylaczona / EN: LCD keyboard on / off
//#define LOG_NAV      "nav"		// menu NAV: otwarte/zamkniete, start gier, zapisy stanu, ustawienia, jezyk / EN: NAV open/closed, games started, save states, settings, language
#define LOG_WIFI     "wifi"		// WiFi: siec, adres, wgrywanie / usuwanie plikow, polaczenie strony / EN: network, address, file upload / delete, web page connected
#define LOG_FRODO    "frodo"	// komunikaty emulatora Frodo (start C64, powiadomienia) / EN: Frodo emulator messages (C64 start, notifications)
//#define LOG_1541     "1541"		// dioda stacji 1541 (ON/OFF przy kazdej zmianie - duzo linii przy wczytywaniu) / EN: 1541 drive LED (ON/OFF on every change - many lines while loading)
#define LOG_STAT     "stat"		// co LOG_INTERVAL_MS: klatki/s, predkosc C64, LCD kl/s, wolna SRAM / EN: every LOG_INTERVAL_MS: frames/s, C64 speed, LCD fps, free SRAM
#define LOG_INTERVAL_MS  3000	//   co ile log [stat] (ms) / EN: [stat] interval (ms)
//#define LOG_SCREEN   "ekran"	// tekst z ekranu C64 ($0400), sprawdzany co 1 s, wypisany gdy sie zmieni / EN: C64 text screen, checked every 1 s, printed when it changes
#define LOG_SCREEN_TEXT      1	//   1 = tylko gdy C64 czeka na tekst w BASIC (miga kursor), 2 = zawsze / EN: 1 = only when BASIC waits for input (cursor blinks), 2 = always
#define LOG_ERRORS           1	// bledy i ostrzezenia (BLAD / UWAGA) z kazdej grupy, nawet gdy grupa jest wylaczona / EN: errors and warnings of every group, even when the group is off

// ---------------------------------------------------------------- klawiatura C64 / EN: C64 keyboard
#define SERIAL_KEYBOARD      0		// 1 = tekst wpisany w konsoli (UART / USB) trafia do klawiatury C64, 0 = wylaczone / EN: 1 = text typed in the serial console goes to the C64 keyboard, 0 = off
#define EMUL_1541_PROC       0		// 1 = pelna emulacja procesora 1541 (wolniej przy wczytywaniu) / EN: 1 = full 1541 CPU emulation (slower loading)

#endif // ndef BOARD_CONFIG_H
