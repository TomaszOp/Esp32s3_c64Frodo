/*
 *  nav_ESP32.cpp - menu NAV na ESP32-S3 (zamiast edytora ustawien Frodo)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Przycisk MENU -> C64::RequestPrefsEditor() -> w najblizszym vblank Frodo
 *  zatrzymuje emulacje i dzwiek i wola Frodo::RunPrefsEditor(), czyli NAV.
 *  NAV rysuje tekst czcionka C64 (char ROM) do wlasnego bufora 384x272 (jak klatka
 *  VIC) i wysyla go zwyklym torem LCD - dziala z kazdym LCD z board_config.h.
 *
 *  Sterowanie (przyciski albo pozniej strona WWW przez WiFi):
 *    gora/dol - wybor, lewo/prawo - zmiana wartosci / strona listy,
 *    A lub START - OK, B - wstecz, MENU - powrot do gry, MUTE - wyciszenie
 *
 *  Opcje: gry z GAMES_DIR (LittleFS albo karta SD) (.d64 .g64 .x64 .t64 .prg .crt .tap),
 *  katalog dyskietki, zmiana / wysuwanie nosnikow, zapis / odczyt stanu
 *  (4 sloty na gre), print screen gry (shot_ESP32.cpp), reset, ustawienia (frodo.cfg + esp32.cfg), info.
 *  Napisy: lang_xx.h (lista: lang_ESP32.h, jezyk: Ustawienia -> Jezyk, zapis w esp32.cfg).
 *  Teksty sa w UTF-8, litery ze znakami diakrytycznymi: navfont_ESP32.h.
 */

#include "sysdeps.h"

#include "main.h"
#include "C64.h"
#include "Display.h"
#include "Prefs.h"
#include "1541d64.h"
#include "Version.h"
#include "version_ESP32.h"
#include "shot_ESP32.h"
#include "log_ESP32.h"
#include "esp32_platform.h"
#include "MenuFont.h"
#include "lang_ESP32.h"
#include "navfont_ESP32.h"

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <functional>
#include <mutex>
#include <memory>
#include <string>
#include <vector>


std::string ESP32_AutoStartFile;
volatile bool ESP32_NavOpen = false;


/*
 *  ESP32 settings (not part of Frodo prefs)
 */

static int set_brightness = 10;		// 1..10
static bool set_emul1541 = EMUL_1541_PROC;
static bool settings_dirty = false;

// Media written to frodo.cfg (restored after power-up). Inserting / ejecting media does
// not change them; only "Save startup state" (Eject / change media) does. Read from
// frodo.cfg at boot (ESP32_NavLoadSettings), so saving other settings keeps them.
struct StartupMedia {
	std::string drive[4];
	std::string tape;
	std::string cartridge;
};
static StartupMedia startup_media;
static void startup_game();

static void startup_media_from_prefs()
{
	for (int i = 0; i < 4; ++i) startup_media.drive[i] = ThePrefs.DrivePath[i];
	startup_media.tape = ThePrefs.TapePath;
	startup_media.cartridge = ThePrefs.CartridgePath;
}

static int brightness_pwm(int level)
{
	return level * LCD_BRIGHTNESS / 10;
}

static void save_settings()
{
	FILE * f = fopen(SETTINGS_FILE, "w");
	if (f) {
		fprintf(f, "volume = %d\nmute = %d\nbrightness = %d\nemul1541 = %d\nlang = %s\n",
		        ESP32_AudioGetVolume(), ESP32_AudioGetMute() ? 1 : 0, set_brightness, set_emul1541 ? 1 : 0, ESP32_LangCode());
		fclose(f);
	}
	// Current settings, but the media saved last with "Save startup state", not the inserted ones
	auto p = std::make_unique<Prefs>(ThePrefs);
	for (int i = 0; i < 4; ++i) p->DrivePath[i] = startup_media.drive[i];
	p->TapePath = startup_media.tape;
	p->CartridgePath = startup_media.cartridge;
	p->LoadProgram.clear();		// .prg is loaded into RAM, it is not a medium (cleared at boot anyway)
	p->Save(PREFS_FILE);
	settings_dirty = false;
	LOGF_NAV("ustawienia zapisane (%s, %s)\n", SETTINGS_FILE, PREFS_FILE);
}

static bool has_drive_rom()
{
	return ! ThePrefs.SelectedROMPaths().DriveROMPath.empty();
}

static std::string lower_ext(const std::string & path)
{
	auto dot = path.rfind('.');
	if (dot == std::string::npos) {
		return "";
	}
	std::string e = path.substr(dot + 1);
	for (auto & c : e) c = tolower(c);
	return e;
}

// 1541 processor emulation only works with disk images
static bool emul1541_for(const std::string & drive_path)
{
	std::string e = lower_ext(drive_path);
	if (e == "g64") return has_drive_rom();
	if (e == "d64" || e == "x64" || drive_path.empty()) return set_emul1541 && has_drive_rom();
	return false;	// .t64, directory
}

void ESP32_NavLoadSettings()
{
	FILE * f = fopen(SETTINGS_FILE, "r");
	if (f) {
		char line[64];
		char code[8];
		int v;
		bool lang_found = false;
		while (fgets(line, sizeof(line), f)) {
			if (sscanf(line, "volume = %d", &v) == 1) ESP32_AudioSetVolume(v);
			else if (sscanf(line, "mute = %d", &v) == 1) ESP32_AudioSetMute(v != 0);
			else if (sscanf(line, "brightness = %d", &v) == 1) set_brightness = std::clamp(v, 1, 10);
			else if (sscanf(line, "emul1541 = %d", &v) == 1) set_emul1541 = (v != 0);
			else if (sscanf(line, "lang = %7s", code) == 1 && ESP32_LangFromCode(code) >= 0) { ESP32_Lang = ESP32_LangFromCode(code); lang_found = true; }
		}
		fclose(f);
		LOGF_NAV("ustawienia z %s: glosnosc %d%s, jasnosc %d/10, 1541 %s\n", SETTINGS_FILE,
		       ESP32_AudioGetVolume(), ESP32_AudioGetMute() ? " (MUTE)" : "", set_brightness, set_emul1541 ? "tak" : "nie");
		LOGF_NAV("jezyk: %s%s\n", ESP32_LangCode(), lang_found ? "" : " (domyslny z board_config.h)");
	} else {
		LOGF_NAV("jezyk: %s (domyslny z board_config.h)\n", ESP32_LangCode());
	}
	ESP32_LCDSetBrightness(brightness_pwm(set_brightness));
	ThePrefs.Emul1541Proc = emul1541_for(ThePrefs.DrivePath[0]);
	ThePrefs.AutoStart = false;
	ThePrefs.LoadProgram.clear();
	startup_media_from_prefs();		// media from frodo.cfg = startup state
	LOGF_NAV("nosniki startowe: dysk %s, tasma %s, cartridge %s\n",
	         startup_media.drive[0].empty() ? "-" : startup_media.drive[0].c_str(),
	         startup_media.tape.empty() ? "-" : startup_media.tape.c_str(),
	         startup_media.cartridge.empty() ? "-" : startup_media.cartridge.c_str());
	startup_game();
}


