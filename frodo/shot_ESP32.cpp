/*
 *  shot_ESP32.cpp - print screen gry (okladka) jako PNG, opis: shot_ESP32.h
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Emulator (rdzen 1) tylko kopiuje klatke do bufora w PSRAM. Kodowanie PNG i zapis dla strony WWW
 *  robi zadanie serwera (rdzen 0), dla NAV - emulator, ktory i tak wtedy stoi.
 *  Wlasny maly koder (deflate ze stalymi kodami Huffmana): bez duzych tablic na stosie zadania.
 */

#include "sysdeps.h"

#include "main.h"
#include "C64.h"
#include "Display.h"
#include "log_ESP32.h"
#include "esp32_platform.h"
#include "shot_ESP32.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>


// 320x200 screen with a part of the border, the same cut-out as on a 320x240 LCD
static constexpr int SHOT_W = 320, SHOT_H = 240;
static constexpr int SHOT_X = (DISPLAY_X - SHOT_W) / 2, SHOT_Y = (DISPLAY_Y - SHOT_H) / 2;
static constexpr int ROW_BYTES = 1 + SHOT_W / 2;			// PNG filter byte + 2 pixels per byte
static constexpr int RAW_SIZE = ROW_BYTES * SHOT_H;

struct Shot {
	uint8_t raw[RAW_SIZE];
	uint16_t palette[16];		// RGB565, byte-swapped (as for the LCD)
	std::string game;			// path of the game file
};


/*
 *  PNG encoder
 */

static uint32_t crc32_of(const char * p, size_t n)
{
	static const uint32_t t[16] = {
		0x00000000, 0x1db71064, 0x3b6e20c8, 0x26d930ac, 0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
		0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c, 0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c
	};
	uint32_t c = 0xffffffff;
	while (n--) {
		c ^= (uint8_t) *p++;
		c = (c >> 4) ^ t[c & 15];
		c = (c >> 4) ^ t[c & 15];
	}
	return ~c;
}

static void put32(std::string & o, uint32_t v)
{
	for (int s = 24; s >= 0; s -= 8) o += (char) (v >> s);
}

static void put_chunk(std::string & o, const char * type, const std::string & data)
{
	put32(o, data.size());
	const size_t start = o.size();
	o += type;
	o += data;
	put32(o, crc32_of(o.data() + start, o.size() - start));
}

struct BitWriter {
	std::string & o;
	uint32_t acc = 0;
	int n = 0;

	void bits(uint32_t v, int count)			// LSB first
	{
		acc |= v << n;
		n += count;
		while (n >= 8) { o += (char) acc; acc >>= 8; n -= 8; }
	}
	void code(uint32_t v, int count)			// Huffman code: MSB first
	{
		uint32_t r = 0;
		for (int i = 0; i < count; ++i) r |= ((v >> i) & 1) << (count - 1 - i);
		bits(r, count);
	}
	void symbol(int s)							// fixed literal / length code
	{
		if (s < 144) code(0x30 + s, 8);
		else if (s < 256) code(0x190 + s - 144, 9);
		else if (s < 280) code(s - 256, 7);
		else code(0xc0 + s - 280, 8);
	}
	void match(int len, int dist)
	{
		static const uint16_t lb[] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
		static const uint8_t  le[] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
		static const uint16_t db[] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,
		                               4097,6145,8193,12289,16385,24577 };
		int i = 28;
		while (lb[i] > len) --i;
		symbol(257 + i);
		bits(len - lb[i], le[i]);
		int d = 29;
		while (db[d] > dist) --d;
		code(d, 5);
		bits(dist - db[d], d < 2 ? 0 : d / 2 - 1);
	}
};

