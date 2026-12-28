/*
 *  Display_ESP32.cpp - obraz C64 na ESP32-S3 (zamiast Display.cpp z SDL)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *  Na podstawie src/Display.cpp, Frodo (github.com/cebix/frodo4) Copyright (C) Christian Bauer, GPL v2 lub nowsza
 *
 *  VIC rysuje do bufora 8-bitowego (DISPLAY_X x DISPLAY_Y = 384x272).
 *  Update() przekazuje gotowa klatke do ESP32_DisplayFrame() (lcd_ESP32.cpp).
 */

#include "sysdeps.h"

#include "Display.h"
#include "C64.h"
#include "IEC.h"
#include "Prefs.h"
#include "log_ESP32.h"
#include "esp32_platform.h"
#include "shot_ESP32.h"

#include <esp_heap_caps.h>
#include <esp_memory_utils.h>

#include <utility>


namespace chrono = std::chrono;


// Drive LED display states (as in Display.cpp)
enum {
	LED_OFF = DRVLED_OFF,
	LED_ON = DRVLED_ON,
	LED_ERROR_OFF = DRVLED_ERROR_OFF,
	LED_ERROR_ON = DRVLED_ERROR_ON,
	LED_FLASH_ON = DRVLED_ERROR_FLASH,
	LED_FLASH_OFF
};


// C64 color palettes (from Display.cpp, "Pepto" and "Colodore")
static const uint8_t palette_pepto_red[16] = {
	0x00, 0xff, 0x86, 0x4c, 0x88, 0x35, 0x20, 0xcf, 0x88, 0x40, 0xcb, 0x34, 0x68, 0x8b, 0x68, 0xa1
};
static const uint8_t palette_pepto_green[16] = {
	0x00, 0xff, 0x19, 0xc1, 0x17, 0xac, 0x07, 0xf2, 0x3e, 0x2a, 0x55, 0x34, 0x68, 0xff, 0x4a, 0xa1
};
static const uint8_t palette_pepto_blue[16] = {
	0x00, 0xff, 0x01, 0xe3, 0xbd, 0x0a, 0xc0, 0x2d, 0x00, 0x00, 0x37, 0x34, 0x68, 0x59, 0xff, 0xa1
};
static const uint8_t palette_colodore_red[16] = {
	0x00, 0xff, 0x81, 0x75, 0x8e, 0x56, 0x2e, 0xed, 0x8e, 0x55, 0xc4, 0x4a, 0x7b, 0xa9, 0x70, 0xb2
};
static const uint8_t palette_colodore_green[16] = {
	0x00, 0xff, 0x33, 0xce, 0x3c, 0xac, 0x2c, 0xf1, 0x50, 0x38, 0x6c, 0x4a, 0x7b, 0xff, 0x6d, 0xb2
};
static const uint8_t palette_colodore_blue[16] = {
	0x00, 0xff, 0x38, 0xc8, 0x97, 0x4d, 0x9b, 0x71, 0x29, 0x00, 0x71, 0x4a, 0x7b, 0x9f, 0xeb, 0xb2
};


/*
 *  Hook for LCD driver (weak, empty by default)
 */

__attribute__((weak)) void ESP32_DisplayFrame(const uint8_t * pixels, const uint16_t * palette)
{
}

static const uint16_t * current_palette = nullptr;

const uint16_t * ESP32_DisplayPalette()
{
	return current_palette;
}


/*
 *  Display constructor
 */