/*
 *  Drawing: own 8-bit frame buffer + palette, same format as VIC frame
 */

enum {
	COL_DIM0  = 16,		// 16..31 = darkened C64 colors (game picture behind the menu)
	COL_BG    = 32,
	COL_TEXT,
	COL_SEL_BG,
	COL_SEL_TEXT,
	COL_TITLE_BG,
	COL_TITLE,
	COL_GREY,
	COL_OK,
	COL_ERR,
	COL_FRAME,
};

static uint8_t * nav_buf = nullptr;
static uint16_t nav_pal[256];
static int vx, vy, vw, vh;		// visible part of the frame (LCD)
static int ox, oy, cols, rows;	// text grid
static int resend = 0;

static uint16_t rgb565(int r, int g, int b)
{
	uint16_t c = ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
	return (c >> 8) | (c << 8);		// byte-swapped for SPI LCD
}

static uint16_t dim565(uint16_t sw)
{
	uint16_t c = (sw >> 8) | (sw << 8);
	int r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
	c = ((r * 3 / 10) << 11) | ((g * 3 / 10) << 5) | (b * 3 / 10);
	return (c >> 8) | (c << 8);
}

static bool nav_open_screen()
{
	if (nav_buf == nullptr) {
		nav_buf = (uint8_t *) ESP32_AllocSlow(DISPLAY_X * DISPLAY_Y);
		if (nav_buf == nullptr) {
			LOGE("nav", "BLAD: brak pamieci na bufor menu\n");
			return false;
		}
	}

	const uint16_t * pal = ESP32_DisplayPalette();
	for (int i = 0; i < 16; ++i) {
		nav_pal[i] = pal ? pal[i] : 0;
		nav_pal[COL_DIM0 + i] = dim565(nav_pal[i]);
	}
	nav_pal[COL_BG]       = rgb565(0x20, 0x20, 0x60);
	nav_pal[COL_TEXT]     = rgb565(0xd0, 0xd0, 0xd0);
	nav_pal[COL_SEL_BG]   = rgb565(0x70, 0x70, 0xe0);
	nav_pal[COL_SEL_TEXT] = rgb565(0xff, 0xff, 0xff);
	nav_pal[COL_TITLE_BG] = rgb565(0x40, 0x31, 0x8d);
	nav_pal[COL_TITLE]    = rgb565(0xff, 0xff, 0x70);
	nav_pal[COL_GREY]     = rgb565(0x80, 0x80, 0x90);
	nav_pal[COL_OK]       = rgb565(0x60, 0xff, 0x60);
	nav_pal[COL_ERR]      = rgb565(0xff, 0x60, 0x60);
	nav_pal[COL_FRAME]    = rgb565(0xa0, 0xa0, 0xff);

	// Darkened game picture as background
	const uint8_t * vic = TheC64->TheDisplay->BitmapBase();
	for (int i = 0; i < DISPLAY_X * DISPLAY_Y; ++i) {
		nav_buf[i] = COL_DIM0 + (vic[i] & 15);
	}

	ESP32_LCDViewport(vx, vy, vw, vh);
	cols = std::min(40, (vw - 8) / 8);
	rows = std::min(32, (vh - 8) / 8);
	ox = vx + (vw - cols * 8) / 2;
	oy = vy + (vh - rows * 8) / 2;
	return true;
}

static void fill_rect(int x, int y, int w, int h, uint8_t c)
{
	for (int j = 0; j < h; ++j) {
		memset(nav_buf + (y + j) * DISPLAY_X + x, c, w);
	}
}

// ASCII -> C64 screen code of the upper/lower case character set
static uint8_t ascii_to_screen(uint8_t c)
{
	if (c >= 'a' && c <= 'z') return c - 'a' + 1;
	if (c >= 'A' && c <= 'Z') return c - 'A' + 65;
	if (c >= 0x20 && c <= 0x3f) return c;
	switch (c) {
		case '@': return 0;
		case '[': return 27;
		case ']': return 29;
		case '^': return 30;		// arrow up
		case '_': return 100;
		case '|': return 93;
		case '#': return 35;
		default:  return '?';
	}
}

// 8x8 pattern of a character (Unicode); letters with diacritics: navfont_ESP32.h
static void get_glyph(uint32_t ch, uint8_t * rows)
{
	if (const NavGlyph * g = NavFindGlyph(ch)) {
		memcpy(rows, g->rows, 8);
		return;
	}
	const NavAccent * a = NavFindAccent(ch);
	const uint8_t c = a ? a->base : (ch < 128 ? ch : '?');
	if (TheC64->Char != nullptr) {
		memcpy(rows, TheC64->Char + 0x800 + ascii_to_screen(c) * 8, 8);	// C64 font from the char ROM
	} else {
		memcpy(rows, menu_font + c * 8, 8);
	}
	if (a) NavAddMark(rows, a->base, a->mark);
}

static void draw_char(int col, int row, uint32_t ch, uint8_t fg, uint8_t bg)
{
	uint8_t glyph[8];
	get_glyph(ch, glyph);
	uint8_t * p = nav_buf + (oy + row * 8) * DISPLAY_X + ox + col * 8;
	for (int y = 0; y < 8; ++y) {
		uint8_t bits = glyph[y];
		for (int x = 0; x < 8; ++x) {
			p[x] = (bits & (0x80 >> x)) ? fg : bg;
		}
		p += DISPLAY_X;
	}
}

// Number of characters (columns) of a UTF-8 text
static int text_width(const std::string & s)
{
	return NavTextWidth(s.c_str());
}

// Text (UTF-8) in one row, padded with spaces to width (0 = to the end of the row)
static void draw_text(int col, int row, const std::string & s, uint8_t fg, uint8_t bg, int width = 0)
{
	if (row < 0 || row >= rows) return;
	if (width == 0) width = cols - col;
	const char * p = s.c_str();
	for (int i = 0; i < width && col + i < cols; ++i) {
		draw_char(col + i, row, *p ? NavNextChar(p) : ' ', fg, bg);
	}
}

