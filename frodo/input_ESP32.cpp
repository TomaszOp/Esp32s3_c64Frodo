/*
 *  input_ESP32.cpp - przyciski i joystick C64 na ESP32-S3
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Piny: board_config.h (BTN_*, DPAD_*). Przycisk zwiera pin do GND
 *  (wewnetrzny pull-up), -1 = brak przycisku.
 *
 *  Stan wejscia = przyciski fizyczne | wejscie wirtualne. Wejscie wirtualne
 *  (ESP32_InputSetVirtual) ustawia strona WWW przez WiFi (wifi_ESP32.cpp),
 *  wiec WiFi steruje grami i menu NAV dokladnie tak jak przyciski.
 *
 *  W grze (co klatke, z C64::poll_input()):
 *    kierunki + A  -> joystick w porcie 2 (port 1 po zamianie w NAV)
 *    B/SELECT/START -> klawisze C64 (BTN_*_KEY, domyslnie SPACE / F1 / RETURN)
 *    MENU           -> otwiera NAV
 *    MUTE           -> wycisza / wlacza dzwiek
 */

#include "sysdeps.h"

#include "main.h"
#include "C64.h"
#include "VIC.h"
#include "Prefs.h"
#include "log_ESP32.h"
#include "esp32_platform.h"

#include <driver/gpio.h>
#include <esp_timer.h>
#include <atomic>

#if DPAD_MODE == DPAD_ANALOG
#include <Arduino.h>		// analogRead()
#endif


static std::atomic<uint32_t> virtual_state{0};
static std::atomic<uint32_t> virtual_pulse{0};		// pressed since last read (short taps are not lost)
static std::atomic<int64_t> virtual_time{0};
static constexpr int64_t VIRTUAL_TIMEOUT_US = 1500000;	// page refreshes the state every 250 ms

// Web pages "Joy 1" / "Joy 2": one joystick per C64 port (active high bits)
static std::atomic<uint32_t> webjoy_state[2];
static std::atomic<uint32_t> webjoy_pulse[2];
static std::atomic<int64_t> webjoy_time[2];

void ESP32_InputSetWebJoy(int port, uint32_t bits)
{
	if (port < 1 || port > 2) return;
	const int i = port - 1;
	uint32_t old = webjoy_state[i].exchange(bits & 0x3f);
	webjoy_pulse[i] |= bits & ~old & 0x3f;		// short taps are not lost
	webjoy_time[i] = esp_timer_get_time();
}

static uint8_t webjoy_read(int i)
{
	uint32_t b = webjoy_state[i].load();
	if (b && esp_timer_get_time() - webjoy_time[i].load() > VIRTUAL_TIMEOUT_US) {
		webjoy_state[i] = b = 0;
	}
	b |= webjoy_pulse[i].fetch_and(~0x1fu) & 0x1f;	// SPACE pulse (bit 5) is read by webjoy_space()
	return (uint8_t) ~(b & 0x1f);		// CIA: active low, same bit order
}

// SPACE button on the Joy pages (bit 5 = 32 of "1:bits" / "2:bits")
static bool webjoy_space()
{
	bool down = false;
	for (int i = 0; i < 2; ++i) {
		uint32_t b = webjoy_state[i].load();
		if (b && esp_timer_get_time() - webjoy_time[i].load() > VIRTUAL_TIMEOUT_US) {
			webjoy_state[i] = b = 0;
		}
		b |= webjoy_pulse[i].fetch_and(~0x20u);
		down |= (b & 0x20) != 0;
	}
	return down;
}

struct ButtonPin {
	int pin;
	uint32_t bit;
};

static const ButtonPin button_pins[] = {
#if DPAD_MODE == DPAD_DIGITAL
	{ BTN_UP, IN_UP }, { BTN_DOWN, IN_DOWN }, { BTN_LEFT, IN_LEFT }, { BTN_RIGHT, IN_RIGHT },
#endif
	{ BTN_A, IN_A }, { BTN_B, IN_B }, { BTN_SELECT, IN_SELECT }, { BTN_START, IN_START },
	{ BTN_MENU, IN_MENU }, { BTN_MUTE, IN_MUTE }, { BTN_KBD, IN_KBD },
};