// zlib stream of the picture: LZ77 with hash chains, one block with fixed Huffman codes
static bool deflate_raw(const uint8_t * p, std::string & o)
{
	static constexpr int HASH = 4096, WINDOW = 32768, MAX_CHAIN = 32;
	static_assert(RAW_SIZE < 0xffff);			// positions + 1 fit in 16 bits
	auto * head = (uint16_t *) ESP32_AllocSlow((HASH + RAW_SIZE) * sizeof(uint16_t));
	if (head == nullptr) return false;
	memset(head, 0, HASH * sizeof(uint16_t));
	uint16_t * prev = head + HASH;				// previous position + 1 with the same hash, 0 = none

	auto insert = [&](int i) {
		if (i + 3 > RAW_SIZE) return;
		const unsigned h = ((p[i] << 8 ^ p[i + 1] << 4 ^ p[i + 2]) * 2654435761u) >> 20;
		prev[i] = head[h];
		head[h] = i + 1;
	};

	o += "\x78\x01";
	BitWriter w{o};
	w.bits(1, 1);		// last block
	w.bits(1, 2);		// fixed codes
	int i = 0;
	while (i < RAW_SIZE) {
		int best = 0, dist = 0;
		insert(i);
		if (i + 3 <= RAW_SIZE) {
			const int max = std::min(258, RAW_SIZE - i);
			int c = prev[i];
			for (int n = 0; c != 0 && n < MAX_CHAIN; ++n) {
				const int q = c - 1;
				if (i - q > WINDOW) break;
				int l = 0;
				while (l < max && p[q + l] == p[i + l]) ++l;
				if (l > best) { best = l; dist = i - q; if (l == max) break; }
				c = prev[q];
			}
		}
		if (best >= 3) {
			w.match(best, dist);
			for (int k = 1; k < best; ++k) insert(i + k);
			i += best;
		} else {
			w.symbol(p[i++]);
		}
	}
	w.symbol(256);
	w.bits(0, 7);		// flush
	free(head);

	uint32_t a = 1, b = 0;		// Adler-32
	for (int k = 0; k < RAW_SIZE; ++k) { a = (a + p[k]) % 65521; b = (b + a) % 65521; }
	put32(o, b << 16 | a);
	return true;
}

static bool encode_png(const Shot & s, std::string & png)
{
	std::string plte, idat, ihdr;
	for (uint16_t sw : s.palette) {
		const uint16_t c = (sw >> 8) | (sw << 8);
		const int r = c >> 11, g = (c >> 5) & 0x3f, b = c & 0x1f;
		plte += (char) (r << 3 | r >> 2);
		plte += (char) (g << 2 | g >> 4);
		plte += (char) (b << 3 | b >> 2);
	}
	idat.reserve(16384);
	if (! deflate_raw(s.raw, idat)) return false;
	put32(ihdr, SHOT_W);
	put32(ihdr, SHOT_H);
	ihdr += std::string("\x04\x03\x00\x00\x00", 5);		// 4 bits, palette
	png.clear();
	png.reserve(idat.size() + 256);
	png += "\x89PNG\r\n\x1a\n";
	put_chunk(png, "IHDR", ihdr);
	put_chunk(png, "PLTE", plte);
	put_chunk(png, "IDAT", idat);
	put_chunk(png, "IEND", "");
	return true;
}


/*
 *  File: GAMES_DIR/dir/game.d64 -> SHOTS_DIR/dir/game.d64.png (full name: the same game may exist as .d64 and .t64)
 */

static std::string shot_path(const std::string & game)
{
	const std::string games = GAMES_DIR "/";
	std::string rel = game.compare(0, games.size(), games) == 0 ? game.substr(games.size()) : game.substr(game.rfind('/') + 1);
	return std::string(SHOTS_DIR) + "/" + rel + ".png";
}

static ShotResult encode_and_save(const Shot & s, std::string & name)
{
	std::string png;
	static std::mutex file_mutex;		// NAV and the web server
	std::lock_guard<std::mutex> lock(file_mutex);

	const std::string path = shot_path(s.game), tmp = path + ".part";
	name = path.substr(path.rfind('/') + 1);
	if (! encode_png(s, png)) {
		LOGE("shot", "BLAD: brak pamieci na obrazek\n");
		return SHOT_ERROR;
	}
	if (ESP32_StorageTotal() - ESP32_StorageUsed() < png.size() + 16384) {
		LOGE("shot", "BLAD: brak miejsca na %s\n", path.c_str());
		return SHOT_ERROR;
	}
	for (size_t p = strlen(SHOTS_DIR); p != std::string::npos; p = path.find('/', p + 1)) {
		mkdir(path.substr(0, p).c_str(), 0777);
	}
	// The old picture is removed only when the new one is complete
	FILE * f = fopen(tmp.c_str(), "wb");
	bool ok = f != nullptr && fwrite(png.data(), 1, png.size(), f) == png.size();
	if (f != nullptr && fclose(f) != 0) ok = false;
	if (ok) {
		unlink(path.c_str());
		ok = rename(tmp.c_str(), path.c_str()) == 0;
	}
	if (! ok) {
		unlink(tmp.c_str());
		LOGE("shot", "BLAD: nie moge zapisac %s\n", path.c_str());
		return SHOT_ERROR;
	}
	LOGF_NAV("okladka: %s (%u B)\n", path.c_str(), (unsigned) png.size());
	return SHOT_OK;
}