static const char TITLE_PREFIX[] = " NAVIGATION  ";

// Characters left for the title after the prefix (1 column free at the end)
static int title_room()
{
	return cols - (int) sizeof(TITLE_PREFIX);
}

// Empty title = main menu
static void frame_begin(const std::string & title)
{
	fill_rect(ox - 2, oy - 2, cols * 8 + 4, rows * 8 + 4, COL_FRAME);
	fill_rect(ox, oy, cols * 8, rows * 8, COL_BG);
	draw_text(0, 0, TITLE_PREFIX + title, COL_TITLE, COL_TITLE_BG);
}

static void frame_end()
{
	ESP32_DisplayFrame(nav_buf, nav_pal);
	resend = 3;		// LCD may be busy with the previous frame: send again a few times
}


/*
 *  Input with edge detection and auto-repeat for directions
 */

static uint32_t in_prev = 0;
static uint32_t in_hold_ms = 0;
static constexpr uint32_t DIRS = IN_UP | IN_DOWN | IN_LEFT | IN_RIGHT;

static uint32_t nav_input()
{
	vTaskDelay(pdMS_TO_TICKS(20));
	if (resend > 0) {
		--resend;
		ESP32_DisplayFrame(nav_buf, nav_pal);
	}

	uint32_t now = ESP32_InputRead();
	uint32_t pressed = now & ~in_prev;
	if ((now & DIRS) && (now & DIRS) == (in_prev & DIRS)) {
		in_hold_ms += 20;
		if (in_hold_ms >= 400 && (in_hold_ms - 400) % 80 == 0) {
			pressed |= now & DIRS;		// auto-repeat
		}
	} else {
		in_hold_ms = 0;
	}
	in_prev = now;

	if (pressed & IN_MUTE) {
		ESP32_AudioSetMute(! ESP32_AudioGetMute());
		settings_dirty = true;
	}
	return pressed;
}


/*
 *  Generic list screen
 */

struct Item {
	std::string text;
	std::string value;			// shown right-aligned (settings)
	bool enabled = true;
};

enum { LIST_BACK = -1, LIST_CLOSE = -2 };

struct ListScreen {
	std::string title;
	std::vector<Item> items;
	std::vector<std::string> header;	// lines above the list
	std::string help = T(L_LIST_HELP);
	std::string message;				// status line
	uint8_t message_col = COL_OK;
	// LEFT/RIGHT on an item: change value (return true = redraw); nullptr = page up/down
	std::function<bool(int, int)> on_change;
	// SELECT on an item (e.g. delete); nullptr = nothing
	std::function<bool(int)> on_select;
	int sel = 0;
	int top = 0;

	void draw()
	{
		frame_begin(title);
		int row = 1;
		for (auto & h : header) {
			draw_text(1, row++, h, COL_GREY, COL_BG);
		}
		if (! header.empty()) row++;

		const int first = row;
		const int visible = std::max(1, rows - 3 - first);
		if (sel < top) top = sel;
		if (sel >= top + visible) top = sel - visible + 1;

		for (int i = 0; i < visible && top + i < (int) items.size(); ++i) {
			const Item & it = items[top + i];
			const bool s = (top + i == sel);
			uint8_t fg = s ? COL_SEL_TEXT : (it.enabled ? COL_TEXT : COL_GREY);
			uint8_t bg = s ? COL_SEL_BG : COL_BG;
			std::string line = " " + it.text;
			if (! it.value.empty()) {
				int pad = cols - 1 - text_width(line) - text_width(it.value);
				line += std::string(std::max(1, pad), ' ') + it.value;
			}
			draw_text(0, first + i, line, fg, bg);
		}
		if (top > 0) draw_char(cols - 1, first, '^', COL_TITLE, COL_BG);
		if (top + visible < (int) items.size()) draw_char(cols - 1, first + visible - 1, 'v', COL_TITLE, COL_BG);

		draw_text(1, rows - 2, message, message_col, COL_BG);
		draw_text(0, rows - 1, " " + help, COL_TITLE, COL_TITLE_BG);
		frame_end();
	}

	// Returns selected index, LIST_BACK or LIST_CLOSE
	int run()
	{
		if (items.empty()) items.push_back({T(L_EMPTY), "", false});
		sel = std::clamp(sel, 0, (int) items.size() - 1);
		draw();
		while (true) {
			uint32_t p = nav_input();
			if (p == 0) continue;
			const int n = items.size();
			const int page = std::max(1, rows - 6 - (int) header.size());
			if (p & IN_MENU) return LIST_CLOSE;
			if (p & IN_B) return LIST_BACK;
			if (p & IN_UP) sel = (sel + n - 1) % n;
			if (p & IN_DOWN) sel = (sel + 1) % n;
			if (p & (IN_LEFT | IN_RIGHT)) {
				int dir = (p & IN_LEFT) ? -1 : 1;
				if (on_change) {
					if (items[sel].enabled) on_change(sel, dir);
				} else {
					sel = std::clamp(sel + dir * page, 0, n - 1);
				}
			}
			if ((p & IN_SELECT) && on_select && items[sel].enabled) {
				on_select(sel);
			}
			if ((p & (IN_A | IN_START)) && items[sel].enabled) {
				if (on_change && ! items[sel].value.empty() && on_change(sel, 0)) {
					// value item: A changes it like RIGHT
				} else {
					return sel;
				}
			}
			draw();
		}
	}
};


// Message screen (info, errors): any button returns
static int show_text(const std::string & title, const std::vector<std::string> & lines)
{
	ListScreen l;
	l.title = title;
	for (auto & s : lines) l.items.push_back({s, "", false});
	l.items.push_back({"OK", "", true});
	l.sel = l.items.size() - 1;
	l.help = T(L_TEXT_HELP);
	int r = l.run();
	return r == LIST_CLOSE ? LIST_CLOSE : LIST_BACK;
}


/*
 *  Media helpers
 */

static std::string base_name(const std::string & path)
{
	auto slash = path.rfind('/');
	return slash == std::string::npos ? path : path.substr(slash + 1);
}

// File name cut to max columns (characters, not bytes: names can have UTF-8 letters)
static std::string short_name(const std::string & path, int max)
{
	std::string n = base_name(path);
	if (text_width(n) > max) {
		const char * p = n.c_str();
		for (int i = 0; i < max - 2; ++i) NavNextChar(p);
		n = n.substr(0, p - n.c_str()) + "..";
	}
	return n;
}

