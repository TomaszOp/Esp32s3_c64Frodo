/*
 *  vkbd_ESP32.cpp - klawiatura C64: ekranowa (nakladka na LCD) i ze strony WWW
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Klawiatura na LCD (tylko gdy dziala emulacja, nie w NAV):
 *    - wlacz / wylacz: przycisk BTN_KBD (board_config.h), "KLAWIATURA" na stronach Pad / Joy 1 / Joy 2
 *      i "LCD" na stronie Klawiatura (WebSocket "V"); B zamyka
 *    - krzyzak / joystick (przyciski, strony Joy 1 / Joy 2) wybiera klawisz,
 *      FIRE (A) wciska podswietlony klawisz (trzymany, dopoki trzymasz FIRE)
 *    - SHIFT, C=, CTRL: FIRE przelacza (zatrzask), dzialaja z nastepnym klawiszem
 *    - gdy klawiatura jest widoczna, joystick nie trafia do C64
 *  Rysowana kolorami C64 do wlasnego bufora; lcd_ESP32.cpp naklada ja na obraz.
 *  Dwa bufory (jak obraz C64): emulator rysuje do zapasowego, LCD czyta pokazywany,
 *  wiec LCD nigdy nie wysyla klawiatury w polowie rysowania (artefakty przy wciskaniu).
 *
 *  Strona WWW "Klawiatura": WebSocket "K:<16 cyfr hex>" = maska wcisnietych
 *  klawiszy (bit = kod klawisza C64 0..63, jak c64_key_names w C64.cpp),
 *  "R" = RESTORE (NMI). Strona odswieza maske co 250 ms, gdy cos jest wcisniete.
 *  Kazde wcisniecie klawisza ze strony trafia do kolejki i jest podawane do C64
 *  po jednym (wcisniety, potem puszczony), wiec szybkie pisanie nie gubi klawiszy:
 *  KERNAL widzi tylko jeden z kilku klawiszy wcisnietych naraz.
 *
 *  Pole tekstowe na tej stronie: WebSocket "t tekst" (ESP32_WebType). Kazdy znak to klawisz (z SHIFT, gdy
 *  trzeba) podawany tak samo jak klawisze ze strony, gdy kolejka klawiszy jest pusta. Nic nie jest wpisywane
 *  do pamieci C64, wiec tekst wyslany w trakcie gry jej nie psuje. RUN/STOP na stronie przerywa wpisywanie.
 */

#include "sysdeps.h"

#include "main.h"
#include "C64.h"
#include "VIC.h"
#include "log_ESP32.h"
#include "esp32_platform.h"

#include <esp_heap_caps.h>
#include <esp_timer.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>
#include <string>


// C64 key codes (row * 8 + column of the keyboard matrix)
enum {
	K_DEL = 0, K_RETURN = 1, K_CRSR_LR = 2, K_F7 = 3, K_F1 = 4, K_F3 = 5, K_F5 = 6, K_CRSR_UD = 7,
	K_LSHIFT = 15, K_HOME = 51, K_RSHIFT = 52, K_CTRL = 58, K_SPACE = 60, K_CBM = 61, K_STOP = 63,
	K_RESTORE = 100,		// not in the matrix: NMI
};

static void set_key(uint8_t * key_matrix, uint8_t * rev_matrix, int kc, bool down)
{
	if (kc < 0 || kc >= 64) return;
	int row = kc >> 3, col = kc & 7;
	if (down) {
		key_matrix[row] &= ~(1 << col);
		rev_matrix[col] &= ~(1 << row);
	} else {
		key_matrix[row] |= (1 << col);
		rev_matrix[col] |= (1 << row);
	}
}

static std::atomic<bool> restore_request{false};


/*
 *  Web page keyboard
 */

static std::atomic<uint64_t> web_keys{0};
static std::atomic<int64_t> web_time{0};
static constexpr int64_t WEB_TIMEOUT_US = 1500000;

// SHIFT, C=, CTRL: no own queue entry, they go with the key pressed together with them
static constexpr uint64_t MOD_MASK = (1ULL << K_LSHIFT) | (1ULL << K_RSHIFT) | (1ULL << K_CBM) | (1ULL << K_CTRL);

// Key presses from the web page in order of arrival (WiFi task -> emulator task).
// Entry = key bit | modifiers held at that moment. One producer, one consumer.
static constexpr int WEB_QUEUE = 32;
static uint64_t web_queue[WEB_QUEUE];
static std::atomic<int> web_q_head{0}, web_q_tail{0};