void ESP32_InputInit()
{
	for (const auto & b : button_pins) {
		if (b.pin < 0) {
			continue;
		}
		gpio_config_t cfg = {};
		cfg.pin_bit_mask = 1ULL << b.pin;
		cfg.mode = GPIO_MODE_INPUT;
		cfg.pull_up_en = GPIO_PULLUP_ENABLE;
		cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
		cfg.intr_type = GPIO_INTR_DISABLE;
		gpio_config(&cfg);
	}

#if DPAD_MODE == DPAD_ANALOG
	LOGF_INPUT("kierunki analogowo: X=GPIO%d Y=GPIO%d\n", DPAD_ADC_X, DPAD_ADC_Y);
#else
	LOGF_INPUT("kierunki: UP=%d DOWN=%d LEFT=%d RIGHT=%d\n", BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT);
#endif
	LOGF_INPUT("A(fire)=%d B=%d(%s) SELECT=%d(%s) START=%d(%s) MENU=%d MUTE=%d\n",
	       BTN_A, BTN_B, BTN_B_KEY, BTN_SELECT, BTN_SELECT_KEY, BTN_START, BTN_START_KEY, BTN_MENU, BTN_MUTE);
	LOGF_INPUT("KLAWIATURA LCD=%d\n", BTN_KBD);
}


uint32_t ESP32_InputRead()
{
	uint32_t state = 0;

	for (const auto & b : button_pins) {
		if (b.pin >= 0 && gpio_get_level((gpio_num_t) b.pin) == 0) {
			state |= b.bit;
		}
	}

#if DPAD_MODE == DPAD_ANALOG
	// Odroid-GO style resistor network: high = left/up, middle = right/down
	int x = analogRead(DPAD_ADC_X);
	int y = analogRead(DPAD_ADC_Y);
	if (x > 3072) state |= IN_LEFT; else if (x > 1024) state |= IN_RIGHT;
	if (y > 3072) state |= IN_UP;   else if (y > 1024) state |= IN_DOWN;
#endif

	uint32_t v = virtual_state.load();
	if (v && esp_timer_get_time() - virtual_time.load() > VIRTUAL_TIMEOUT_US) {
		virtual_state = v = 0;		// connection lost: release everything
	}
	// In NAV the "Joy 1" / "Joy 2" pages work too (same bits: directions + FIRE = A, SPACJA = B)
	if (ESP32_NavOpen) {
		for (int i = 0; i < 2; ++i) {
			state |= (uint8_t) ~webjoy_read(i);
		}
		if (webjoy_space()) {
			state |= IN_B;
		}
	}
	return state | v | virtual_pulse.exchange(0);
}


void ESP32_InputSetVirtual(uint32_t mask)
{
	uint32_t old = virtual_state.exchange(mask);
	virtual_pulse |= mask & ~old;
	virtual_time = esp_timer_get_time();
}


/*
 *  Called once per frame by C64::poll_input() (port 0 first)
 */

static uint32_t frame_state = 0;	// state read for the current frame
static uint32_t prev_state = 0;