// "Disk:  name.d64" cut to one row
static std::string media_line(LangString label, const std::string & path)
{
	const std::string l = T(label);
	return l + (path.empty() ? std::string("-") : short_name(path, cols - 2 - text_width(l)));
}

static void apply_prefs(Prefs & p)
{
	TheC64->NewPrefs(&p);
	ThePrefs = p;
}

static bool media_inserted()
{
	return ! ThePrefs.DrivePath[0].empty() || ! ThePrefs.TapePath.empty() ||
	       ! ThePrefs.CartridgePath.empty() || ! ThePrefs.LoadProgram.empty();
}

// Name of the running game, used for snapshot file names
// (remembered, so "Reset (BASIC)" does not lose the slots of the game)
static std::string current_game;

static std::string game_id()
{
	if (! current_game.empty()) {
		return current_game;
	}
	std::string p = ! ThePrefs.CartridgePath.empty() ? ThePrefs.CartridgePath :
	                ! ThePrefs.LoadProgram.empty() ? ThePrefs.LoadProgram :
	                ! ThePrefs.DrivePath[0].empty() ? ThePrefs.DrivePath[0] :
	                ThePrefs.TapePath;
	std::string n = base_name(p);
	for (auto & c : n) {
		if (! isalnum((unsigned char) c) && c != '-' && c != '_' && c != '.') c = '_';
	}
	// With the extension (the same game may exist as .d64 and .t64). LittleFS allows 63 characters
	// in a file name, 6 are used by "_1.fss": cut a longer name before the extension
	if (n.size() > 57) {
		const auto dot = n.rfind('.');
		const std::string ext = dot != std::string::npos && n.size() - dot <= 5 ? n.substr(dot) : "";
		n = n.substr(0, 57 - ext.size()) + ext;
	}
	return n.empty() ? "basic" : n;
}

// File of the game started last, used for the name of its picture (shot_ESP32.cpp). Kept after
// a reset and when only a disk is swapped (multi-disk games).
static std::string running_game;

const std::string & ESP32_NavGamePath()
{
	return running_game;
}

static void set_running_game(const std::string & path)
{
	current_game = game_id();
	running_game = path;
}

// Started without choosing a file (startup media, Restart, Load state): the inserted medium
static void guess_running_game()
{
	if (! running_game.empty()) return;
	running_game = ! ThePrefs.CartridgePath.empty() ? ThePrefs.CartridgePath :
	               ! ThePrefs.LoadProgram.empty() ? ThePrefs.LoadProgram :
	               ! ThePrefs.DrivePath[0].empty() ? ThePrefs.DrivePath[0] :
	               ThePrefs.TapePath;
}

// Insert disk (.d64 .g64 .x64 .t64) into drive 8; run = reset and LOAD"name",8,1 + RUN
static void use_disk(const std::string & path, bool run, const std::string & load_name = "")
{
	if (run) current_game.clear();
	auto p = std::make_unique<Prefs>(ThePrefs);
	p->DrivePath[0] = path;
	p->Emul1541Proc = emul1541_for(path);
	if (run) {
		p->TapePath.clear();
		p->CartridgePath.clear();
		p->LoadProgram.clear();
	}
	apply_prefs(*p);
	if (run) set_running_game(path);
	LOGF_NAV("stacja 8: %s (1541 %s)\n", path.c_str(), ThePrefs.Emul1541Proc ? "dokladna" : "szybka");
	if (run) {
		ESP32_AutoStartFile = load_name;
		TheC64->ResetAndAutoStart();
		LOGF_NAV("autostart: LOAD\"%s\",8,1\n", load_name.empty() ? "*" : load_name.c_str());
	}
}

static void use_tape(const std::string & path, bool run)
{
	if (run) current_game.clear();
	auto p = std::make_unique<Prefs>(ThePrefs);
	p->TapePath = path;
	if (run) {
		p->DrivePath[0].clear();		// autostart uses drive 8 when a disk is inserted
		p->CartridgePath.clear();
		p->LoadProgram.clear();
		p->Emul1541Proc = emul1541_for("");
	}
	apply_prefs(*p);
	if (run) set_running_game(path);
	LOGF_NAV("tasma: %s\n", path.c_str());
	if (run) {
		TheC64->ResetAndAutoStart();
	}
}

static void use_prg(const std::string & path)
{
	current_game.clear();
	auto p = std::make_unique<Prefs>(ThePrefs);
	p->CartridgePath.clear();
	p->LoadProgram = path;
	apply_prefs(*p);
	set_running_game(path);
	LOGF_NAV("program: %s\n", path.c_str());
	TheC64->ResetAndAutoStart();
}

static void use_cartridge(const std::string & path)
{
	current_game.clear();
	auto p = std::make_unique<Prefs>(ThePrefs);
	p->CartridgePath = path;
	p->REUType = REU_NONE;
	p->LoadProgram.clear();
	apply_prefs(*p);			// inserting a cartridge resets the C64
	set_running_game(path);
	LOGF_NAV("cartridge: %s\n", path.c_str());
}

// A cartridge from frodo.cfg starts by itself after power-up
static void startup_game()
{
	running_game = ThePrefs.CartridgePath;
}

static void restart_game()
{
	guess_running_game();
	if (! ThePrefs.CartridgePath.empty()) {
		TheC64->Reset(true);
	} else {
		TheC64->ResetAndAutoStart();
	}
}


/*
 *  .d64 / .x64 directory (track 18)
 */

struct DirEntry {
	std::string name;		// for display (ASCII)
	std::string load;		// for LOAD"...",8,1
	std::string type;
	int blocks;
};

static int d64_offset(int track, int sector)
{
	static const int spt[] = { 0, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21,
	                           19, 19, 19, 19, 19, 19, 19, 18, 18, 18, 18, 18, 18,
	                           17, 17, 17, 17, 17, 17, 17, 17, 17, 17 };
	if (track < 1 || track > 40 || sector < 0 || sector >= spt[track]) return -1;
	int ofs = 0;
	for (int t = 1; t < track; ++t) ofs += spt[t];
	return (ofs + sector) * 256;
}

static char petscii_to_ascii(uint8_t c)
{
	if (c >= 0x41 && c <= 0x5a) return c;			// letters (upper case on screen)
	if (c >= 0xc1 && c <= 0xda) return c - 0x80;	// shifted letters
	if (c >= 0x20 && c <= 0x3f) return c;
	return '?';
}

