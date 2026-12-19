# Esp32s3_c64Frodo – Commodore 64 emulator for ESP32-S3 (Frodo 4.5)

**English** | [Polski](#polski)

> Source code internals and the list of changes against the original Frodo: [SOURCE.md](SOURCE.md)
>
> Folders: `frodo/` = emulator code for ESP32 (compiled), `frodoPc/` = original Frodo PC source (reference only, not compiled), `data/` = ROMs, games and `wifi.cfg` for LittleFS.

## Overview

Esp32s3_c64Frodo is a Commodore 64 emulator for the **ESP32-S3** (tested on ESP32-S3-DevKitC-1 **N16R8**: 16 MB flash, 8 MB PSRAM).
It is built on **Frodo 4.5** by Christian Bauer ([cebix/frodo4](https://github.com/cebix/frodo4), GNU GPL v2), the
"Frodo Lite" variant (line-based emulation), which runs at full C64 speed (50 frames/s PAL) on one ESP32-S3 core.

What you get:

* C64 picture on an SPI LCD (ILI9341 320x240 by default, any panel supported by LovyanGFX), SID sound over I2S (external DAC),
* physical buttons (joystick + C64 keys), a **NAV menu** on the LCD for games, save states and settings,
* a **web page over WiFi** (phone or PC): two joysticks, a gamepad, a full C64 keyboard, a game manager with upload, WiFi settings,
* an **on-screen C64 keyboard** on the LCD,
* games and ROMs on internal flash (LittleFS) **or** an SD card (SD_MMC),
* user interface in **Polish or English** (NAV and the web page).

## Supported files

| Type | What it is | What the emulator does |
|---|---|---|
| **.d64** | 1541 disk image | inserted into drive 8; *Run* = `LOAD"*",8,1` + `RUN`, or pick a file from the disk directory |
| **.x64** | 1541 disk image with header | same as .d64 |
| **.g64** | GCR disk image (copy protection) | drive 8; needs the 1541 ROM, accurate 1541 emulation is switched on automatically |
| **.t64** | tape archive (T64) | opened as drive 8 (Frodo reads T64 like a disk), so it loads with `LOAD"*",8,1` |
| **.tap** | raw tape (C64-TAPE-RAW) | inserted into the datasette; *Run* = `LOAD` + PLAY (slow, like a real tape) |
| **.prg** | program file | loaded straight into memory, then `RUN` |
| **.crt** | cartridge | inserted, C64 reset. Supported types: 0 normal 8K/16K, 4 Simons' BASIC, 5 Ocean, 7 Fun Play, 8 Super Games, 15 C64GS/System 3, 17 Dinamic, 18 Zaxxon, 19 Magic Desk, 21 Comal 80. **Not supported:** EasyFlash, Action Replay, Final Cartridge and other types |
| **.fss** | Frodo snapshot | created by NAV *Save state* (4 slots per game, folder `saves/`) |

ROM files (required, you supply them): `basic*` 8192 B, `kernal*` 8192 B, `char*` 4096 B, optional `*1541*` 16384 B
(file names are matched by prefix and size, case does not matter). Without the 1541 ROM disks still work through fast IEC
emulation; only .g64 and accurate 1541 mode need it.

## Features

### Buttons

| Button (GPIO) | In the game | In NAV |
|---|---|---|
| UP / DOWN / LEFT / RIGHT (1 / 2 / 39 / 40) | joystick | move / change value, page |
| A (16) | FIRE | OK |
| B (18) | C64 key `BTN_B_KEY` (SPACE) | back |
| SELECT (41) | C64 key `BTN_SELECT_KEY` (F1) | delete save state |
| START (7) | C64 key `BTN_START_KEY` (RETURN) | OK |
| MENU (15) | opens NAV | back to the game |
| MUTE (0, BOOT button) | sound on/off | sound on/off |
| KBD (17) | show / hide the LCD keyboard | – |

A button connects the pin to GND (internal pull-up). Set `-1` for a missing button. The d-pad can also be two ADC
inputs like Odroid-GO (`DPAD_MODE DPAD_ANALOG`). The joystick is in port 2 (port 1 can be chosen in NAV).

### NAV menu

MENU pauses the emulation and opens the menu over the darkened game picture.

![NAV main menu](docs/img/nav_main_en.png)

| Option | What it does |
|---|---|
| **Games** | file browser of `games/` with folders and pages (LEFT/RIGHT). Choose a file to get the actions below |
| **Disk directory** | lists files on the inserted disk; the chosen one starts with `LOAD"name",8,1` + `RUN` |
| **Restart (autostart)** | reset and start the inserted media again |
| **Eject / change media** | eject disk (drive 8), eject tape, remove cartridge (reset), eject all and reset, save startup state |
| **Save state** / **Load state** | 4 slots per game (`saves/<game>_<n>.fss`, about 70 KB each); SELECT deletes a slot |
| **Reset (BASIC)** | C64 reset to BASIC |
| **Settings** | see below |
| **Info** | version, free SRAM/PSRAM, ROMs found, inserted media, WiFi address, buttons |
| **Back to game** | close NAV (MENU does the same) |

<img src="docs/img/nav_games_en.png" width="49%"> <img src="docs/img/nav_action_en.png" width="49%">

Actions after choosing a game file:

* .d64 / .x64: *Run* (`LOAD"*",8,1` + RUN), *Disk directory – choose file*, *Only insert in drive* (for disk swaps in multi-disk games),
* .g64 / .t64: *Run* or *Only insert in drive*,
* .tap: *Run (LOAD + PLAY on tape)* or *Only insert the tape*,
* .prg: runs at once, .crt: inserts the cartridge and resets.

<img src="docs/img/nav_dir_en.png" width="49%"> <img src="docs/img/nav_eject_en.png" width="49%">
<img src="docs/img/nav_save_en.png" width="49%"> <img src="docs/img/nav_info_en.png" width="49%">

**Settings** (LEFT/RIGHT or A changes the value):

![NAV settings](docs/img/nav_settings_en.png)

| Setting | Values |
|---|---|
| Volume | 0..12 (12 = full SID level, 3 dB steps), default `AUDIO_VOLUME_DEFAULT` 9 |
| Mute | yes / no |
| Joystick in port | 1 / 2 |
| Accurate 1541 emulation | yes / no (needs the 1541 ROM, slower; needed for fast loaders and .g64) |
| SID chip | 6581 / 8580 / off |
| Color palette | Pepto / Colodore |
| LCD brightness | 1..10 |
| Speed | 100% / turbo (no frame limit) |
| Fast reset | yes / no (skip the RAM test after reset) |
| Language | Polski / English (NAV and the web page) |
| Save settings now | writes `frodo.cfg` and `esp32.cfg` (also saved when NAV closes) |

Inserting or ejecting media (disk, tape, cartridge) is not saved. **Eject / change media → Save startup state** writes the
media inserted now to `frodo.cfg`; after power-up they are inserted again (a cartridge also starts). Saving settings
keeps the media saved last. To start with nothing inserted, eject all and choose Save startup state. A `.prg` is never
restored (it is loaded into RAM, not a medium).

### On-screen keyboard (LCD)

Opened with the KBD button, or from the web page (*⌨ KEYBOARD* on PAD / JOY). Works only while a game runs (not in NAV).

![LCD keyboard](docs/img/lcd_keyboard_en.png)

* d-pad (or the web joystick) moves the yellow cursor, **A / FIRE** presses the key (green while pressed),
* SHIFT, C= and CTRL are latched (grey) and act together with the next key,
* special keys: HOM, DEL, RETURN, RUN/STOP (STP), RESTORE (RST), cursor keys (DWN, RGT; with SHIFT = up, left), F1–F7,
* **B** closes the keyboard (KBD again too). While the keyboard is shown the joystick does not reach the C64.

### Web page (WiFi)

Open `http://<device address>` or `http://c64.local`. Best on a phone held sideways. All controls go through
a WebSocket and act exactly like the physical buttons (also in NAV). When the connection drops, all keys are released.

![Web menu](docs/img/www_menu_en.png)

| Page | What it does |
|---|---|
| **JOY 1 / JOY 2** | touch joystick (8 directions) and FIRE for port 1 / port 2, plus **SPACE** (acts as B = back in NAV), **NAV** (opens the menu) and **⌨ KEYBOARD** (LCD keyboard on/off). On a PC: arrows, Space/Ctrl = FIRE |
| **PAD** | the device buttons: d-pad, A, B, SELECT, START, MENU, MUTE, ⌨ KEYBOARD. On a PC: arrows, Ctrl/Space = A, X = B, Tab = SELECT, Enter = START, Esc = MENU, M = MUTE |
| **KEYBOARD** | full C64 keyboard (SHIFT, C=, CTRL latched, RESTORE, F-keys, *⌨ LCD* toggles the LCD keyboard) |
| **GAMES** | list of `games/` with folders, ▶ run, delete, upload files from the browser, free space and storage (SD / flash) |
| **⚙ WIFI** | mode (own network or home router), SSID, password, save, restart |

The header of JOY 1, JOY 2 and PAD has shortcuts JOY1 / JOY2 / PAD / KEYBOARD, a *swap sides* button and *full screen*.

<img src="docs/img/www_joy2_en.png" width="49%"> <img src="docs/img/www_pad_en.png" width="49%">
<img src="docs/img/www_kbd_en.png" width="49%"> <img src="docs/img/www_games_en.png" width="49%">
<img src="docs/img/www_wifi_en.png" width="49%"> <img src="docs/img/www_menu_portrait_en.png" width="20%">

### WiFi

* `wifi.cfg` (in `data/` or on the SD card) or `board_config.h`: `ssid`, `password` (home router), `ap_ssid`, `ap_password` (own network).
* With a router set, the device tries for 15 s, then starts its own network **C64-Frodo** (`http://192.168.4.1`).
* Empty `ap_password` / `WIFI_AP_PASSWORD ""` = open network; otherwise 8–63 characters. Only 2.4 GHz networks.
* The address is printed in the log (`[wifi]`) and shown in NAV → Info. `WIFI_ENABLED 0` turns WiFi off.

### Serial console

`pio device monitor` (115200). Text typed in the monitor goes to the C64 keyboard buffer (letters, digits, Enter;
works in BASIC and programs that read keys through KERNAL) when `SERIAL_KEYBOARD 1`.
Every log group has its own switch in `board_config.h` (`LOG_SYS`, `LOG_FS`, `LOG_ROM`, `LOG_NAV`, `LOG_WIFI`, `LOG_STAT`,
`LOG_SCREEN` …); a commented-out switch removes that log code from the program. `[stat]` every `LOG_INTERVAL_MS` shows
frames/s, C64 speed %, LCD frames/s and free SRAM; `[ekran]` (`LOG_SCREEN`) prints the C64 text screen when it changes. Logs are also saved to `logs/device-monitor-*.log`.

## Hardware

| Function | GPIO |
|---|---|
| LCD MOSI / SCLK / MISO | 11 / 12 / 13 |
| LCD CS / DC / RST / backlight | 46 / 10 / 9 / 14 |
| I2S DOUT / BCLK / LRC (DAC, e.g. MAX98357A, PCM5102A) | 4 / 5 / 6 |
| buttons UP / DOWN / LEFT / RIGHT | 1 / 2 / 39 / 40 |
| buttons A / B / SELECT / START | 16 / 18 / 41 / 7 |
| buttons MENU / MUTE / KBD | 15 / 0 / 17 |
| SD card (SD_MMC) CLK / CMD / D0 (4-bit: D1 / D2 / D3) | 21 / 42 / 47 (8 / 3 / 48) |

Everything is set in `frodo/board_config.h`: LCD panel (`LCD_PANEL`, size, rotation, invert, BGR, SPI clock),
pins, keys for B/SELECT/START, WiFi, audio volume, language (`UI_LANGUAGE LANG_PL` / `LANG_EN`), storage, logs.

## How to build and flash

Requirements: [PlatformIO](https://platformio.org/) (VS Code or CLI). The first build downloads the pioarduino
platform 55.03.35 (Arduino-ESP32 3.3.5, ESP-IDF 5.5, GCC 14, C++20) and LovyanGFX.

1. **ROMs:** copy the C64 ROM files to `data/roms/` (see *Supported files*).
2. **Games (optional):** copy games to `data/games/` (folders allowed). You can also upload them later from the web page.
3. **WiFi (optional):** edit `data/wifi.cfg`:
   ```
   ssid = MyNetwork
   password = MyPassword
   ```
4. **Settings:** check pins and options in `frodo/board_config.h`.
5. Connect the board by USB and run:
   ```
   pio run                  # build
   pio run -t upload        # flash the program
   pio run -t uploadfs      # flash data/ (ROMs, games, wifi.cfg) to LittleFS
   pio device monitor       # serial log, 115200
   ```
   `uploadfs` overwrites the whole LittleFS partition, including save states and settings.

**SD card instead of flash:** set `STORAGE_SOURCE STORAGE_SD` in `board_config.h`, format the card FAT32 and copy the
contents of `data/` to it (`roms/`, `games/`, `wifi.cfg`). `saves/`, `frodo.cfg`, `esp32.cfg` are created by the program.
1-bit mode (`SD_MMC_1BIT 1`) needs CLK, CMD, D0; 4-bit mode also D1–D3. If the card cannot be mounted, the program
falls back to LittleFS in flash (log: `[fs] ...`).

Partitions (`partitions.csv`): application 3 MB, LittleFS about 13 MB.

## License

Frodo © Christian Bauer, GNU GPL v2. This port keeps the same license. C64 ROMs are not included.

---

<a id="polski"></a>

# Esp32s3_c64Frodo – emulator Commodore 64 dla ESP32-S3 (Frodo 4.5)

[English](#esp32s3_c64frodo--commodore-64-emulator-for-esp32-s3-frodo-45) | **Polski**

> Jak działa kod i lista zmian względem oryginalnego Frodo: [SOURCE.md](SOURCE.md)
>
> Katalogi: `frodo/` = kod emulatora dla ESP32 (kompilowany), `frodoPc/` = oryginalny kod Frodo PC (tylko wzorzec, nie jest kompilowany), `data/` = ROM-y, gry i `wifi.cfg` dla LittleFS.

## Opis ogólny

Esp32s3_c64Frodo to emulator Commodore 64 dla **ESP32-S3** (sprawdzany na ESP32-S3-DevKitC-1 **N16R8**: 16 MB flash, 8 MB PSRAM).
Bazuje na **Frodo 4.5** Christiana Bauera ([cebix/frodo4](https://github.com/cebix/frodo4), GNU GPL v2), w wersji
„Frodo Lite” (emulacja liniami rastra), która na jednym rdzeniu ESP32-S3 daje pełną prędkość C64 (50 klatek/s PAL).

Co daje:

* obraz C64 na LCD SPI (domyślnie ILI9341 320x240, każdy panel obsługiwany przez LovyanGFX), dźwięk SID przez I2S (zewnętrzny DAC),
* fizyczne przyciski (joystick + klawisze C64), **menu NAV** na LCD: gry, zapisy stanu, ustawienia,
* **stronę WWW przez WiFi** (telefon albo PC): dwa joysticki, pad, pełna klawiatura C64, menedżer gier z wgrywaniem plików, ustawienia WiFi,
* **klawiaturę C64 na ekranie LCD**,
* gry i ROM-y we flash (LittleFS) **albo** na karcie SD (SD_MMC),
* interfejs **po polsku albo po angielsku** (NAV i strona WWW).

## Obsługiwane pliki

| Typ | Co to jest | Co robi emulator |
|---|---|---|
| **.d64** | obraz dyskietki 1541 | wkłada do stacji 8; *Uruchom* = `LOAD"*",8,1` + `RUN` albo wybór pliku z katalogu dyskietki |
| **.x64** | obraz dyskietki 1541 z nagłówkiem | jak .d64 |
| **.g64** | obraz GCR (zabezpieczenia) | stacja 8; potrzebny ROM 1541, dokładna emulacja 1541 włącza się sama |
| **.t64** | archiwum taśmy (T64) | otwierane jako stacja 8 (Frodo czyta T64 jak dyskietkę), więc ładuje się przez `LOAD"*",8,1` |
| **.tap** | surowy zapis taśmy (C64-TAPE-RAW) | wkłada do magnetofonu; *Uruchom* = `LOAD` + PLAY (wolno, jak prawdziwa taśma) |
| **.prg** | plik programu | wczytany prosto do pamięci, potem `RUN` |
| **.crt** | cartridge | wkłada i resetuje C64. Obsługiwane typy: 0 zwykły 8K/16K, 4 Simons' BASIC, 5 Ocean, 7 Fun Play, 8 Super Games, 15 C64GS/System 3, 17 Dinamic, 18 Zaxxon, 19 Magic Desk, 21 Comal 80. **Nieobsługiwane:** EasyFlash, Action Replay, Final Cartridge i inne |
| **.fss** | zapis stanu Frodo | tworzy go NAV *Zapisz stan* (4 sloty na grę, katalog `saves/`) |

ROM-y (wymagane, trzeba je dodać samemu): `basic*` 8192 B, `kernal*` 8192 B, `char*` 4096 B, opcjonalnie `*1541*` 16384 B
(rozpoznawane po początku nazwy i rozmiarze, wielkość liter bez znaczenia). Bez ROM-u 1541 dyskietki działają przez szybką
emulację IEC; ROM 1541 jest potrzebny tylko dla .g64 i dokładnej emulacji 1541.

## Opis funkcjonalny

### Przyciski

| Przycisk (GPIO) | W grze | W NAV |
|---|---|---|
| GÓRA / DÓŁ / LEWO / PRAWO (1 / 2 / 39 / 40) | joystick | wybór / zmiana wartości, strona |
| A (16) | FIRE | OK |
| B (18) | klawisz C64 `BTN_B_KEY` (SPACE) | wstecz |
| SELECT (41) | klawisz C64 `BTN_SELECT_KEY` (F1) | usuń zapis stanu |
| START (7) | klawisz C64 `BTN_START_KEY` (RETURN) | OK |
| MENU (15) | otwiera NAV | powrót do gry |
| MUTE (0, przycisk BOOT) | dźwięk wł./wył. | dźwięk wł./wył. |
| KBD (17) | pokaż / ukryj klawiaturę na LCD | – |

Przycisk zwiera pin do GND (wewnętrzny pull-up). `-1` = brak przycisku. Krzyżak może też być na 2 wejściach ADC jak w
Odroid-GO (`DPAD_MODE DPAD_ANALOG`). Joystick jest w porcie 2 (port 1 do wybrania w NAV).

### Menu NAV

MENU zatrzymuje emulację i otwiera menu na przyciemnionym obrazie gry.

![Menu główne NAV](docs/img/nav_main_pl.png)

| Opcja | Co robi |
|---|---|
| **Gry** | przeglądarka katalogu `games/` z podkatalogami i stronami (LEWO/PRAWO). Wybór pliku daje akcje opisane niżej |
| **Katalog dyskietki** | lista plików na włożonej dyskietce; wybrany startuje przez `LOAD"nazwa",8,1` + `RUN` |
| **Uruchom ponownie (autostart)** | reset i ponowny start włożonego nośnika |
| **Wysuń / zmień nośnik** | wysuń dyskietkę (stacja 8), wysuń taśmę, wyjmij cartridge (reset), wysuń wszystko i reset, zapisz stan uruchomienia |
| **Zapisz stan** / **Wczytaj stan** | 4 sloty na grę (`saves/<gra>_<n>.fss`, ok. 70 KB); SELECT usuwa slot |
| **Reset (BASIC)** | reset C64 do BASIC-a |
| **Ustawienia** | opis niżej |
| **Info** | wersja, wolna SRAM/PSRAM, znalezione ROM-y, włożone nośniki, adres WiFi, przyciski |
| **Powrót do gry** | zamyka NAV (MENU robi to samo) |

<img src="docs/img/nav_games_pl.png" width="49%"> <img src="docs/img/nav_action_pl.png" width="49%">

Akcje po wyborze pliku gry:

* .d64 / .x64: *Uruchom* (`LOAD"*",8,1` + RUN), *Katalog dyskietki – wybierz plik*, *Tylko włóż do stacji* (zmiana dysku w grach wielodyskowych),
* .g64 / .t64: *Uruchom* albo *Tylko włóż do stacji*,
* .tap: *Uruchom (LOAD + PLAY na taśmie)* albo *Tylko włóż taśmę*,
* .prg: uruchamia od razu, .crt: wkłada cartridge i resetuje.

<img src="docs/img/nav_dir_pl.png" width="49%"> <img src="docs/img/nav_eject_pl.png" width="49%">
<img src="docs/img/nav_save_pl.png" width="49%"> <img src="docs/img/nav_info_pl.png" width="49%">

**Ustawienia** (LEWO/PRAWO albo A zmienia wartość):

![Ustawienia NAV](docs/img/nav_settings_pl.png)

| Ustawienie | Wartości |
|---|---|
| Głośność | 0..12 (12 = pełny poziom SID, krok 3 dB), domyślnie `AUDIO_VOLUME_DEFAULT` 9 |
| Wyciszenie (MUTE) | tak / nie |
| Joystick w porcie | 1 / 2 |
| Dokładna emulacja 1541 | tak / nie (wymaga ROM-u 1541, wolniejsza; potrzebna dla szybkich loaderów i .g64) |
| Układ SID | 6581 / 8580 / wyłączony |
| Paleta kolorów | Pepto / Colodore |
| Jasność LCD | 1..10 |
| Prędkość | 100% / turbo (bez limitu klatek) |
| Szybki reset | tak / nie (pomija test RAM po resecie) |
| Język / Language | Polski / English (NAV i strona WWW) |
| Zapisz ustawienia teraz | zapisuje `frodo.cfg` i `esp32.cfg` (zapis jest też przy zamknięciu NAV) |

Włożenie ani wysunięcie nośnika (dyskietka, taśma, cartridge) nie jest zapisywane. **Wysuń / zmień nośnik → Zapisz stan
uruchomienia** zapisuje włożone teraz nośniki do `frodo.cfg`; po włączeniu zasilania są wkładane ponownie (cartridge od razu
startuje). Zapis ustawień zostawia nośniki zapisane ostatnio. Żeby startować bez nośników: wysuń wszystko i wybierz Zapisz
stan uruchomienia. Plik `.prg` nigdy nie jest przywracany (jest wczytywany do RAM, to nie nośnik).

### Klawiatura na ekranie (LCD)

Otwiera ją przycisk KBD albo strona WWW (*⌨ KLAWIATURA* na stronach PAD / JOY). Działa tylko w trakcie gry (nie w NAV).

![Klawiatura LCD](docs/img/lcd_keyboard_pl.png)

* krzyżak (albo joystick ze strony) przesuwa żółty kursor, **A / FIRE** naciska klawisz (zielony, gdy wciśnięty),
* SHIFT, C= i CTRL są zatrzaskiwane (szare) i działają z następnym klawiszem,
* klawisze specjalne: HOM, DEL, RETURN, RUN/STOP (STP), RESTORE (RST), kursory (DWN, RGT; z SHIFT = góra, lewo), F1–F7,
* **B** zamyka klawiaturę (KBD też). Gdy klawiatura jest widoczna, joystick nie trafia do C64.

### Strona WWW (WiFi)

Otwórz `http://<adres urządzenia>` albo `http://c64.local`. Najwygodniej z telefonem trzymanym poziomo. Wszystkie przyciski
idą przez WebSocket i działają dokładnie jak fizyczne przyciski (także w NAV). Po zerwaniu połączenia wszystkie są puszczane.

![Menu strony WWW](docs/img/www_menu_pl.png)

| Strona | Co robi |
|---|---|
| **JOY 1 / JOY 2** | dotykowy joystick (8 kierunków) i FIRE dla portu 1 / 2, do tego **SPACJA** (w NAV działa jak B = wstecz), **NAV** (otwiera menu) i **⌨ KLAWIATURA** (klawiatura na LCD wł./wył.). Na PC: strzałki, Spacja/Ctrl = FIRE |
| **PAD** | przyciski urządzenia: krzyżak, A, B, SELECT, START, MENU, MUTE, ⌨ KLAWIATURA. Na PC: strzałki, Ctrl/Spacja = A, X = B, Tab = SELECT, Enter = START, Esc = MENU, M = MUTE |
| **KLAWIATURA** | pełna klawiatura C64 (SHIFT, C=, CTRL zatrzaskiwane, RESTORE, klawisze F, *⌨ LCD* włącza klawiaturę na LCD) |
| **GRY** | lista `games/` z folderami, ▶ uruchom, usuń, wgrywanie plików z przeglądarki, wolne miejsce i nośnik (SD / flash) |
| **⚙ WIFI** | tryb (własna sieć albo router domowy), nazwa sieci, hasło, zapisz, restart |

Na górze stron JOY 1, JOY 2 i PAD są skróty JOY1 / JOY2 / PAD / KLAWIATURA, przycisk *zamień strony* i *pełny ekran*.

<img src="docs/img/www_joy2_pl.png" width="49%"> <img src="docs/img/www_pad_pl.png" width="49%">
<img src="docs/img/www_kbd_pl.png" width="49%"> <img src="docs/img/www_games_pl.png" width="49%">
<img src="docs/img/www_wifi_pl.png" width="49%"> <img src="docs/img/www_menu_portrait_pl.png" width="20%">

### WiFi

* `wifi.cfg` (w `data/` albo na karcie SD) lub `board_config.h`: `ssid`, `password` (router domowy), `ap_ssid`, `ap_password` (własna sieć).
* Gdy router jest ustawiony, urządzenie próbuje 15 s, potem tworzy własną sieć **C64-Frodo** (`http://192.168.4.1`).
* Puste `ap_password` / `WIFI_AP_PASSWORD ""` = sieć otwarta; inaczej 8–63 znaki. Tylko sieci 2.4 GHz.
* Adres jest w logu (`[wifi]`) i w NAV → Info. `WIFI_ENABLED 0` wyłącza WiFi.

### Konsola (port szeregowy)

`pio device monitor` (115200). Tekst wpisany w monitorze trafia do bufora klawiatury C64 (litery, cyfry, Enter; działa
w BASIC-u i programach czytających klawisze przez KERNAL), gdy `SERIAL_KEYBOARD 1`.
Każda grupa logów ma swój przełącznik w `board_config.h` (`LOG_SYS`, `LOG_FS`, `LOG_ROM`, `LOG_NAV`, `LOG_WIFI`, `LOG_STAT`,
`LOG_SCREEN` …); zakomentowany przełącznik usuwa kod tych logów z programu. `[stat]` co `LOG_INTERVAL_MS` pokazuje klatki/s,
prędkość C64 w %, klatki LCD/s i wolną SRAM; `[ekran]` (`LOG_SCREEN`) wypisuje tekst z ekranu C64, gdy się zmieni. Logi zapisują się też do `logs/device-monitor-*.log`.

## Sprzęt

| Funkcja | GPIO |
|---|---|
| LCD MOSI / SCLK / MISO | 11 / 12 / 13 |
| LCD CS / DC / RST / podświetlenie | 46 / 10 / 9 / 14 |
| I2S DOUT / BCLK / LRC (DAC, np. MAX98357A, PCM5102A) | 4 / 5 / 6 |
| przyciski GÓRA / DÓŁ / LEWO / PRAWO | 1 / 2 / 39 / 40 |
| przyciski A / B / SELECT / START | 16 / 18 / 41 / 7 |
| przyciski MENU / MUTE / KBD | 15 / 0 / 17 |
| karta SD (SD_MMC) CLK / CMD / D0 (4-bit: D1 / D2 / D3) | 21 / 42 / 47 (8 / 3 / 48) |

Wszystko ustawia się w `frodo/board_config.h`: panel LCD (`LCD_PANEL`, rozmiar, obrót, inwersja, BGR, zegar SPI),
piny, klawisze dla B/SELECT/START, WiFi, głośność, język (`UI_LANGUAGE LANG_PL` / `LANG_EN`), nośnik plików, logi.

## Jak zbudować i wgrać

Potrzebny [PlatformIO](https://platformio.org/) (VS Code albo CLI). Pierwsza kompilacja pobiera platformę pioarduino
55.03.35 (Arduino-ESP32 3.3.5, ESP-IDF 5.5, GCC 14, C++20) i LovyanGFX.

1. **ROM-y:** skopiuj pliki ROM C64 do `data/roms/` (patrz *Obsługiwane pliki*).
2. **Gry (opcjonalnie):** skopiuj gry do `data/games/` (mogą być podkatalogi). Można je też wgrać później ze strony WWW.
3. **WiFi (opcjonalnie):** popraw `data/wifi.cfg`:
   ```
   ssid = MojaSiec
   password = MojeHaslo
   ```
4. **Ustawienia:** sprawdź piny i opcje w `frodo/board_config.h`.
5. Podłącz płytkę przez USB i uruchom:
   ```
   pio run                  # kompilacja
   pio run -t upload        # wgranie programu
   pio run -t uploadfs      # wgranie data/ (ROM-y, gry, wifi.cfg) do LittleFS
   pio device monitor       # logi, 115200
   ```
   `uploadfs` nadpisuje całą partycję LittleFS, razem z zapisami stanu i ustawieniami.

**Karta SD zamiast flash:** ustaw `STORAGE_SOURCE STORAGE_SD` w `board_config.h`, sformatuj kartę w FAT32 i skopiuj na nią
zawartość `data/` (`roms/`, `games/`, `wifi.cfg`). `saves/`, `frodo.cfg`, `esp32.cfg` program utworzy sam.
Tryb 1-bitowy (`SD_MMC_1BIT 1`) potrzebuje CLK, CMD, D0; 4-bitowy także D1–D3. Gdy karty nie da się zamontować, program
używa LittleFS z flash (w logu: `[fs] ...`).

Partycje (`partitions.csv`): program 3 MB, LittleFS ok. 13 MB.

## Licencja

Frodo © Christian Bauer, GNU GPL v2. Ten port ma tę samą licencję. ROM-y C64 nie są dołączone.