// Text from the web page waiting to be typed (WiFi task -> emulator task). ASCII with PETSCII meanings:
// \ = pound, ^ = arrow up, _ = arrow left, ~ = pi, \n = RETURN
static constexpr size_t TEXT_MAX = 4096;
static std::mutex text_mutex;
static std::string text_queue;

void ESP32_WebType(const std::string & text)
{
	std::lock_guard<std::mutex> lock(text_mutex);
	const size_t n = std::min(text.size(), TEXT_MAX - text_queue.size());
	text_queue.append(text, 0, n);
	LOGF_KBD("WWW tekst: %u znakow, w kolejce %u%s\n", (unsigned) text.size(), (unsigned) text_queue.size(),
	         n < text.size() ? " (pelna, reszta pominieta)" : "");
}

// Keys for one character, 0 = the C64 keyboard does not have it
static uint64_t char_keys(char c, bool lower_case_set)
{
	static const uint8_t letters[26] = { 10, 28, 20, 18, 14, 21, 26, 29, 33, 34, 37, 42, 36, 39, 38, 41, 62, 17, 13, 22, 30, 31, 9, 23, 25, 12 };
	static const uint8_t digits[10] = { 35, 56, 59, 8, 11, 16, 19, 24, 27, 32 };
	static const char plain[]   = " \n+-\\@*^:;=,./_";
	static const uint8_t plain_kc[]   = { K_SPACE, K_RETURN, 40, 43, 48, 46, 49, 54, 45, 50, 53, 47, 44, 55, 57 };
	static const char shifted[] = "!\"#$%&'()[]<>?~";
	static const uint8_t shifted_kc[] = { 56, 59, 8, 11, 16, 19, 24, 27, 32, 45, 50, 47, 44, 55, 54 };
	static_assert(sizeof(plain) - 1 == sizeof(plain_kc) && sizeof(shifted) - 1 == sizeof(shifted_kc));

	const uint64_t shift = 1ULL << K_LSHIFT;
	if (c >= 'a' && c <= 'z') return 1ULL << letters[c - 'a'];
	// With the upper case / graphics set SHIFT + letter is a graphic character, so the case is ignored
	if (c >= 'A' && c <= 'Z') return (1ULL << letters[c - 'A']) | (lower_case_set ? shift : 0);
	if (c >= '0' && c <= '9') return 1ULL << digits[c - '0'];
	if (c == 0) return 0;
	if (const char * p = strchr(plain, c)) return 1ULL << plain_kc[p - plain];
	if (const char * p = strchr(shifted, c)) return (1ULL << shifted_kc[p - shifted]) | shift;
	return 0;
}

// Next key of the text, 0 = nothing to type (emulator task)
static uint64_t next_text_key()
{
	std::lock_guard<std::mutex> lock(text_mutex);
	if (text_queue.empty()) return 0;
	const bool lower_case_set = (TheC64->TheVIC->ReadRegister(0x18) & 0x0e) == 0x06;	// char set at $1800
	uint64_t keys = 0;
	size_t used = 0;
	while (keys == 0 && used < text_queue.size()) {
		keys = char_keys(text_queue[used++], lower_case_set);
	}
	text_queue.erase(0, used);
	return keys;
}

void ESP32_WebKeys(uint64_t mask)
{
	uint64_t old = web_keys.exchange(mask);
	web_time = esp_timer_get_time();
	uint64_t pressed = mask & ~old & ~MOD_MASK;
	if ((pressed >> K_STOP) & 1) {
		std::lock_guard<std::mutex> lock(text_mutex);
		text_queue.clear();
	}
#ifdef LOG_KBD
	// Diagnostics: every change of the mask from the page (time in ms, key codes held)
	if (mask != old) {
		char list[64 * 3 + 1];
		int n = 0;
		for (int kc = 0; kc < 64; ++kc) {
			if ((mask >> kc) & 1) n += snprintf(list + n, sizeof(list) - n, " %d", kc);
		}
		list[n] = 0;
		LOGF_KBD("WWW %lu ms: wcisniete%s\n", (unsigned long) (web_time.load() / 1000), n ? list : " -");
	}
#endif
	while (pressed) {
		const int kc = __builtin_ctzll(pressed);
		pressed &= pressed - 1;
		const int h = web_q_head.load();
		const int next = (h + 1) % WEB_QUEUE;
		if (next == web_q_tail.load()) {		// full: key dropped
			LOGF_KBD("WWW kolejka pelna, klawisz %d pominiety\n", kc);
			break;
		}
		web_queue[h] = (1ULL << kc) | (mask & MOD_MASK);
		web_q_head = next;
	}
}