static bool read_d64_dir(const std::string & path, std::string & disk_name, std::vector<DirEntry> & out)
{
	FILE * f = fopen(path.c_str(), "rb");
	if (f == nullptr) return false;
	const int base = (lower_ext(path) == "x64") ? 64 : 0;
	uint8_t sec[256];

	auto read_sector = [&](int t, int s) {
		int o = d64_offset(t, s);
		return o >= 0 && fseek(f, base + o, SEEK_SET) == 0 && fread(sec, 256, 1, f) == 1;
	};

	if (! read_sector(18, 0)) { fclose(f); return false; }
	disk_name.clear();
	for (int i = 0x90; i < 0xa0 && sec[i] != 0xa0; ++i) disk_name += petscii_to_ascii(sec[i]);

	int t = 18, s = 1, guard = 0;
	while (t != 0 && guard++ < 20 && read_sector(t, s)) {
		for (int e = 0; e < 8; ++e) {
			const uint8_t * d = sec + e * 32;
			uint8_t type = d[2];
			if ((type & 0x07) == 0 && (type & 0x80) == 0) continue;	// deleted / empty
			static const char * types[] = { "DEL", "SEQ", "PRG", "USR", "REL", "???", "???", "???" };
			DirEntry de;
			for (int i = 5; i < 21 && d[i] != 0xa0; ++i) {
				uint8_t c = d[i];
				de.name += petscii_to_ascii(c);
				bool plain = (c >= 0x20 && c <= 0x3f && c != '"' && c != '*' && c != '?') || (c >= 0x41 && c <= 0x5a);
				de.load += plain ? (char) tolower(c) : '?';		// write_to_screen: lower case ASCII = C64 letters
			}
			de.type = types[type & 7];
			de.blocks = d[30] | (d[31] << 8);
			out.push_back(de);
		}
		t = sec[0];
		s = sec[1];
	}
	fclose(f);
	return true;
}

static int disk_directory_screen(const std::string & path)
{
	std::string disk_name;
	std::vector<DirEntry> entries;
	if (! read_d64_dir(path, disk_name, entries)) {
		return show_text(T(L_DIR), { T(L_DIR_ERR), short_name(path, cols - 2) });
	}

	ListScreen l;
	l.title = std::string(T(L_DIR)) + ": ";
	l.title += short_name(path, title_room() - text_width(l.title));
	l.header = { "\"" + disk_name + "\"" + T(L_DIR_PICK) };
	for (auto & e : entries) {
		char blk[8];
		snprintf(blk, sizeof(blk), "%3d ", e.blocks);
		l.items.push_back({std::string(blk) + "\"" + e.name + "\"", e.type, e.type == "PRG"});
	}
	int r = l.run();
	if (r < 0) return r;
	use_disk(path, true, entries[r].load);
	return LIST_CLOSE;
}


/*
 *  Games browser (GAMES_DIR and subdirectories)
 */

static const char * const game_exts[] = { "d64", "g64", "x64", "t64", "prg", "crt", "tap" };

static bool is_game_file(const std::string & name)
{
	std::string e = lower_ext(name);
	for (auto x : game_exts) if (e == x) return true;
	return false;
}

static std::string games_cwd = GAMES_DIR;
static int games_sel = 0;

static int game_action_screen(const std::string & path)
{
	const std::string e = lower_ext(path);

	if (e == "prg") { use_prg(path); return LIST_CLOSE; }
	if (e == "crt") { use_cartridge(path); return LIST_CLOSE; }

	ListScreen l;
	l.title = short_name(path, title_room());
	const bool tape = (e == "tap");
	const bool dir = (e == "d64" || e == "x64");
	enum { A_RUN, A_DIR, A_INSERT };
	std::vector<int> act;
	l.items.push_back({T(tape ? L_RUN_TAPE : L_RUN_DISK)}); act.push_back(A_RUN);
	if (dir) { l.items.push_back({T(L_PICK_FILE)}); act.push_back(A_DIR); }
	l.items.push_back({T(tape ? L_INSERT_TAPE : L_INSERT_DISK)}); act.push_back(A_INSERT);
	int r = l.run();
	if (r < 0) return r;
	if (act[r] == A_RUN) {
		tape ? use_tape(path, true) : use_disk(path, true);
		return LIST_CLOSE;
	}
	if (act[r] == A_DIR) {
		return disk_directory_screen(path);
	}
	tape ? use_tape(path, false) : use_disk(path, false);
	return LIST_CLOSE;
}

static int games_screen()
{
	mkdir(GAMES_DIR, 0777);
	while (true) {
		std::vector<std::string> dirs, files;
		if (DIR * d = opendir(games_cwd.c_str())) {
			while (struct dirent * de = readdir(d)) {
				std::string n = de->d_name;
				if (n == "." || n == "..") continue;
				struct stat st;
				if (stat((games_cwd + "/" + n).c_str(), &st) != 0) continue;
				if (S_ISDIR(st.st_mode)) dirs.push_back(n);
				else if (is_game_file(n)) files.push_back(n);
			}
			closedir(d);
		}
		auto icase = [](const std::string & a, const std::string & b) {
			return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
			                                    [](char x, char y) { return tolower(x) < tolower(y); });
		};
		std::sort(dirs.begin(), dirs.end(), icase);
		std::sort(files.begin(), files.end(), icase);

		ListScreen l;
		const bool root = (games_cwd == GAMES_DIR);
		l.title = T(L_M_GAMES);
		if (! root) {
			l.title += ": ";
			std::string sub = games_cwd.substr(strlen(GAMES_DIR) + 1);
			const int room = title_room() - text_width(l.title);
			if (text_width(sub) > room) sub = short_name(sub, room);	// only the last folder
			l.title += sub;
		}
		l.help = T(L_GAMES_HELP);
		std::vector<std::string> names;
		if (! root) { l.items.push_back({"[..]"}); names.push_back(".."); }
		for (auto & n : dirs) { l.items.push_back({"[" + n + "]"}); names.push_back(n + "/"); }
		for (auto & n : files) {
			std::string e = lower_ext(n);
			for (auto & c : e) c = toupper(c);
			l.items.push_back({n.substr(0, n.size() - e.size() - 1), e});
			names.push_back(n);
		}
		if (names.empty()) {
			l.header = { T(L_NO_GAMES1), T(L_NO_GAMES2) };
		} else {
			char h[64];
			snprintf(h, sizeof(h), T(L_GAMES_COUNT), (unsigned) files.size(), (unsigned) dirs.size());
			l.header = { h };
		}
		l.sel = games_sel;
		int r = l.run();
		if (r < 0) return r;
		games_sel = r;

		const std::string & n = names[r];
		if (n == "..") {
			games_cwd = games_cwd.substr(0, games_cwd.rfind('/'));
			games_sel = 0;
		} else if (n.back() == '/') {
			games_cwd += "/" + n.substr(0, n.size() - 1);
			games_sel = 0;
		} else {
			int a = game_action_screen(games_cwd + "/" + n);
			if (a == LIST_CLOSE) return LIST_CLOSE;
		}
	}
}


