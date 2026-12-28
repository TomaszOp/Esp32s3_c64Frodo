/*
 *  main_ESP32.cpp - program glowny na ESP32-S3 (zamiast main.cpp z SDL/GTK)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *  Na podstawie src/main.cpp, Frodo (github.com/cebix/frodo4) Copyright (C) Christian Bauer, GPL v2 lub nowsza
 *
 *  - montuje LittleFS (katalog data/ projektu) albo karte SD, szuka ROM-ow w ROM_DIR
 *  - uruchamia C64 jako zadanie na rdzeniu EMU_CORE
 *  - co LOG_INTERVAL_MS wypisuje na port szeregowy predkosc i tekst z ekranu C64
 *  - tekst wpisany w monitorze portu szeregowego trafia do bufora klawiatury C64
 *  - przyciski: input_ESP32.cpp, menu NAV: nav_ESP32.cpp, WiFi: wifi_ESP32.cpp
 */

#include <Arduino.h>
#include <LittleFS.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>

#include <dirent.h>
#include <sys/stat.h>
#include <atomic>
#include <mutex>
#include <string>

#include "sysdeps.h"

#include "main.h"
#include "C64.h"
#include "Prefs.h"
#include "Version.h"
#include "version_ESP32.h"
#include "log_ESP32.h"
#include "esp32_platform.h"


// setup() runs in the Arduino loop task: more stack for reading prefs, LittleFS etc.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

// Global variables (as in main.cpp)
Frodo * TheApp = nullptr;
C64 * TheC64 = nullptr;


/*
 *  Frodo application object (no command line, no prefs editor on ESP32)
 */

void Frodo::ProcessArgs(int argc, char ** argv)
{
}