/*
 *  Taking the picture (emulator task)
 */

// The game has ended and BASIC waits for a command. This is KERNAL's own state, not the look of the
// screen: $9D bit 7 = direct mode (RUN clears it), $CC = 0 cursor blinks, $0288 = screen at $0400.
static bool basic_waits()
{
	const uint8_t * ram = TheC64->RAM;
	return (ram[0x9d] & 0x80) != 0 && ram[0xcc] == 0 && ram[0x288] == 0x04;
}

static ShotResult capture(Shot & s, const uint8_t * vic, bool force)
{
	s.game = ESP32_NavGamePath();
	if (s.game.empty()) return SHOT_NO_GAME;
	if (! force && basic_waits()) return SHOT_BASIC;
	const uint16_t * pal = ESP32_DisplayPalette();
	if (pal == nullptr) return SHOT_ERROR;
	memcpy(s.palette, pal, sizeof(s.palette));
	uint8_t * d = s.raw;
	for (int y = 0; y < SHOT_H; ++y) {
		const uint8_t * p = vic + (SHOT_Y + y) * DISPLAY_X + SHOT_X;
		*d++ = 0;			// PNG filter: none
		for (int x = 0; x < SHOT_W; x += 2, p += 2) {
			*d++ = (p[0] & 15) << 4 | (p[1] & 15);
		}
	}
	return SHOT_OK;
}

ShotResult ESP32_ShotTake(bool force, std::string & name)
{
	auto s = std::unique_ptr<Shot>(new (std::nothrow) Shot);
	if (s == nullptr) return SHOT_ERROR;
	const ShotResult r = capture(*s, TheC64->TheDisplay->BitmapBase(), force);
	if (r != SHOT_OK) return r;
	return encode_and_save(*s, name);
}


/*
 *  Request from the web page
 */

enum { REQ_IDLE, REQ_WAITING, REQ_BUSY, REQ_DONE };
static std::atomic<int> req_state = REQ_IDLE;
static Shot * req_shot = nullptr;		// owned by the server task, used by the emulator only in REQ_BUSY
static bool req_force = false;
static ShotResult req_result = SHOT_ERROR;

void ESP32_ShotPoll(const uint8_t * vic_pixels)
{
	int expected = REQ_WAITING;
	if (! req_state.compare_exchange_strong(expected, REQ_BUSY)) return;
	req_result = capture(*req_shot, vic_pixels, req_force);
	req_state = REQ_DONE;
}

ShotResult ESP32_ShotRequest(bool force)
{
	if (ESP32_NavOpen) return SHOT_NAV_OPEN;
	auto s = std::unique_ptr<Shot>(new (std::nothrow) Shot);
	if (s == nullptr) return SHOT_ERROR;
	req_shot = s.get();
	req_force = force;
	req_state = REQ_WAITING;
	for (int i = 0; req_state != REQ_DONE; ++i) {
		int expected = REQ_WAITING;
		if (i >= 100 && req_state.compare_exchange_strong(expected, REQ_IDLE)) {
			return ESP32_NavOpen ? SHOT_NAV_OPEN : SHOT_ERROR;		// no frame for 1 s
		}
		vTaskDelay(pdMS_TO_TICKS(10));
	}
	req_state = REQ_IDLE;
	std::string name;
	return req_result == SHOT_OK ? encode_and_save(*s, name) : req_result;
}