uint8_t ESP32_PollJoystick(int port)
{
	static int64_t last_poll = 0;

	if (port == 0) {
		ESP32_NavPoll();				// requests from the web page (start game)
		frame_state = ESP32_InputRead();
		const int64_t now = esp_timer_get_time();
		if (now - last_poll > 100000) {
			// Emulation was paused (NAV): buttons still held from there are not new
			prev_state = frame_state;
		}
		last_poll = now;
		uint32_t pressed = frame_state & ~prev_state;
		prev_state = frame_state;

		if (pressed & IN_MENU) {
			TheC64->RequestPrefsEditor();		// NAV opens at this vblank (Frodo::RunPrefsEditor)
		}
		if (pressed & IN_MUTE) {
			ESP32_AudioSetMute(! ESP32_AudioGetMute());
		}
		if (pressed & IN_KBD) {
			ESP32_VKbdToggle();		// keyboard on the LCD: show / hide
		}

		// Keyboard on the LCD: buttons and the web pages Joy 1 / Joy 2 move the cursor
		uint32_t kb = frame_state;
		if (ESP32_VKbdVisible()) {
			for (int i = 0; i < 2; ++i) {
				kb |= (uint8_t) ~webjoy_read(i) & 0x1f;	// same bits: directions + FIRE = A
			}
			if (webjoy_space()) kb |= IN_B;			// SPACJA on Joy pages = B (close)
		}
		ESP32_VKbdFrame(kb);
	}

	if (ESP32_VKbdVisible()) {
		return 0xff;		// joystick moves the keyboard cursor, not the C64 joystick
	}

	// Frodo swaps the ports after polling (JoystickSwap), the web pages
	// "Joy 1" / "Joy 2" always mean the real C64 port 1 / 2
	const int web = ThePrefs.JoystickSwap ? 1 - port : port;
	uint8_t j = webjoy_read(web);
	if (port == 0) {
		return j;			// port 1: buttons go to port 2 (JoystickSwap in NAV moves them here)
	}

	if (frame_state & IN_UP)    j &= ~0x01;
	if (frame_state & IN_DOWN)  j &= ~0x02;
	if (frame_state & IN_LEFT)  j &= ~0x04;
	if (frame_state & IN_RIGHT) j &= ~0x08;
	if (frame_state & IN_A)     j &= ~0x10;
	return j;
}


/*
 *  Buttons mapped to C64 keys
 */

struct KeyButton {
	uint32_t bit;
	const char * name;
	int keycode;
	bool down;
};

static KeyButton key_buttons[] = {
	{ IN_B, BTN_B_KEY, -2, false },
	{ IN_SELECT, BTN_SELECT_KEY, -2, false },
	{ IN_START, BTN_START_KEY, -2, false },
};

static void set_key(uint8_t * key_matrix, uint8_t * rev_matrix, int kc, bool down)
{
	int row = kc >> 3, col = kc & 7;
	if (down) {
		key_matrix[row] &= ~(1 << col);
		rev_matrix[col] &= ~(1 << row);
	} else {
		key_matrix[row] |= (1 << col);
		rev_matrix[col] |= (1 << row);
	}
}

void ESP32_PollKeyboard(uint8_t * key_matrix, uint8_t * rev_matrix)
{
	for (auto & k : key_buttons) {
		if (k.keycode == -2) {
			k.keycode = KeycodeFromString(k.name);
			if (k.keycode >= 64) {
				k.keycode = -1;		// "PLAY" (tape) is not a matrix key
			}
			if (k.keycode < 0) {
				LOGE("input", "BLAD: nieznany klawisz C64 \"%s\" (board_config.h)\n", k.name);
			}
		}
		if (k.keycode < 0) {
			continue;
		}
		bool down = (frame_state & k.bit) != 0;
		if (k.bit == IN_B && ESP32_VKbdVisible()) down = false;	// B closes the LCD keyboard
		if (down != k.down) {
			set_key(key_matrix, rev_matrix, k.keycode, down);
			k.down = down;
		}
	}

	// Web page "Klawiatura" and keyboard on the LCD (vkbd_ESP32.cpp)
	ESP32_VKbdKeys(key_matrix, rev_matrix);

	// SPACE from the Joy pages; a short tap is held for 3 C64 frames so the KERNAL sees it
	// (counted in C64 cycles: with the speed limit on, this is called 4 times per frame)
	static int space_kc = KeycodeFromString("SPACE");
	static bool space_hold = false;
	static uint32_t space_start = 0;
	static bool space_down = false;
	const uint32_t now_c = TheC64->CycleCounter();
	if (! ESP32_VKbdVisible() && webjoy_space()) {
		space_hold = true;
		space_start = now_c;
	} else if (space_hold && now_c - space_start >= 3 * TOTAL_RASTERS * CYCLES_PER_LINE) {
		space_hold = false;
	}
	bool down = space_hold;
	if (down != space_down && space_kc >= 0 && space_kc < 64) {
		set_key(key_matrix, rev_matrix, space_kc, down);
		space_down = down;
	}
}