int Frodo::ReadyToRun()
{
	TheC64 = new C64;
	LOGF_FRODO("C64 utworzony, start emulacji. Wolna pamiec: SRAM %u B, PSRAM %u B\n",
	       (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
	       (unsigned) heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
	return TheC64->Run();
}

// Frodo::RunPrefsEditor() = menu NAV, see nav_ESP32.cpp


/*
 *  ROM files: search ROM_DIR by name and size (case does not matter)
 *    basic* 8192 B, kernal* 8192 B, char* 4096 B, *1541* 16384 B
 */

static int roms_missing = 0;

static std::string find_rom(const char * key, long size)
{
	DIR * d = opendir(ROM_DIR);
	if (d == nullptr) {
		return "";
	}
	std::string found;
	while (struct dirent * e = readdir(d)) {
		std::string name = e->d_name;
		std::string lower = name;
		for (auto & c : lower) c = tolower(c);
		if (lower.find(key) == std::string::npos) {
			continue;
		}
		std::string path = std::string(ROM_DIR) + "/" + name;
		struct stat st;
		if (stat(path.c_str(), &st) == 0 && st.st_size == size) {
			found = path;
			break;
		}
	}
	closedir(d);
	return found;
}

static void list_roms()
{
	DIR * d = opendir(ROM_DIR);
	if (d == nullptr) {
		LOGE("rom", "BRAK katalogu %s - skopiuj zawartosc data/ na karte SD albo do flash (pio run -t uploadfs)\n", ROM_DIR);
		return;
	}
#ifdef LOG_ROM
	LOGF_ROM("pliki w %s:\n", ROM_DIR);
	while (struct dirent * e = readdir(d)) {
		std::string path = std::string(ROM_DIR) + "/" + e->d_name;
		struct stat st;
		if (stat(path.c_str(), &st) == 0) {
			LOGF_ROM("  %-40s %6ld B\n", e->d_name, (long) st.st_size);
		}
	}
#endif
	closedir(d);
}

void ESP32_ROMMissing(const char * which, const char * path)
{
	++roms_missing;
	LOGE("rom", "BLAD: brak ROM-u %s (%s) - C64 nie wystartuje poprawnie\n", which, *path ? path : "nie znaleziono pliku");
}

static void setup_rom_paths()
{
	list_roms();

	ROMPaths p;
	p.BasicROMPath  = find_rom("basic", BASIC_ROM_SIZE);
	p.KernalROMPath = find_rom("kernal", KERNAL_ROM_SIZE);
	p.CharROMPath   = find_rom("char", CHAR_ROM_SIZE);
	p.DriveROMPath  = find_rom("1541", DRIVE_ROM_SIZE);

	LOGF_ROM("Basic : %s\n", p.BasicROMPath.empty()  ? "-- brak (basic*, 8192 B)"  : p.BasicROMPath.c_str());
	LOGF_ROM("Kernal: %s\n", p.KernalROMPath.empty() ? "-- brak (kernal*, 8192 B)" : p.KernalROMPath.c_str());
	LOGF_ROM("Char  : %s\n", p.CharROMPath.empty()   ? "-- brak (char*, 4096 B)"   : p.CharROMPath.c_str());
	LOGF_ROM("1541  : %s\n", p.DriveROMPath.empty()  ? "-- brak (*1541*, 16384 B)" : p.DriveROMPath.c_str());

	ThePrefs.ROMSetDefs["ESP32"] = p;
	ThePrefs.ROMSet = "ESP32";

	// Without 1541 ROM use the fast IEC emulation (no 1541 CPU)
	if (p.DriveROMPath.empty() && ThePrefs.Emul1541Proc) {
		LOGF_ROM("brak ROM-u 1541 -> Emul1541Proc wylaczone\n");
		ThePrefs.Emul1541Proc = false;
	}
}


/*
 *  Frame statistics (called by emulator task in C64::vblank())
 */

#ifdef LOG_STAT
static std::atomic<uint32_t> stat_frames{0};
static std::atomic<uint64_t> stat_us{0};
static std::atomic<uint32_t> stat_max_us{0};

void ESP32_FrameDone(int elapsed_us)
{
	// elapsed_us from C64::vblank() is negative when the speed limit is on
	// (frame_start is already the start of the next frame), so measure the
	// real time between two frames here
	static int64_t last_us = 0;
	int64_t now = esp_timer_get_time();
	int64_t interval = last_us ? now - last_us : 0;
	last_us = now;
	if (interval <= 0 || interval > 10000000) {
		return;		// first frame or emulator was stopped
	}

	stat_frames++;
	stat_us += interval;
	if ((uint32_t) interval > stat_max_us) {
		stat_max_us = interval;
	}
}
#else
void ESP32_FrameDone(int) {}		// no [stat] log: nothing to measure
#endif


void * ESP32_AllocFast(size_t size)
{
	void * p = heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
	return p ? p : heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}


void * ESP32_AllocSlow(size_t size)
{
	void * p = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
	return p ? p : malloc(size);
}


/*
 *  Serial console: C64 screen text and keyboard buffer
 */

#ifdef LOG_SCREEN
static char screen_to_ascii(uint8_t c)
{
	c &= 0x7f;						// ignore reverse
	if (c == 0) return '@';
	if (c >= 1 && c <= 26) return 'A' + c - 1;
	if (c >= 0x20 && c <= 0x3f) return c;
	if (c == 0x1b) return '[';
	if (c == 0x1d) return ']';
	return '.';
}

static void print_screen(bool force)
{
	static uint32_t last_hash = 0;
	const uint8_t * scr = TheC64->RAM + 0x0400;

	uint32_t hash = 2166136261u;
	for (int i = 0; i < 1000; ++i) {
		hash = (hash ^ (scr[i] & 0x7f)) * 16777619u;	// without reverse bit: blinking cursor is no change
	}
	if (hash == last_hash && ! force) {
		return;
	}

#if LOG_SCREEN_TEXT == 1
	// Only when the C64 waits for typing in BASIC: cursor is on ($CC = 0)
	// and the BASIC screen is in use. Games would flood the console.
	const bool waiting = TheC64->RAM[0xcc] == 0 && TheC64->RAM[0x288] == 0x04;	// cursor on, screen at $0400
	if (! waiting && ! force) {
		return;
	}
#endif
	last_hash = hash;

	LOGF_SCREEN("----------------------------------------\n");
	for (int y = 0; y < 25; ++y) {
		char line[41];
		for (int x = 0; x < 40; ++x) {
			line[x] = screen_to_ascii(scr[y * 40 + x]);
		}
		int len = 40;
		while (len > 0 && line[len - 1] == ' ') --len;
		line[len] = 0;
		if (len) LOGF_SCREEN("%s\n", line);
	}
	LOGF_SCREEN("----------------------------------------\n");
}
#endif // LOG_SCREEN

static std::mutex type_mutex;
static std::string type_queue;		// ASCII waiting for the C64 keyboard buffer

void ESP32_TypeText(const std::string & text)
{
	std::lock_guard<std::mutex> lock(type_mutex);
	type_queue += text;
}

static void serial_to_keyboard()
{
	static bool last_cr = false;
	std::string in;
	auto read_port = [&](Stream & port) {
		while (port.available()) {
			int ch = port.read();
			if (ch == '\n' && last_cr) { last_cr = false; continue; }
			last_cr = (ch == '\r');
			in += (char) ch;
		}
	};
#if SERIAL_KEYBOARD
	read_port(Serial);		// native USB (USB CDC)
#if ARDUINO_USB_CDC_ON_BOOT
	read_port(Serial0);		// UART0 (USB-UART converter on the board) - logs go to both
#endif
#else
	(void) read_port;		// SERIAL_KEYBOARD 0: console text is not typed (web "tekst" still is)
#endif
	if (! in.empty()) {
		ESP32_TypeText(in);
	}

	// Feed the C64 keyboard buffer ($0277, 10 characters, count in $C6)
	uint8_t * ram = TheC64->RAM;
	std::lock_guard<std::mutex> lock(type_mutex);
	size_t used = 0;
	while (used < type_queue.size() && ram[0xc6] < 10) {
		int ch = (uint8_t) type_queue[used++];
		uint8_t petscii;
		if (ch == '\r' || ch == '\n') {
			petscii = 13;
		} else {
			if (ch >= 'a' && ch <= 'z') ch -= 32;	// C64 default mode: upper case
			if (ch < 0x20 || ch > 0x5f) continue;
			petscii = ch;
		}
		ram[0x0277 + ram[0xc6]] = petscii;
		ram[0xc6]++;
	}
	type_queue.erase(0, used);
}


/*
 *  Tasks
 */

static void emu_task(void *)
{
	TheApp = new Frodo();
	int code = TheApp->ReadyToRun();
	LOGF_FRODO("emulacja zakonczona, kod %d\n", code);
	vTaskDelete(nullptr);
}

static void log_task(void *)
{
	const uint32_t t0 = millis();
	bool wifi_started = false;
#ifdef LOG_STAT
	uint32_t last = millis();
#endif

	while (true) {
		vTaskDelay(pdMS_TO_TICKS(50));
		if (TheC64 == nullptr) {
			continue;
		}
		if (! wifi_started && millis() - t0 > 1000) {
			wifi_started = true;		// connect / start AP (driver memory was reserved in setup)
			ESP32_WiFiStart();
		}
		serial_to_keyboard();

#if defined(LOG_SCREEN) || defined(LOG_STAT)
		uint32_t now = millis();
#endif
#ifdef LOG_SCREEN
		// Screen text has its own timer, independent of the [stat] log
		static uint32_t last_screen = 0;
		if (now - last_screen >= 1000) {
			last_screen = now;
			print_screen(false);
		}
#endif
#ifdef LOG_STAT
		if (LOG_INTERVAL_MS == 0 || now - last < LOG_INTERVAL_MS) {
			continue;
		}
		const uint32_t dt = now - last;
		last = now;

		uint32_t frames = stat_frames.exchange(0);
		stat_us.exchange(0);
		uint32_t max_us = stat_max_us.exchange(0);
		uint32_t lcd = ESP32_LCDFrames();

		const double fps = frames * 1000.0 / dt;
		LOGF_STAT("%.1f klatek/s (%.0f%% predkosci C64%s), LCD %.1f kl/s, najdluzszy odstep %.1f ms, SRAM wolne %u B\n",
		       fps, fps * 2.0, ThePrefs.LimitSpeed ? "" : ", turbo", lcd * 1000.0 / dt, max_us / 1000.0,
		       (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
#endif
	}
}


/*
 *  Arduino entry points
 */

// printf()/fprintf(stderr) from Frodo go to native USB and UART0 at the same time
// (same as in Esp32C64Emulator)
static int console_write(void * cookie, const char * buf, int len)
{
	Serial.write((const uint8_t *) buf, len);	// native USB (HWCDC)
#if ARDUINO_USB_CDC_ON_BOOT
	Serial0.write((const uint8_t *) buf, len);	// UART0 (USB-UART converter on the board)
#endif
	return len;
}

static void console_init()
{
	Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
	Serial0.begin(115200);
#endif
	uint32_t t0 = millis();
	while (! Serial && millis() - t0 < 2000) delay(10);	// time to open the serial monitor

	FILE * f = funopen(nullptr, nullptr, console_write, nullptr, nullptr);
	if (f) {
		setvbuf(f, nullptr, _IOLBF, 256);
		_GLOBAL_REENT->_stdout = f;		// new FreeRTOS tasks inherit stdout/stderr
		_GLOBAL_REENT->_stderr = f;
		stdout = f;
		stderr = f;
	}
}

void setup()
{
	console_init();

#ifdef LOG_SYS
	printf("\n\n===== %s %s: %s na ESP32-S3 =====\n", APP_NAME, APP_VERSION, VERSION_STRING);
	printf("Frodo Copyright (C) Christian Bauer, GNU GPL v2\n");
#endif
	LOGF_SYS("CPU %u MHz, SRAM wolne %u B, PSRAM %u B (wolne %u B)\n",
	       (unsigned) getCpuFrequencyMhz(),
	       (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
	       (unsigned) ESP.getPsramSize(), (unsigned) ESP.getFreePsram());
	if (ESP.getPsramSize() == 0) {
		LOGE("sys", "UWAGA: brak PSRAM (sprawdz modul N16R8 / board_build.arduino.memory_type)\n");
	}

	// Small allocations go to internal SRAM, bigger ones (1541 GCR tracks ~270 KB,
	// snapshots, disk buffers) to PSRAM, so SRAM stays free for WiFi.
	// C64 RAM/ROMs and the VIC buffer ask for SRAM explicitly (ESP32_AllocFast).
	heap_caps_malloc_extmem_enable(4096);

	ESP32_StorageBegin();		// LittleFS (flash) or SD card, board_config.h STORAGE_SOURCE

	// Preferences
	struct stat st;
	if (stat(PREFS_FILE, &st) == 0) {
		ThePrefs.Load(PREFS_FILE);	// saved by NAV, defaults otherwise
		LOGF_PREFS("wczytane %s\n", PREFS_FILE);
	}
	ThePrefs.Emul1541Proc = EMUL_1541_PROC;
	setup_rom_paths();
	ESP32_NavLoadSettings();		// volume, brightness, 1541 (esp32.cfg)
	ESP32_InputInit();

	if (roms_missing == 0 && ThePrefs.SelectedROMPaths().KernalROMPath.empty()) {
		LOGE("rom", "UWAGA: brak ROM-ow, C64 pokaze pusty ekran\n");
	}

	// WiFi and LCD take their internal SRAM before the emulator (C64 RAM, VIC buffer)
	ESP32_WiFiInit();
	ESP32_LCDStart();

	LOGF_SYS("start emulatora na rdzeniu %d\n", EMU_CORE);
	xTaskCreatePinnedToCore(emu_task, "frodo", EMU_TASK_STACK, nullptr, 3, nullptr, EMU_CORE);
	xTaskCreatePinnedToCore(log_task, "frodo_log", 6144, nullptr, 1, nullptr, 0);
}

void loop()
{
	vTaskDelete(nullptr);	// all work is done in tasks
}