/*
 *  Snapshots: SAVES_DIR/<game file>_<slot>.fss, e.g. Great_Giana.d64_1.fss
 */

static std::string slot_path(int slot)
{
	return std::string(SAVES_DIR) + "/" + game_id() + "_" + std::to_string(slot + 1) + ".fss";
}

static int snapshot_screen(bool save)
{
	mkdir(SAVES_DIR, 0777);
	ListScreen l;
	l.title = T(save ? L_M_SAVE : L_M_LOAD);
	l.header = { media_line(L_GAME, game_id()) };
	l.help = T(save ? L_SAVE_HELP : L_LOAD_HELP);

	auto refresh = [&]() {
		l.items.clear();
		for (int i = 0; i < NAV_SAVE_SLOTS; ++i) {
			struct stat st;
			bool used = stat(slot_path(i).c_str(), &st) == 0;
			l.items.push_back({T(L_SLOT) + std::to_string(i + 1), T(used ? L_SLOT_USED : L_SLOT_FREE), save || used});
		}
	};
	refresh();
	l.on_select = [&](int i) {
		if (unlink(slot_path(i).c_str()) == 0) {
			l.message = T(L_SLOT) + std::to_string(i + 1) + T(L_SLOT_DELETED);
			l.message_col = COL_OK;
		}
		refresh();
		return true;
	};

	while (true) {
		int r = l.run();
		if (r < 0) return r;
		std::string err;
		const std::string path = slot_path(r);
		if (save) {
			l.message = T(L_SAVING);
			l.draw();
			if (TheC64->SaveSnapshot(path, err)) {
				LOGF_NAV("stan zapisany: %s\n", path.c_str());
				return LIST_CLOSE;
			}
		} else {
			if (TheC64->LoadSnapshot(path, &ThePrefs, err)) {
				guess_running_game();
				LOGF_NAV("stan wczytany: %s\n", path.c_str());
				return LIST_CLOSE;
			}
		}
		LOGE("nav", "BLAD stanu %s: %s\n", path.c_str(), err.c_str());
		l.message = T(L_ERROR) + err;
		l.message_col = COL_ERR;
		refresh();
	}
}


/*
 *  New blank disk: GAMES_DIR/diskNN.d64 (first free number), inserted into drive 8
 */

static constexpr long BLANK_D64_SIZE = NUM_SECTORS_35 * 256;

// Returns the file name, empty = error (err = text for the user)
static std::string create_blank_disk(LangString & err)
{
	mkdir(GAMES_DIR, 0777);
	err = L_NEW_ERR;
	if (ESP32_StorageTotal() - ESP32_StorageUsed() < BLANK_D64_SIZE + 16384) {
		err = L_NEW_NO_SPACE;
		return "";
	}
	for (int i = 1; i < 1000; ++i) {
		char name[16];
		snprintf(name, sizeof(name), "disk%02d.d64", i);
		const std::string path = std::string(GAMES_DIR) + "/" + name;
		struct stat st;
		if (stat(path.c_str(), &st) == 0) continue;		// never overwrite a file

		if (CreateDiskImageFile(path) && stat(path.c_str(), &st) == 0 && st.st_size == BLANK_D64_SIZE) {
			return path;
		}
		unlink(path.c_str());
		LOGE("nav", "BLAD: nie mozna utworzyc %s\n", path.c_str());
		return "";
	}
	return "";
}


/*
 *  Datasette: PLAY / STOP / rewind (.tap)
 */

static int tape_screen()
{
	enum { T_PLAY, T_STOP, T_REWIND };
	ListScreen l;
	l.title = T(L_TAPE_DECK);
	const bool tape = ! ThePrefs.TapePath.empty();
	l.items = {
		{T(L_TAPE_PLAY), "", tape},
		{T(L_TAPE_STOP), "", tape},
		{T(L_TAPE_REWIND), "", tape},
	};
	while (true) {
		const bool play = TheC64->TapeButtonState() == TapeState::Play;
		l.header = { media_line(L_TAPE, ThePrefs.TapePath) };
		if (tape) {
			l.header.push_back(T(L_TAPE_POS) + std::to_string(TheC64->TapePosition()) + "%  " + (play ? "PLAY" : "STOP"));
		}
		int r = l.run();
		if (r < 0) return r;
		switch (r) {
			case T_PLAY:
				TheC64->SetTapeButtons(TapeState::Play);
				LOGF_NAV("tasma: PLAY (%d%%)\n", TheC64->TapePosition());
				return LIST_CLOSE;		// the tape moves only while the C64 runs
			case T_REWIND:
				TheC64->RewindTape();
				[[fallthrough]];		// rewinding releases PLAY
			case T_STOP:
				TheC64->SetTapeButtons(TapeState::Stop);
				LOGF_NAV("tasma: STOP (%d%%)\n", TheC64->TapePosition());
				break;
		}
	}
}


/*
 *  Eject media
 */