void ESP32_WebRestore()
{
	restore_request = true;
}


/*
 *  On-screen keyboard layout (key widths in pixels of a 320 pixel wide LCD)
 */

struct VKey {
	const char * label;		// ASCII; \x1c = pound, \x1e = arrow up, \x1f = arrow left (char ROM), \x01..\x04 = ARROWS
	int code;
	int w;
	int gap = 0;			// free space on the left side of the key
};

// Main block 288 pixels, then a gap and the column F1 F3 F5 F7: every row with an F key is LAYOUT_W wide
static constexpr int LAYOUT_W = 316, LAYOUT_LCD = 320, LAYOUT_ROW_H = 15;
static constexpr int W1 = 15;			// letter, digit
static constexpr int WF = 24, GF = 4;	// F key and the gap before it

static constexpr VKey row0[] = {
	{"\x1f", 57, W1}, {"1", 56, W1}, {"2", 59, W1}, {"3", 8, W1}, {"4", 11, W1}, {"5", 16, W1}, {"6", 19, W1},
	{"7", 24, W1}, {"8", 27, W1}, {"9", 32, W1}, {"0", 35, W1}, {"+", 40, W1}, {"-", 43, W1}, {"\x1c", 48, W1},
	{"HOME", K_HOME, 38}, {"DEL", K_DEL, 40}, {"F1", K_F1, WF, GF},
};
static constexpr VKey row1[] = {
	{"CTRL", K_CTRL, 35}, {"Q", 62, W1}, {"W", 9, W1}, {"E", 14, W1}, {"R", 17, W1}, {"T", 22, W1}, {"Y", 25, W1},
	{"U", 30, W1}, {"I", 33, W1}, {"O", 38, W1}, {"P", 41, W1}, {"@", 46, W1}, {"*", 49, W1}, {"\x1e", 54, W1},
	{"RESTORE", K_RESTORE, 58}, {"F3", K_F3, WF, GF},
};
static constexpr VKey row2[] = {
	{"STOP", K_STOP, 36}, {"A", 10, W1}, {"S", 13, W1}, {"D", 18, W1}, {"F", 21, W1}, {"G", 26, W1}, {"H", 29, W1},
	{"J", 34, W1}, {"K", 37, W1}, {"L", 42, W1}, {":", 45, W1}, {";", 50, W1}, {"=", 53, W1},
	{"RETURN", K_RETURN, 72}, {"F5", K_F5, WF, GF},
};
static constexpr VKey row3[] = {
	{"SHIFT", K_LSHIFT, 43}, {"Z", 12, W1}, {"X", 23, W1}, {"C", 20, W1}, {"V", 31, W1}, {"B", 28, W1}, {"N", 39, W1},
	{"M", 36, W1}, {",", 47, W1}, {".", 44, W1}, {"/", 55, W1}, {"SHIFT", K_RSHIFT, 43},
	{"\x01\x02", K_CRSR_UD, 26}, {"\x03\x04", K_CRSR_LR, 26}, {"F7", K_F7, WF, GF},
};
static constexpr VKey row4[] = {
	{"C=", K_CBM, 35}, {"SPACE", K_SPACE, 178, 20},
};

// Arrows of the cursor keys (the char ROM has only up and left): up, down, left, right
static const uint8_t ARROWS[4][8] = {
	{ 0x18, 0x3c, 0x7e, 0xff, 0x18, 0x18, 0x18, 0x18 },
	{ 0x18, 0x18, 0x18, 0x18, 0xff, 0x7e, 0x3c, 0x18 },
	{ 0x10, 0x30, 0x7f, 0xff, 0x7f, 0x30, 0x10, 0x00 },
	{ 0x08, 0x0c, 0xfe, 0xff, 0xfe, 0x0c, 0x08, 0x00 },
};

struct VRow {
	const VKey * keys;
	int n;
};
#define ROW(r) { r, (int) (sizeof(r) / sizeof(r[0])) }
static const VRow rows[] = { ROW(row0), ROW(row1), ROW(row2), ROW(row3), ROW(row4) };
static constexpr int NROWS = 5;

template <size_t N> static constexpr int row_width(const VKey (&r)[N])
{
	int w = 0;
	for (const VKey & k : r) w += k.gap + k.w;
	return w;
}
static_assert(row_width(row0) == LAYOUT_W && row_width(row1) == LAYOUT_W && row_width(row2) == LAYOUT_W
              && row_width(row3) == LAYOUT_W && row_width(row4) <= LAYOUT_W);

