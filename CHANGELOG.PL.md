# Lista zmian

[English](CHANGELOG.md) | **Polski**

> Jak używać programu: [README.pl.md](README.pl.md). Jak działa kod: [SOURCE.pl.md](SOURCE.pl.md)

## 1.0.3 – 2026-12-28

### Zmienione

* Program nazywa się teraz **RetroBreadbox**: na stronie WWW, w logu przy starcie i jako nazwa własnej sieci WiFi. Nazwa `ap_ssid` zapisana w `wifi.cfg` ma nadal pierwszeństwo przed nową nazwą sieci.

## 1.0.2 – 2026-12-28

### Nowe

* **Pole tekstowe** na stronie WWW KLAWIATURA: wysłany tekst jest wpisywany w C64 klawisz po klawiszu, także wiele linii (np. wklejony program w BASIC-u). *+ RETURN* naciska RETURN na końcu, RUN/STOP przerywa.

### Zmienione

* **Klawiatura na LCD** ma całą szerokość ekranu: F1, F3, F5 i F7 w jednej kolumnie, szerszy RETURN, pełne napisy RESTORE, CTRL, STOP, SHIFT i HOME, strzałki na klawiszach kursora.

## 1.0.1 – 2026-12-28

### Ważne przy aktualizacji

* Wszystkie pliki programu są teraz w jednym katalogu `64Emu/`, na karcie SD i we flash. Przenieś tam `roms/`, `games/`, `wifi.cfg` i pozostałe pliki `.cfg`; stare miejsca nie są przeszukiwane.
* Zapisów stanu z wersji 1.0.0 nie da się wczytać.

### Nowe

* **Okładki gier:** *Zrób print screen* w NAVIGATION i ikona 📷 na stronach WWW JOY 1, JOY 2 i PAD zapisują obraz gry jako PNG w `screenshots/`, pod pełną nazwą pliku gry. Gdy gra się skończyła i C64 czeka w BASIC-u, program najpierw pyta.
* **Gałka albo krzyżak** do wyboru na stronach WWW JOY 1, JOY 2 i PAD. Krzyżak ma skosy, a palec można przesuwać bez odrywania.
* **Ustawienia kontrolera** na stronie WWW: kierunki i zamiana stron, zapisywane na urządzeniu (`web.cfg`) osobno dla JOY 1, JOY 2 i PAD.
* `WEB_PAD_ENABLED` w `board_config.h` może ukryć stronę PAD.
* `MAIN_DIR` w `board_config.h` ustawia nazwę katalogu programu.
* Wersja programu jest widoczna na stronie głównej WWW, w NAVIGATION → Info i w logu przy starcie.

### Zmienione

* Zapisy stanu mają pełną nazwę pliku gry, np. `Great_Giana.d64_1.fss`, więc pliki `.d64`, `.t64` i `.crt` tej samej gry mają osobne sloty.
* Przyciski pełnego ekranu i ustawień na stronie WWW to teraz ikony.
* Menu nazywa się wszędzie NAVIGATION, na stronie WWW i w dokumentacji.
* PlatformIO używa własnego katalogu (`core_dir`), więc projekty z innymi wersjami platformy nie psują już kompilacji (`xtensa-esp32s3-elf-g++: not found`).

### Naprawione

* Cartridge z bankami pamięci (np. Ocean, Magic Desk) po wczytaniu zapisu stanu działały ze złym bankiem.
* README i SOURCE sprawdzone z kodem i poprawione, nowe zrzuty ekranu.

## 1.0.0 – 2026-12-27

Wersja startowa: emulator Commodore 64 dla ESP32-S3 (16 MB flash, 8 MB PSRAM), oparty na Frodo 4.5 „Lite” Christiana Bauera. Działa z pełną prędkością C64 (50 klatek/s PAL).

* Obraz C64 na LCD SPI, dźwięk SID przez I2S, fizyczne przyciski.
* Pliki `.d64`, `.x64`, `.g64`, `.t64`, `.tap`, `.prg` i `.crt`, na karcie SD albo we flash (LittleFS).
* Menu na LCD: gry, katalog dyskietki, zapisy stanu, nowa pusta dyskietka, magnetofon, ustawienia.
* Strona WWW przez WiFi: dwa joysticki, pad, klawiatura C64, menedżer gier z wgrywaniem plików, ustawienia WiFi.
* Klawiatura C64 na LCD.
* Interfejs po polsku, angielsku, hiszpańsku, francusku, niemiecku i czesku.
* Dwie obsługiwane płytki (`BOARD_DEVKITC`, `BOARD_SECOND`).