static int eject_screen()
{
	enum { E_DISK, E_TAPE, E_CART, E_ALL, E_SAVE, E_NEW_DISK, E_TAPE_DECK };
	ListScreen l;
	l.title = T(L_EJECT_TITLE);
	auto medium = [&](LangString text, const std::string & path) {
		// name in the space that is left after the text, not cut off by the edge of the screen
		l.items.push_back({T(text), short_name(path, std::max(4, cols - 3 - NavTextWidth(T(text)))), ! path.empty()});
	};
	auto refresh = [&]() {
		l.items.clear();
		medium(L_EJECT_DISK, ThePrefs.DrivePath[0]);
		medium(L_EJECT_TAPE, ThePrefs.TapePath);
		medium(L_EJECT_CART, ThePrefs.CartridgePath);
		l.items.push_back({T(L_EJECT_ALL)});
		l.items.push_back({T(L_EJECT_SAVE)});
		l.items.push_back({T(L_NEW_DISK)});
		l.items.push_back({T(L_TAPE_DECK)});
	};
	refresh();
	int r;
	while ((r = l.run()) >= E_SAVE) {
		l.message.clear();
		l.message_col = COL_OK;
		if (r == E_TAPE_DECK) {
			if (tape_screen() == LIST_CLOSE) return LIST_CLOSE;
			continue;
		}
		if (r == E_NEW_DISK) {
			l.message = T(L_NEW_CREATING);
			l.draw();
			LangString err;
			const std::string path = create_blank_disk(err);
			if (path.empty()) {
				l.message = T(err);
				l.message_col = COL_ERR;
			} else {
				use_disk(path, false);
				l.message = T(L_NEW_DONE) + base_name(path);
				refresh();
			}
			continue;
		}
		// Save startup state: the media inserted now are written to frodo.cfg and inserted
		// again after power-up (a cartridge also starts again); other settings are saved too
		startup_media_from_prefs();
		save_settings();
		LOGF_NAV("stan uruchomienia zapisany: dysk %s, tasma %s, cartridge %s\n",
		         startup_media.drive[0].empty() ? "-" : startup_media.drive[0].c_str(),
		         startup_media.tape.empty() ? "-" : startup_media.tape.c_str(),
		         startup_media.cartridge.empty() ? "-" : startup_media.cartridge.c_str());
		l.message = T(L_SAVED);
	}
	if (r < 0) return r;

	auto p = std::make_unique<Prefs>(ThePrefs);
	if (r == E_DISK || r == E_ALL) p->DrivePath[0].clear();
	if (r == E_TAPE || r == E_ALL) p->TapePath.clear();
	if (r == E_CART || r == E_ALL) p->CartridgePath.clear();
	if (r == E_ALL) {
		p->LoadProgram.clear();
		current_game.clear();
		running_game.clear();
	}
	p->Emul1541Proc = emul1541_for(p->DrivePath[0]);
	apply_prefs(*p);
	if (r == E_CART || r == E_ALL) TheC64->Reset(true);
	return LIST_CLOSE;
}


/*
 *  Settings
 */

static int settings_screen()
{
	enum { S_VOLUME, S_MUTE, S_JOY, S_1541, S_SID, S_PALETTE, S_BRIGHT, S_LIMIT, S_FASTRESET, S_LANG, S_SAVE };
	ListScreen l;
	auto yes = [](bool b) { return std::string(T(b ? L_YES : L_NO)); };
	auto bar = [](int v, int max) {
		return std::string(v, '#') + std::string(max - v, '-') + " " + std::to_string(v);
	};
	auto refresh = [&]() {
		l.title = T(L_M_SETTINGS);		// language can change here
		l.help = T(L_SET_HELP);
		l.items.clear();
		l.items.push_back({T(L_SET_VOLUME), bar(ESP32_AudioGetVolume(), 12)});
		l.items.push_back({T(L_SET_MUTE), yes(ESP32_AudioGetMute())});
		l.items.push_back({T(L_SET_JOY), ThePrefs.JoystickSwap ? "1" : "2"});
		l.items.push_back({T(L_SET_1541), has_drive_rom() ? yes(set_emul1541) : T(L_NO_ROM), has_drive_rom()});
		l.items.push_back({T(L_SET_SID), ThePrefs.SIDType == SIDTYPE_DIGITAL_8580 ? "8580" :
		                                 ThePrefs.SIDType == SIDTYPE_NONE ? T(L_SID_OFF) : "6581"});
		l.items.push_back({T(L_SET_PALETTE), ThePrefs.Palette == PALETTE_COLODORE ? "Colodore" : "Pepto"});
		l.items.push_back({T(L_SET_BRIGHT), bar(set_brightness, 10)});
		l.items.push_back({T(L_SET_SPEED), ThePrefs.LimitSpeed ? "100%" : "turbo"});
		l.items.push_back({T(L_SET_FASTRESET), yes(ThePrefs.FastReset)});
		l.items.push_back({T(L_SET_LANG), ESP32_LangName()});
		l.items.push_back({T(L_SET_SAVE), ""});
	};
	refresh();

	l.on_change = [&](int i, int dir) {
		auto p = std::make_unique<Prefs>(ThePrefs);
		bool prefs_changed = true;
		const int d = dir == 0 ? 1 : dir;
		switch (i) {
			case S_VOLUME:
				if (dir == 0) return false;
				ESP32_AudioSetVolume(ESP32_AudioGetVolume() + d);
				prefs_changed = false;
				break;
			case S_MUTE:
				ESP32_AudioSetMute(! ESP32_AudioGetMute());
				prefs_changed = false;
				break;
			case S_JOY:
				p->JoystickSwap = ! p->JoystickSwap;
				break;
			case S_1541:
				set_emul1541 = ! set_emul1541;
				p->Emul1541Proc = emul1541_for(p->DrivePath[0]);
				break;
			case S_SID: {
				static const int order[] = { SIDTYPE_DIGITAL_6581, SIDTYPE_DIGITAL_8580, SIDTYPE_NONE };
				int k = 0;
				while (k < 3 && order[k] != p->SIDType) ++k;
				p->SIDType = order[(k + (d > 0 ? 1 : 2)) % 3];
				break;
			}
			case S_PALETTE:
				p->Palette = (p->Palette == PALETTE_COLODORE) ? PALETTE_PEPTO : PALETTE_COLODORE;
				break;
			case S_BRIGHT:
				if (dir == 0) return false;
				set_brightness = std::clamp(set_brightness + d, 1, 10);
				ESP32_LCDSetBrightness(brightness_pwm(set_brightness));
				prefs_changed = false;
				break;
			case S_LIMIT:
				p->LimitSpeed = ! p->LimitSpeed;
				break;
			case S_FASTRESET:
				p->FastReset = ! p->FastReset;
				break;
			case S_LANG:
				ESP32_Lang = (ESP32_Lang + LANG_COUNT + d) % LANG_COUNT;
				prefs_changed = false;
				break;
			default:
				return false;
		}
		if (prefs_changed) {
			apply_prefs(*p);
		}
		settings_dirty = true;
		refresh();
		l.message.clear();
		return true;
	};

	while (true) {
		int r = l.run();
		if (r == S_SAVE) {
			save_settings();
			l.message = T(L_SAVED);
			continue;
		}
		if (r >= 0) {
			continue;		// A on a value item that has no "next" (volume, brightness)
		}
		if (settings_dirty) {
			save_settings();
		}
		return r;
	}
}


/*
 *  Info
 */