static bool is_modifier(int code)
{
	return code == K_LSHIFT || code == K_RSHIFT || code == K_CBM || code == K_CTRL;
}


/*
 *  On-screen keyboard state (emulator task)
 */

static bool visible = false;
static std::atomic<bool> toggle_request{false};
static int cur_row = 2, cur_col = 5;		// starts on "G"
static uint64_t latched = 0;				// SHIFT / C= / CTRL waiting for the next key
static int pressed_code = -1;				// key held with FIRE
static uint32_t prev_buttons = 0;
static int repeat_count = 0;
static bool dirty = true;

// Overlay bitmap (palette indexes, OV_CLEAR = transparent), drawn here, shown by lcd_ESP32.cpp.
// Double buffer: the emulator task (core 1) draws into ov (back buffer), the LCD task (core 0)
// reads ov_front. ov_reading = buffer the LCD is sending now (nullptr = none).
static constexpr uint8_t OV_CLEAR = 0xff;
static uint8_t * ov_buf[2] = { nullptr, nullptr };
static uint8_t * ov = nullptr;					// back buffer: draw_overlay() draws here
static std::atomic<uint8_t *> ov_front{nullptr};	// finished keyboard, shown by the LCD
static std::atomic<const uint8_t *> ov_reading{nullptr};
static int ov_w = 0, ov_h = 0, ov_y = 0;
static int kb_w = LAYOUT_LCD, row_h = LAYOUT_ROW_H;	// keyboard width and row height on this LCD
static std::atomic<bool> ov_show{false};

void ESP32_VKbdToggle()
{
	toggle_request = true;
}

bool ESP32_VKbdVisible()
{
	return visible;
}

static void key_x(int r, int c, int & x0, int & x1)
{
	int x = (LAYOUT_LCD - LAYOUT_W) / 2;
	for (int i = 0; i < c; ++i) x += rows[r].keys[i].gap + rows[r].keys[i].w;
	x += rows[r].keys[c].gap;
	x0 = x * kb_w / LAYOUT_LCD;
	x1 = (x + rows[r].keys[c].w) * kb_w / LAYOUT_LCD;
}

static void move_vert(int dr)
{
	int x0, x1;
	key_x(cur_row, cur_col, x0, x1);
	const int cx = (x0 + x1) / 2;
	cur_row = (cur_row + dr + NROWS) % NROWS;
	int best = 0, best_d = 1 << 30;
	for (int c = 0; c < rows[cur_row].n; ++c) {
		key_x(cur_row, c, x0, x1);
		int d = abs((x0 + x1) / 2 - cx);
		if (d < best_d) { best_d = d; best = c; }
	}
	cur_col = best;
}

static void draw_char(int x, int y, uint8_t c, uint8_t fg)
{
	uint8_t sc;		// screen code in the upper/lower case char set
	if (c < 0x20) sc = c;
	else if (c == '@') sc = 0x00;
	else if (c >= 'A' && c <= 'Z') sc = c;		// upper case letters: 0x41..0x5a
	else sc = c & 0x3f;
	const uint8_t * glyph = (c >= 1 && c <= 4) ? ARROWS[c - 1] : TheC64->Char + 0x800 + sc * 8;
	for (int gy = 0; gy < 8; ++gy) {
		if (y + gy < 0 || y + gy >= ov_h) continue;
		uint8_t * p = ov + (y + gy) * ov_w + x;
		for (int gx = 0; gx < 8; ++gx) {
			if ((glyph[gy] & (0x80 >> gx)) && x + gx >= 0 && x + gx < ov_w) p[gx] = fg;
		}
	}
}

static void draw_overlay()
{
	// C64 colors: 0 black, 1 white, 7 yellow, 11 dark grey, 13 light green, 15 light grey
	memset(ov, OV_CLEAR, ov_w * ov_h);
	const int x_off = (ov_w - kb_w) / 2;
	for (int y = 0; y < ov_h; ++y) {
		memset(ov + y * ov_w + x_off, 11, kb_w);
	}
	for (int r = 0; r < NROWS; ++r) {
		for (int c = 0; c < rows[r].n; ++c) {
			const VKey & k = rows[r].keys[c];
			int x0, x1;
			key_x(r, c, x0, x1);
			x0 += x_off + 1;
			x1 += x_off - 1;
			const int y0 = 2 + r * row_h + 1, y1 = 2 + (r + 1) * row_h - 1;
			uint8_t bg = 1, fg = 0;		// white key, black label
			if (k.code < 64 && (latched >> k.code) & 1) bg = 15;
			if (r == cur_row && c == cur_col) bg = (pressed_code >= 0) ? 13 : 7;
			for (int y = y0; y < y1; ++y) {
				memset(ov + y * ov_w + x0, bg, x1 - x0);
			}
			const int len = strlen(k.label);
			int tx = (x0 + x1) / 2 - len * 4;
			const int ty = (y0 + y1) / 2 - 4;
			for (int i = 0; i < len; ++i, tx += 8) draw_char(tx, ty, (uint8_t) k.label[i], fg);
		}
	}
}

