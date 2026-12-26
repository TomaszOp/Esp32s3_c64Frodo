/*
 *  navfont_ESP32.h - litery ze znakami diakrytycznymi dla menu NAV i czytanie UTF-8
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Czcionka NAV to char ROM C64 (tylko ASCII). Litery PL, ES, FR, DE i CS powstaja z litery
 *  C64 i znaku dorysowanego nad nia (male litery maja dwa puste wiersze u gory) albo pod nia.
 *  Wielka litera zajmuje 7 wierszy, wiec jest przesuwana w dol i traci jeden powtorzony wiersz.
 *  Litery, ktorych tak zlozyc sie nie da, maja wlasny wzor 8x8.
 *  Nowy znak: dopisz go w nav_accents albo nav_glyphs.
 */

#ifndef NAVFONT_ESP32_H
#define NAVFONT_ESP32_H

#include <stdint.h>

enum NavMark : uint8_t {
	MARK_ACUTE, MARK_GRAVE, MARK_CIRC, MARK_CARON, MARK_UMLAUT, MARK_TILDE, MARK_RING, MARK_DOT,	// nad litera
	MARK_CEDILLA, MARK_OGONEK,		// pod litera
};

// Dwa gorne wiersze (pod litera: tylko drugi bajt = dolny wiersz)
inline constexpr uint8_t nav_marks[][2] = {
	{ 0x0c, 0x18 }, { 0x30, 0x18 }, { 0x18, 0x24 }, { 0x24, 0x18 }, { 0x66, 0x00 }, { 0x32, 0x4c }, { 0x18, 0x18 }, { 0x18, 0x00 },
	{ 0x00, 0x18 }, { 0x00, 0x06 },
};

struct NavAccent { char16_t ch; char base; NavMark mark; };

inline constexpr NavAccent nav_accents[] = {
	{u'á', 'a', MARK_ACUTE},  {u'é', 'e', MARK_ACUTE},  {u'í', 'i', MARK_ACUTE},  {u'ó', 'o', MARK_ACUTE},  {u'ú', 'u', MARK_ACUTE},
	{u'ý', 'y', MARK_ACUTE},  {u'ć', 'c', MARK_ACUTE},  {u'ń', 'n', MARK_ACUTE},  {u'ś', 's', MARK_ACUTE},  {u'ź', 'z', MARK_ACUTE},
	{u'Á', 'A', MARK_ACUTE},  {u'É', 'E', MARK_ACUTE},  {u'Í', 'I', MARK_ACUTE},  {u'Ó', 'O', MARK_ACUTE},  {u'Ú', 'U', MARK_ACUTE},
	{u'Ý', 'Y', MARK_ACUTE},  {u'Ć', 'C', MARK_ACUTE},  {u'Ń', 'N', MARK_ACUTE},  {u'Ś', 'S', MARK_ACUTE},  {u'Ź', 'Z', MARK_ACUTE},
	{u'à', 'a', MARK_GRAVE},  {u'è', 'e', MARK_GRAVE},  {u'ù', 'u', MARK_GRAVE},
	{u'À', 'A', MARK_GRAVE},  {u'È', 'E', MARK_GRAVE},  {u'Ù', 'U', MARK_GRAVE},
	{u'â', 'a', MARK_CIRC},   {u'ê', 'e', MARK_CIRC},   {u'î', 'i', MARK_CIRC},   {u'ô', 'o', MARK_CIRC},   {u'û', 'u', MARK_CIRC},
	{u'Â', 'A', MARK_CIRC},   {u'Ê', 'E', MARK_CIRC},   {u'Î', 'I', MARK_CIRC},   {u'Ô', 'O', MARK_CIRC},   {u'Û', 'U', MARK_CIRC},
	{u'č', 'c', MARK_CARON},  {u'ě', 'e', MARK_CARON},  {u'ň', 'n', MARK_CARON},  {u'ř', 'r', MARK_CARON},  {u'š', 's', MARK_CARON},
	{u'ž', 'z', MARK_CARON},
	{u'Č', 'C', MARK_CARON},  {u'Ě', 'E', MARK_CARON},  {u'Ň', 'N', MARK_CARON},  {u'Ř', 'R', MARK_CARON},  {u'Š', 'S', MARK_CARON},
	{u'Ž', 'Z', MARK_CARON},  {u'Ď', 'D', MARK_CARON},  {u'Ť', 'T', MARK_CARON},
	{u'ä', 'a', MARK_UMLAUT}, {u'ë', 'e', MARK_UMLAUT}, {u'ï', 'i', MARK_UMLAUT}, {u'ö', 'o', MARK_UMLAUT}, {u'ü', 'u', MARK_UMLAUT},
	{u'ÿ', 'y', MARK_UMLAUT},
	{u'Ä', 'A', MARK_UMLAUT}, {u'Ë', 'E', MARK_UMLAUT}, {u'Ï', 'I', MARK_UMLAUT}, {u'Ö', 'O', MARK_UMLAUT}, {u'Ü', 'U', MARK_UMLAUT},
	{u'ñ', 'n', MARK_TILDE},  {u'Ñ', 'N', MARK_TILDE},
	{u'ů', 'u', MARK_RING},   {u'Ů', 'U', MARK_RING},
	{u'ż', 'z', MARK_DOT},    {u'Ż', 'Z', MARK_DOT},
	{u'ç', 'c', MARK_CEDILLA},{u'Ç', 'C', MARK_CEDILLA},
	{u'ą', 'a', MARK_OGONEK}, {u'ę', 'e', MARK_OGONEK}, {u'Ą', 'A', MARK_OGONEK}, {u'Ę', 'E', MARK_OGONEK},
};