static int info_screen()
{
	auto roms = ThePrefs.SelectedROMPaths();
	auto rom = [&](const char * n, const std::string & p) {
		return std::string(n) + (p.empty() ? T(L_MISSING) : short_name(p, 20));
	};
	char mem[64];
	snprintf(mem, sizeof(mem), T(L_INFO_MEM),
	         (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024,
	         (unsigned) heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
	std::vector<std::string> lines = {
		std::string(T(L_INFO_VERSION)) + APP_VERSION,
		std::string(VERSION_STRING) + T(L_INFO_ON),
		"(C) Christian Bauer, GNU GPL v2",
		"port TomaszOp",
		"github.com/TomaszOp/Esp32s3_c64Frodo",		// full https:// URL does not fit (max 38 chars)
		mem,
		rom("Kernal: ", roms.KernalROMPath),
		rom("1541:   ", roms.DriveROMPath),
		media_line(L_DISK, ThePrefs.DrivePath[0]),
		media_line(L_TAPE, ThePrefs.TapePath),
		media_line(L_CART, ThePrefs.CartridgePath),
		std::string(T(L_INFO_BUTTONS)) + BTN_B_KEY + " SEL=" + BTN_SELECT_KEY,
		std::string("START=") + BTN_START_KEY + T(L_INFO_SOUND),
		"WiFi: " + ESP32_WiFiInfo(),
	};
	// Long SSID: drop "http://" so the address still fits on the line
	std::string & w = lines.back();
	if (text_width(w) > cols - 2) {
		auto h = w.find("http://");
		if (h != std::string::npos) w.erase(h, 7);
	}
	return show_text(T(L_M_INFO), lines);
}


/*
 *  Main menu
 */

// Print screen of the game (cover); message for the status line of the main menu.
// Returns LIST_CLOSE when MENU was pressed on the question.
static int shot_screen(std::string & message, uint8_t & message_col)
{
	std::string name;
	ShotResult r = ESP32_ShotTake(false, name);
	if (r == SHOT_BASIC) {
		ListScreen l;
		l.title = T(L_M_SHOT);
		l.header = { T(L_SHOT_BASIC) };
		l.items = { {T(L_SHOT_CANCEL)}, {T(L_SHOT_ANYWAY)} };
		const int k = l.run();
		if (k != 1) return k == LIST_CLOSE ? LIST_CLOSE : LIST_BACK;
		r = ESP32_ShotTake(true, name);
	}
	const bool ok = (r == SHOT_OK);
	message_col = ok ? COL_OK : COL_ERR;
	const std::string l = std::string(T(L_SAVED)) + ": ";
	message = ok ? l + short_name(name, cols - 2 - text_width(l)) : T(L_SHOT_ERR);
	return LIST_BACK;
}

static int main_menu()
{
	enum { M_GAMES, M_DIR, M_RESTART, M_EJECT, M_SAVE, M_LOAD, M_SHOT, M_RESET, M_SETTINGS, M_INFO, M_BACK };
	static int sel = 0;
	std::string message;
	uint8_t message_col = COL_OK;

	while (true) {
		const std::string & dp = ThePrefs.DrivePath[0];
		const bool can_dir = (lower_ext(dp) == "d64" || lower_ext(dp) == "x64");

		ListScreen l;
		l.title = "";		// "NAVIGATION"
		l.header = {
			media_line(L_DISK, dp),
			media_line(L_TAPE, ThePrefs.TapePath),
			media_line(L_CART, ThePrefs.CartridgePath),
		};
		l.items = {
			{T(L_M_GAMES)},
			{T(L_M_DIR), "", can_dir},
			{T(L_M_RESTART), "", media_inserted()},
			{T(L_M_EJECT)},
			{T(L_M_SAVE)},
			{T(L_M_LOAD)},
			{T(L_M_SHOT), "", ! running_game.empty()},
			{T(L_M_RESET)},
			{T(L_M_SETTINGS)},
			{T(L_M_INFO)},
			{T(L_M_BACK)},
		};
		l.sel = sel;
		l.message = message;
		l.message_col = message_col;
		int r = l.run();
		if (r < 0) return r;
		sel = r;
		message.clear();

		int a = LIST_BACK;
		switch (r) {
			case M_GAMES:    a = games_screen(); break;
			case M_DIR:      a = disk_directory_screen(dp); break;
			case M_RESTART:  restart_game(); a = LIST_CLOSE; break;
			case M_EJECT:    a = eject_screen(); break;
			case M_SAVE:     a = snapshot_screen(true); break;
			case M_LOAD:     a = snapshot_screen(false); break;
			case M_SHOT:     a = shot_screen(message, message_col); break;
			case M_RESET: {
				auto p = std::make_unique<Prefs>(ThePrefs);
				p->LoadProgram.clear();
				apply_prefs(*p);
				TheC64->Reset(true);
				a = LIST_CLOSE;
				break;
			}
			case M_SETTINGS: a = settings_screen(); break;
			case M_INFO:     a = info_screen(); break;
			case M_BACK:     a = LIST_CLOSE; break;
		}
		if (a == LIST_CLOSE) return LIST_CLOSE;
	}
}


/*
 *  Start a game requested by the web page (called in vblank)
 */

static std::mutex run_mutex;
static std::string run_request;

void ESP32_NavRequestRun(const std::string & path)
{
	std::lock_guard<std::mutex> lock(run_mutex);
	run_request = path;
}

void ESP32_NavPoll()
{
	std::string path;
	{
		std::lock_guard<std::mutex> lock(run_mutex);
		if (run_request.empty()) return;
		path.swap(run_request);
	}
	const std::string e = lower_ext(path);
	LOGF_NAV("start z WWW: %s\n", path.c_str());
	if (e == "prg") use_prg(path);
	else if (e == "crt") use_cartridge(path);
	else if (e == "tap") use_tape(path, true);
	else if (is_game_file(path)) use_disk(path, true);
}


/*
 *  Called by C64::vblank() with emulation and sound paused
 */

bool Frodo::RunPrefsEditor()
{
	if (! nav_open_screen()) {
		return true;
	}
	LOGF_NAV("otwarte\n");
	TheC64->SyncDisks(true);		// saved files are safe when the power is switched off in NAV
	ESP32_NavOpen = true;
	in_prev = ESP32_InputRead();		// MENU is still pressed
	in_hold_ms = 0;

	main_menu();

	// Wait until buttons are released, so the game does not see them
	for (int i = 0; i < 50 && (ESP32_InputRead() & ~(IN_MUTE | IN_KBD)); ++i) {
		vTaskDelay(pdMS_TO_TICKS(20));
	}
	ESP32_NavOpen = false;
	if (settings_dirty) {
		save_settings();
	}
	LOGF_NAV("zamkniete\n");
	return true;		// keep emulator running
}