static void show(bool on)
{
	if (on && ov == nullptr) {
		int x, y, w, h;
		ESP32_LCDViewport(x, y, w, h);
		kb_w = std::min(LAYOUT_LCD, w);
		row_h = LAYOUT_ROW_H * kb_w / LAYOUT_LCD;
		ov_w = w;
		ov_h = NROWS * row_h + 4;
		ov_y = h - ov_h;		// bottom of the LCD picture
		for (auto & b : ov_buf) {
			b = (uint8_t *) heap_caps_malloc(ov_w * ov_h, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
			if (b == nullptr) b = (uint8_t *) malloc(ov_w * ov_h);
		}
		if (ov_buf[0] == nullptr || ov_buf[1] == nullptr) {
			free(ov_buf[0]);
			free(ov_buf[1]);
			ov_buf[0] = ov_buf[1] = nullptr;
			LOGE("klaw", "BLAD: brak pamieci na klawiature ekranowa\n");
			return;
		}
		ov = ov_buf[0];
	}
	visible = on;
	latched = 0;
	pressed_code = -1;
	dirty = true;
	if (! on) ov_show = false;		// on: shown after the first finished picture (ESP32_VKbdFrame)
	LOGF_KBD("klawiatura na LCD %s\n", on ? "wlaczona" : "wylaczona");
}

// Called once per frame during emulation with the buttons (IN_*) incl. web joysticks
void ESP32_VKbdFrame(uint32_t buttons)
{
	if (toggle_request.exchange(false)) {
		show(! visible);
		prev_buttons = buttons;		// the button that opened it does not press a key
	}
	if (! visible) {
		prev_buttons = buttons;
		return;
	}

	const uint32_t dirs = IN_UP | IN_DOWN | IN_LEFT | IN_RIGHT;
	const uint32_t pressed = buttons & ~prev_buttons;
	uint32_t move = pressed & dirs;
	if (buttons & dirs & prev_buttons) {		// auto repeat
		if (++repeat_count > 18 && (repeat_count % 5) == 0) move = buttons & dirs;
	} else {
		repeat_count = 0;
	}
	prev_buttons = buttons;

	if (pressed & IN_B) {
		show(false);
		return;
	}
	if (pressed_code < 0) {
		if (move & IN_LEFT)  { cur_col = (cur_col + rows[cur_row].n - 1) % rows[cur_row].n; dirty = true; }
		if (move & IN_RIGHT) { cur_col = (cur_col + 1) % rows[cur_row].n; dirty = true; }
		if (move & IN_UP)    { move_vert(-1); dirty = true; }
		if (move & IN_DOWN)  { move_vert(1); dirty = true; }
	}

	const int code = rows[cur_row].keys[cur_col].code;
	if ((pressed & IN_A) && pressed_code < 0) {
		if (is_modifier(code)) {
			latched ^= 1ULL << code;
		} else if (code == K_RESTORE) {
			restore_request = true;
		} else {
			pressed_code = code;
		}
		dirty = true;
	}
	if (! (buttons & IN_A) && pressed_code >= 0) {
		pressed_code = -1;
		latched = 0;		// SHIFT / C= / CTRL were used by this key
		dirty = true;
	}

	// Draw into the back buffer only when the LCD is not sending it (it can still be sending
	// the previous picture); else try again in the next frame. Then the finished picture
	// becomes the shown one and the other buffer the new back buffer.
	if (dirty && ov != nullptr && ov_reading.load() != ov) {
		draw_overlay();
		dirty = false;
		ov_front = ov;
		ov = (ov == ov_buf[0]) ? ov_buf[1] : ov_buf[0];
		ov_show = true;
	}
}

// Overlay for lcd_ESP32.cpp: lines y0..y0+h-1 of the LCD picture, OV_CLEAR = C64 picture.
// The buffer stays reserved for the LCD until ESP32_VKbdOverlayDone().
const uint8_t * ESP32_VKbdOverlay(int & y0, int & w, int & h)
{
	if (! ov_show || ESP32_NavOpen) return nullptr;
	// Mark the buffer as read, then check that it is still the shown one: if the emulator
	// swapped in between, it may already draw into it, so take the new one (all atomics
	// are seq_cst, so either the emulator sees ov_reading or we see the new ov_front)
	const uint8_t * p = ov_front.load();
	while (true) {
		ov_reading = p;
		const uint8_t * q = ov_front.load();
		if (q == p) break;
		p = q;
	}
	if (p == nullptr) {
		ov_reading = nullptr;
		return nullptr;
	}
	y0 = ov_y;
	w = ov_w;
	h = ov_h;
	return p;
}

// LCD has sent the frame: the overlay buffer can be drawn again
void ESP32_VKbdOverlayDone()
{
	ov_reading = nullptr;
}


/*
 *  Keys into the C64 keyboard matrix (called once per frame after ESP32_VKbdFrame)
 */

void ESP32_VKbdKeys(uint8_t * key_matrix, uint8_t * rev_matrix)
{
	if (restore_request.exchange(false)) {
		TheC64->NMI();
	}

	// Web page: mask with timeout. Key presses are played from the queue one at a time:
	// pressed for WEB_PRESS_FRAMES C64 frames, then released for WEB_GAP_FRAMES, so the KERNAL
	// (which scans the keyboard 60 times/s and takes only one of several keys pressed
	// together) sees every key, also from a WiFi burst. Time is counted in C64 cycles,
	// not in calls: with the speed limit on, Frodo polls the keyboard 4 times per frame.
	// A key still held after its turn stays pressed (auto repeat, games) until it is
	// released or the next key from the queue starts.
	static constexpr uint32_t FRAME_CYCLES = TOTAL_RASTERS * CYCLES_PER_LINE;
	static constexpr uint32_t WEB_PRESS_CYCLES = 3 * FRAME_CYCLES, WEB_GAP_CYCLES = 2 * FRAME_CYCLES;
	static uint64_t web_down = 0;
	static uint64_t playing = 0;		// queue entry being pressed now
	static bool in_gap = false;
	static uint32_t phase_start = 0;	// C64 cycle when the key / the gap started
	static uint64_t held = 0;			// keys whose turn is over and are still held on the page
	const uint32_t now_c = TheC64->CycleCounter();
	uint64_t m = web_keys.load();
	if (m && esp_timer_get_time() - web_time.load() > WEB_TIMEOUT_US) {
		web_keys = m = 0;
	}
	held &= m;
	if (playing && now_c - phase_start >= WEB_PRESS_CYCLES) {
		held = playing & m & ~MOD_MASK;		// still held: stays pressed, no gap
		in_gap = (held == 0);
		phase_start = now_c;
		playing = 0;
	}
	if (playing == 0 && in_gap && now_c - phase_start >= WEB_GAP_CYCLES) {
		in_gap = false;
	}
	if (playing == 0 && ! in_gap) {
		const int t = web_q_tail.load();
		if (t != web_q_head.load()) {
			playing = web_queue[t];
			web_q_tail = (t + 1) % WEB_QUEUE;
			phase_start = now_c;
			held = 0;		// the new key replaces a held one
			LOGF_KBD("C64 %lu ms: klawisz %d\n", (unsigned long) (esp_timer_get_time() / 1000),
			         __builtin_ctzll(playing & ~MOD_MASK));
		} else if ((playing = next_text_key()) != 0) {
			phase_start = now_c;
			held = 0;
		}
	}
	// While a queue entry is pressed, only its own SHIFT / C= / CTRL count (from the moment it
	// was pressed), not a modifier that is already latched on the page for a later key
	m = playing ? playing : (m & (held | MOD_MASK));

	// On-screen keyboard
	static uint64_t vk_down = 0;
	uint64_t v = 0;
	if (visible && pressed_code >= 0) {
		v = (1ULL << pressed_code) | latched;
	}

	const uint64_t want = m | v;
	const uint64_t had = web_down | vk_down;
	const uint64_t changed = want ^ had;
	for (int kc = 0; kc < 64; ++kc) {
		if ((changed >> kc) & 1) {
			set_key(key_matrix, rev_matrix, kc, (want >> kc) & 1);
		}
	}
	web_down = m;
	vk_down = v;
}