struct NavGlyph { char16_t ch; uint8_t rows[8]; };

inline constexpr NavGlyph nav_glyphs[] = {
	{u'ł', {0x00, 0x38, 0x18, 0x1c, 0x38, 0x18, 0x3c, 0x00}},
	{u'Ł', {0x60, 0x60, 0x68, 0x70, 0xe0, 0x60, 0x7e, 0x00}},
	{u'ď', {0x03, 0x0b, 0x0a, 0x38, 0x68, 0x68, 0x38, 0x00}},
	{u'ť', {0x03, 0x33, 0x7a, 0x30, 0x30, 0x30, 0x1c, 0x00}},
	{u'ß', {0x3c, 0x66, 0x66, 0x6c, 0x66, 0x66, 0x6c, 0x00}},
	{u'æ', {0x00, 0x00, 0x7c, 0x1b, 0x7f, 0xd8, 0x7e, 0x00}},
	{u'œ', {0x00, 0x00, 0x76, 0xdb, 0xdf, 0xd8, 0x76, 0x00}},
	{u'¿', {0x18, 0x00, 0x18, 0x30, 0x60, 0x66, 0x3c, 0x00}},
	{u'¡', {0x18, 0x00, 0x00, 0x18, 0x18, 0x18, 0x18, 0x00}},
};

// Nastepny znak napisu UTF-8, s przesuwa sie za niego. Zly bajt (np. nazwa pliku w innym kodowaniu) = '?'
constexpr uint32_t NavNextChar(const char * & s)
{
	const uint8_t c = (uint8_t) *s++;
	if (c < 0x80) return c;
	const int more = (c >= 0xc2 && c <= 0xdf) ? 1 : (c & 0xf0) == 0xe0 ? 2 : (c >= 0xf0 && c <= 0xf4) ? 3 : 0;
	if (more == 0) return '?';
	uint32_t ch = c & (0x3f >> more);
	for (int i = 0; i < more; ++i) {
		if (((uint8_t) s[i] & 0xc0) != 0x80) return '?';
		ch = (ch << 6) | ((uint8_t) s[i] & 0x3f);
	}
	s += more;
	return ch;
}

// Liczba znakow (kolumn na ekranie)
constexpr int NavTextWidth(const char * s)
{
	int n = 0;
	while (*s) { NavNextChar(s); ++n; }
	return n;
}

constexpr const NavAccent * NavFindAccent(uint32_t ch)
{
	for (const NavAccent & a : nav_accents) if (a.ch == ch) return &a;
	return nullptr;
}

constexpr const NavGlyph * NavFindGlyph(uint32_t ch)
{
	for (const NavGlyph & g : nav_glyphs) if (g.ch == ch) return &g;
	return nullptr;
}

// Znaki ASCII, ktore sa w char ROM (jak ascii_to_screen w nav_ESP32.cpp)
constexpr bool NavFontHas(uint32_t ch)
{
	if (ch < 0x80) return (ch >= 0x20 && ch <= 0x5b) || (ch >= ']' && ch <= '_') || (ch >= 'a' && ch <= 'z') || ch == '|';
	return NavFindAccent(ch) != nullptr || NavFindGlyph(ch) != nullptr;
}

// Dorysowuje znak do litery: rows = wzor litery 8x8 (wejscie i wyjscie)
constexpr void NavAddMark(uint8_t * rows, char base, NavMark mark)
{
	const uint8_t * m = nav_marks[mark];
	if (mark == MARK_CEDILLA || mark == MARK_OGONEK) {
		rows[7] = m[1];
		return;
	}
	if (base >= 'A' && base <= 'Z') {
		int drop = 3;		// wiersz do usuniecia: pierwszy taki sam jak nastepny
		for (int i = 1; i < 6; ++i) {
			if (rows[i] == rows[i + 1]) { drop = i; break; }
		}
		for (int y = 7; y > drop + 1; --y) rows[y] = rows[y - 1];
		for (int y = drop + 1; y >= 2; --y) rows[y] = rows[y - 2];
	}
	rows[0] = m[0];
	rows[1] = m[1];
}

#endif // NAVFONT_ESP32_H