Display::Display(C64 * c64) : the_c64(c64)
{
	speedometer_string[0] = '\0';

	// 8-bit indexed pixel buffer for VIC, internal RAM is much faster than PSRAM
	const size_t size = DISPLAY_X * DISPLAY_Y;
	vic_pixels = (uint8_t *) heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
	if (vic_pixels == nullptr) {
		LOGE("display", "brak miejsca w SRAM, bufor VIC w PSRAM (wolniej)\n");
		vic_pixels = (uint8_t *) heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
	}
	if (vic_pixels == nullptr) {
		error_and_quit("Cannot allocate VIC bitmap");
	}
	memset(vic_pixels, 0, size);
	current_palette = palette;
	LOGF_DISPLAY("bufor VIC %ux%u (%u B) w %s\n", DISPLAY_X, DISPLAY_Y, (unsigned) size,
	       esp_ptr_external_ram(vic_pixels) ? "PSRAM" : "SRAM");

#if LCD_DOUBLE_BUFFER
	// Second buffer: the LCD sends a finished frame while the VIC draws the next one
	// into the other buffer (no torn picture, as in the old Esp32C64Emulator)
	lcd_pixels = (uint8_t *) heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
	if (lcd_pixels != nullptr) {
		memset(lcd_pixels, 0, size);
		LOGF_DISPLAY("podwojny bufor obrazu: drugi bufor w PSRAM\n");
	} else {
		LOGE("display", "brak PSRAM na drugi bufor - pojedynczy bufor\n");
	}
#endif

	init_colors(ThePrefs.Palette);

	for (unsigned i = 0; i < 4; ++i) {
		led_state[i] = LED_OFF;
	}
	for (unsigned i = 0; i < NUM_NOTIFICATIONS; ++i) {
		notes[i].active = false;
	}
	next_note = 0;

	button_mapping = ThePrefs.SelectedButtonMapping();
}


Display::~Display()
{
	heap_caps_free(vic_pixels);
	heap_caps_free(lcd_pixels);
}


void Display::error_and_quit(const std::string & msg) const
{
	LOGE("display", "BLAD: %s\n", msg.c_str());
	abort();
}


void Display::Pause()
{
}


void Display::Resume()
{
}


void Display::NewPrefs(const Prefs *prefs)
{
	init_colors(prefs->Palette);
	button_mapping = prefs->SelectedButtonMapping();
}


/*
 *  Drive LEDs: only remembered, printed on change
 */

void Display::SetLEDs(int l0, int l1, int l2, int l3)
{
	if (l0 != led_state[0]) {
		LOGF_1541("LED %s\n", l0 == LED_ON ? "ON" : (l0 == LED_OFF ? "OFF" : "ERROR"));
	}
	led_state[0] = l0;
	led_state[1] = l1;
	led_state[2] = l2;
	led_state[3] = l3;
}


/*
 *  Notifications go to the serial console
 */

void Display::ShowNotification(std::string s)
{
	LOGF_FRODO("%s\n", s.c_str());
}


void Display::SetSpeedometer(int speed)
{
	// Speed statistics are collected in ESP32_FrameDone()
}


/*
 *  Frame finished
 */

void Display::Update()
{
	current_palette = palette;
	ESP32_ShotPoll(vic_pixels);		// finished frame, before the buffers are swapped
	if (lcd_pixels == nullptr) {
		ESP32_DisplayFrame(vic_pixels, palette);	// single buffer: LCD reads while VIC draws
		return;
	}
	// Double buffer: only when the LCD has finished the previous frame, the
	// finished frame goes to the LCD and the VIC draws into the other buffer
	// (VIC takes BitmapBase() at raster line 1). LCD busy = frame skipped.
	if (ESP32_LCDIdle()) {
		std::swap(vic_pixels, lcd_pixels);
		ESP32_DisplayFrame(lcd_pixels, palette);
	}
}


uint8_t * Display::BitmapBase()
{
	return vic_pixels;
}


int Display::BitmapXMod()
{
	return DISPLAY_X;
}


/*
 *  Keyboard: buttons B/SELECT/START (input_ESP32.cpp), serial console writes
 *  into the C64 keyboard buffer (main_ESP32.cpp)
 */

void Display::PollKeyboard(uint8_t *key_matrix, uint8_t *rev_matrix, uint8_t *joystick)
{
	ESP32_PollKeyboard(key_matrix, rev_matrix);
}


bool Display::NumLock()
{
	return num_locked;
}


/*
 *  Palette: VIC color index -> RGB565 (byte-swapped for SPI LCD)
 */

void Display::init_colors(int palette_prefs)
{
	memset(palette, 0, sizeof(palette));

	const uint8_t * r, * g, * b;
	if (palette_prefs == PALETTE_COLODORE) {
		r = palette_colodore_red;
		g = palette_colodore_green;
		b = palette_colodore_blue;
	} else {
		r = palette_pepto_red;
		g = palette_pepto_green;
		b = palette_pepto_blue;
	}

	for (unsigned i = 0; i < 16; ++i) {
		uint16_t c = ((r[i] & 0xf8) << 8) | ((g[i] & 0xfc) << 3) | (b[i] >> 3);
		palette[i] = (c >> 8) | (c << 8);
	}
}
