# Esp32s3_c64Frodo – how the program works

**English** | [Polski](#polski)

> User documentation (features, supported files, how to flash): [README.md](README.md)

## Project layout

| Path | Contents |
|---|---|
| `frodoPc/` | original Frodo source (reference only, **not compiled**); commit in `frodoPc/ORIGIN.txt`. Compare with `diff -ru frodoPc/src frodo` |
| `frodo/` | Frodo adapted to ESP32 = PlatformIO `src_dir` |
| `data/` | LittleFS image: `roms/`, `games/`, `wifi.cfg` |
| `docs/img/` | screenshots used in README |
| `tools/fs_tool.py` | PlatformIO extra script (finds `mklittlefs` for `buildfs` / `uploadfs`) |
| `platformio.ini`, `partitions.csv` | pioarduino 55.03.35 (Arduino 3.3.5, ESP-IDF 5.5, GCC 14, `-std=gnu++20`), app 3 MB + LittleFS ~13 MB |

Rule used everywhere: Frodo files stay as close to the original as possible. Changes are inside `#ifdef FRODO_ESP32`
blocks, ESP32 hardware code lives in separate `*_ESP32.*` files.

## Architecture

```
            core 1                                   core 0
 ┌──────────────────────────────┐    ┌───────────────────────────────────────┐
 │ task "frodo" (emu_task)      │    │ task "lcd"       frame -> RGB565 -> DMA│
 │  C64::Run(): CPU, VIC, CIA,  │    │ task "sid_audio" SID buffer -> I2S     │
 │  SID, 1541, every raster line│    │ task "frodo_log" [stat], screen text,  │
 │  vblank -> Display::Update,  │    │                  serial keyboard       │
 │  PollKeyboard (buttons,      │    │ esp_http_server  page, API, WebSocket  │
 │  NAV, web requests)          │    │ WiFi stack                             │
 └──────────────────────────────┘    └───────────────────────────────────────┘
```

* `setup()` (`main_ESP32.cpp`): serial console, storage (`ESP32_StorageBegin`), ROM search in `roms/`,
  NAV settings, WiFi, LCD, then the emulator task on `EMU_CORE` (1) and the log task on core 0.
* Frodo "Lite" is used (line-based emulation, `*_SC.cpp` cycle-exact version removed). It runs at 100 % C64 speed
  with spare time; the speed limit is Frodo's own (`LimitSpeed`, turbo in NAV turns it off).

### Memory

* C64 RAM, ROMs, color RAM and the VIC frame buffer (384x272, 8-bit color index) are allocated in internal SRAM
  (`ESP32_AllocFast`), because they are touched every cycle.
* `heap_caps_malloc_extmem_enable(4096)`: every other block of 4 KB or more goes to PSRAM (1541 GCR tracks ~270 KB,
  snapshots, the second display buffer, temporary files). About 70 KB of SRAM stays free for WiFi.
* `VIC.cpp`: the 512 KB `TextColorTable` does not fit in SRAM; it is replaced by a 2 KB mask table with identical results.

### Display pipeline

1. VIC draws each raster line into the SRAM frame buffer (`Display::BitmapBase`).
2. At vblank `Display::Update()` (`Display_ESP32.cpp`) checks `ESP32_LCDIdle()`. With `LCD_DOUBLE_BUFFER 1` it swaps
   the VIC buffer with the second buffer in PSRAM (pointer swap, no copy) and wakes the LCD task. If the LCD is still
   busy, the frame is skipped (emulation never waits for the LCD).
3. LCD task (`lcd_ESP32.cpp`, LovyanGFX): takes the finished frame, cuts the 320x240 viewport (x=32, y=16 of 384x272;
   `LCD_SRC_SHIFT_X/Y`, a bigger panel shows it centred), converts 8 lines at a time to RGB565 through the palette and sends
   them by DMA (two 5 KB SRAM line buffers alternate). The NAV menu or the on-screen keyboard is composited per line.
4. At 40 MHz SPI the LCD shows about 30 frames/s, at 80 MHz about 50; the emulator stays at 50 frames/s.

Double buffering removes tearing (seen as horizontal stripes in Giana Sisters) because the LCD never reads a buffer
that VIC is drawing into.

The on-screen keyboard overlay (`vkbd_ESP32.cpp`) has its own double buffer (2 x ~27 KB in PSRAM). The emulator task draws
a changed keyboard into the back buffer and then makes it the shown one; the LCD task marks the buffer it is sending
(`ESP32_VKbdOverlay` ... `ESP32_VKbdOverlayDone`), and the emulator never draws into that one (it waits a frame). Before,
one buffer was redrawn while the LCD was sending it, which showed artifacts when keys were moved or pressed (web PAD, buttons).

### Sound

`SID.cpp` computes samples (filters in `float`, the ESP32-S3 FPU is single precision) at `ESP32_SAMPLE_FREQ` 22050 Hz.
`audio_ESP32.cpp` runs a task that calls Frodo's `buffer_proc()` (as the SDL audio thread did) and writes to I2S.
Volume 0..12 in 3 dB steps, mute.

### Input

* `input_ESP32.cpp` reads GPIO buttons (or ADC d-pad) into bit flags `IN_UP 1, IN_DOWN 2, IN_LEFT 4, IN_RIGHT 8, IN_A 16,
  IN_B 32, IN_SELECT 64, IN_START 128, IN_MENU 256, IN_MUTE 512, IN_KBD 1024`.
* `ESP32_InputRead()` = physical buttons | virtual buttons from the web PAD page. The web JOY pages set a separate
  joystick per port; SPACE on a JOY page is mapped to the C64 space key (and to B in NAV).
* `C64_ESP32.i` replaces Frodo's SDL joystick code; `ESP32_PollJoystick(port)` returns the joystick for port 1/2.
* `PollKeyboard` (called from Frodo's vblank, core 1) handles: B/SELECT/START → C64 keys from `board_config.h`,
  MENU → NAV, MUTE, KBD → on-screen keyboard, web keyboard key mask, start requests from the web page.
* `vkbd_ESP32.cpp`: on-screen keyboard (layout, cursor, latched SHIFT/C=/CTRL, RESTORE = NMI) and the web keyboard mask
  (with a 1.5 s safety timeout). While visible, the joystick is not passed to the C64.
  Every key press from the web page goes into a queue (with the SHIFT/C=/CTRL held at that moment) and is played to the
  C64 one at a time: 3 frames pressed, 2 frames released, counted in C64 cycles (`C64::CycleCounter()`), not in calls:
  with the speed limit on, Frodo polls the keyboard 4 times per frame (`C64.cpp`, raster 1/4, 2/4, 3/4 and vblank), so
  "3 calls" was only ~15 ms, shorter than the KERNAL scan period (1/60 s), and taps were lost at random. The KERNAL also
  takes only one of several keys pressed together, so fast typing or a WiFi burst ("1 2 3" in one packet) lost keys.
  SPACE from the Joy pages is held the same way (3 frames in C64 cycles, `input_ESP32.cpp`). A key still held after its turn stays pressed
  (auto repeat, games) until released or until the next queued key starts.
* Serial keyboard (`SERIAL_KEYBOARD`): text from `Serial`/`Serial0` is converted to PETSCII and put in the KERNAL
  keyboard buffer (`$0277`, counter `$C6`), at most 10 characters at a time.

### NAV menu (`nav_ESP32.cpp`)

Runs in the emulator task while emulation and sound are paused. Draws with the C64 character ROM over the darkened
game frame. Generic list widget (title, items, values, help line, pages). Game handling:
`use_disk` (d64/x64/g64/t64 → drive 8, Frodo `DrivePath[0]`; g64 forces 1541 processor emulation),
`use_tape` (.tap → `TapePath`, LOAD + PLAY), `use_prg` (`LoadProgram` + RUN), `use_cartridge` (`CartridgePath` + reset).
Autostart uses Frodo's ROM patch; for a file chosen from the disk directory `C64.cpp` types `LOAD"name",8,1`.
Snapshots use Frodo's `SaveSnapshot` / `LoadSnapshot`. Settings go to `frodo.cfg` (Frodo prefs) and `esp32.cfg`
(`volume`, `mute`, `brightness`, `emul1541`, `lang`).
Media in `frodo.cfg` (`DrivePath8..11`, `TapePath`, `Cartridge`) are the "startup state" (`startup_media` in
`nav_ESP32.cpp`): read at boot in `ESP32_NavLoadSettings()`, changed only by Eject / change media → Save startup state.
`save_settings()` writes the current prefs with these media instead of the inserted ones (and `LoadProgram` empty), so
inserting / ejecting is never saved by the way (before, any settings save also stored the inserted cartridge).

### WiFi and web server (`wifi_ESP32.cpp`)

* STA with `wifi.cfg` / `board_config.h` for 15 s, otherwise AP (`C64-Frodo`, open when the password is empty). mDNS `c64.local`.
* `esp_http_server` (ESP-IDF). The page `webpage_ESP32.h` is one PROGMEM HTML/JS file, sent in chunks; the server
  replaces `%LANG%` and `%LANGJSON%` with the strings from `webpage_lang_ESP32.h`.
* HTTP API:

| URI | Method | Purpose |
|---|---|---|
| `/`, `/joy1`, `/pad` … | GET | page |
| `/api/files?dir=` | GET | JSON list of `games/`, free space, `src` (SD / flash) |
| `/api/upload` | POST | upload a game file |
| `/api/run` | POST | start a game (queued, executed in vblank by `ESP32_NavPoll`) |
| `/api/delete` | POST | delete a file or empty folder |
| `/api/wifi` | GET / POST | read / write `wifi.cfg` |
| `/api/restart` | POST | restart the device |
| `/ws` | WebSocket | live controls |

* WebSocket text frames:

| Frame | Meaning |
|---|---|
| `B:<n>` | PAD page: button mask `IN_*` (masked `& 0x7ff`) |
| `1:<n>`, `2:<n>` | JOY 1 / JOY 2: joystick bits (1 up, 2 down, 4 left, 8 right, 16 fire, 32 space) |
| `K:<hex>` | KEYBOARD page: 64-bit mask of C64 keys (bit = row*8 + column of the C64 matrix) |
| `R` | RESTORE (NMI) |
| `V` | toggle the on-screen keyboard |
| `t <text>` | type text (like the serial console) |

  When the socket closes, all web buttons and keys are released.

### Languages (`lang_ESP32.h/.cpp`)

All NAV and log strings are one X-macro table `X(ID, "polski", "english")`; `T(ID)` returns the current language.
Default `UI_LANGUAGE` in `board_config.h`, changed in NAV and saved as `lang = pl/en` in `esp32.cfg`.

### Storage (`storage_ESP32.cpp`)

`STORAGE_SOURCE` selects LittleFS (`/littlefs`) or SD card (`/sd`, SD_MMC 1- or 4-bit). All paths are built from
`FS_MOUNT_POINT`. If the SD card cannot be mounted, LittleFS is mounted at the same mount point, so the rest of the
code does not change.

### Logs

See [Console logs](#console-logs) below.

## Files in `frodo/`

| File | Role |
|---|---|
| `board_config.h` | **all pins and options** (LCD, buttons, I2S, WiFi, SD, language, logs) |
| `sysconfig.h` | replaces the autoconf header |
| `esp32_platform.h` | interface between Frodo and the ESP32 code |
| `main_ESP32.cpp` | `setup()`, ROM search, emulator and log tasks, serial keyboard, statistics |
| `Display_ESP32.cpp` | Frodo `Display` for ESP32: frame buffers, RGB565 palette, buffer swap |
| `lcd_ESP32.cpp` | LovyanGFX LCD task, viewport, DMA, overlay compositing |
| `audio_ESP32.cpp` | SID → I2S task |
| `C64_ESP32.i` | joysticks (included by `C64.cpp`) |
| `input_ESP32.cpp` | buttons, virtual / web input, C64 keys, MENU, MUTE, KBD |
| `vkbd_ESP32.cpp` | on-screen C64 keyboard and web keyboard keys |
| `nav_ESP32.cpp` | NAV menu |
| `wifi_ESP32.cpp` | WiFi, HTTP server, API, WebSocket |
| `webpage_ESP32.h`, `webpage_lang_ESP32.h` | web page and its PL/EN strings (PROGMEM) |
| `lang_ESP32.h`, `lang_ESP32.cpp` | NAV and log strings PL/EN |
| `storage_ESP32.cpp` | LittleFS / SD card |
| `log_ESP32.h` | log macros, one switch per group |
| all other files | Frodo 4.5 emulation core (CPU, VIC, SID, CIA, 1541, IEC, tape, cartridges, REU) |

## Console logs

### How a log line is made

1. **Output:** `console_init()` in `main_ESP32.cpp` redirects `stdout` and `stderr` to a function that writes every
   byte to both serial ports: native USB (`Serial`, HWCDC) and UART0 (`Serial0`). So `printf()` from our code and
   `fprintf(stderr, ...)` from the Frodo core go to the same console. `pio device monitor` (115200, `log2file` filter)
   also saves them to `logs/device-monitor-*.log`.
2. **Macros:** our code never calls `printf()` for a log directly. `log_ESP32.h` has one macro per group, e.g.
   ```cpp
   LOGF_NAV("cartridge: %s\n", path.c_str());   // -> "[nav] cartridge: /littlefs/games/x.crt"
   LOGE("fs", "BLAD: nie mozna zamontowac LittleFS\n");   // error, -> "[fs] BLAD: ..."
   ```
   When the group switch exists, the macro expands to `printf("[" LOG_NAV "] " fmt, ...)`; the tag text is glued in at
   compile time. When it does not exist, the macro is an empty statement `do { } while (0)`: no format string, no call,
   and the arguments are not evaluated.
3. **Bigger blocks** that only serve a log are also inside `#ifdef`: frame timing in `ESP32_FrameDone()` and the
   `[stat]` timer (`LOG_STAT`), the screen reader `print_screen()` (`LOG_SCREEN`), the list of files in `roms/`
   (`LOG_ROM`), the WiFi network scan after a failed connection (`LOG_WIFI`), the start banner (`LOG_SYS`).
4. **Periodic logs** run in the `frodo_log` task on core 0 (every 50 ms it checks the timers), so printing never slows
   down the emulator on core 1: `[stat]` every `LOG_INTERVAL_MS`, `[ekran]` checked every 1 s.

### Groups

| Switch in `board_config.h` | Tag | Where | What |
|---|---|---|---|
| `LOG_SYS` | `[sys]` | `main_ESP32.cpp` | banner with version, CPU, SRAM/PSRAM, emulator core |
| `LOG_FS` | `[fs]` | `storage_ESP32.cpp` | LittleFS / SD card mounted, size |
| `LOG_ROM` | `[rom]` | `main_ESP32.cpp` | files in `roms/`, chosen ROMs |
| `LOG_PREFS` | `[prefs]` | `main_ESP32.cpp` | `frodo.cfg` loaded |
| `LOG_DISPLAY` | `[display]` | `Display_ESP32.cpp` | VIC buffer, double buffer |
| `LOG_LCD` | `[lcd]` | `lcd_ESP32.cpp` | panel, resolution, SPI clock |
| `LOG_AUDIO` | `[audio]` | `audio_ESP32.cpp` | I2S, mute on/off |
| `LOG_INPUT` | `[input]` | `input_ESP32.cpp` | button pins |
| `LOG_KBD` | `[klaw]` | `vkbd_ESP32.cpp` | LCD keyboard on/off |
| `LOG_NAV` | `[nav]` | `nav_ESP32.cpp` | NAV open/closed, games started, save states, settings, language |
| `LOG_WIFI` | `[wifi]` | `wifi_ESP32.cpp` | network, address, uploads/deletes, web joystick connected |
| `LOG_FRODO` | `[frodo]` | `Display_ESP32.cpp`, `main_ESP32.cpp` | Frodo notifications (cartridge inserted, C64 crashed …) |
| `LOG_1541` | `[1541]` | `Display_ESP32.cpp` | drive LED on/off |
| `LOG_STAT` | `[stat]` | `main_ESP32.cpp` | frames/s, % C64 speed, LCD frames/s, longest gap, free SRAM |
| `LOG_SCREEN` | `[ekran]` | `main_ESP32.cpp` | C64 text screen ($0400) when it changes |
| `LOG_ERRORS` | tag of the group | all | lines with BLAD / UWAGA (errors, warnings) |

### How to turn logs off

In `frodo/board_config.h`, section *logi na port szeregowy*:

```cpp
#define LOG_NAV      "nav"      // on: lines "[nav] ..."
//#define LOG_1541   "1541"     // off: no code for this group in the program
#define LOG_STAT     "stat"
#define LOG_INTERVAL_MS  3000   //   how often [stat] (ms)
//#define LOG_SCREEN "ekran"    // off
#define LOG_SCREEN_TEXT  1      //   1 = only when BASIC waits for input, 2 = always
#define LOG_ERRORS       1      // errors stay visible even when their group is off
```

* Comment out a line (`//#define ...`) to remove that group; rebuild (`pio run -t upload`).
* Change the string to change the tag, e.g. `#define LOG_NAV "menu"` prints `[menu] ...`.
* To get a silent console, comment out all `LOG_*` switches including `LOG_ERRORS`. The only lines left are
  Frodo core warnings (`WARNING: ...`, e.g. a bad settings line), which are rare and have no switch.
* `SERIAL_KEYBOARD` is not a log: it controls whether text typed in the console goes to the C64 keyboard.

### Adding a new log

Use an existing macro (`LOGF_WIFI(...)`, `LOGE("wifi", ...)`) and include `log_ESP32.h`. For a new group, add
`#define LOG_XYZ "xyz"` to `board_config.h` and a `LOGF_XYZ` block to `log_ESP32.h` (copy of an existing one).
Do not call `printf()` directly for logs, or the line cannot be switched off.

## Changes compared with the original Frodo (PC)

| File | Change |
|---|---|
| `C64.h`, `C64.cpp` | no SDL; ROMs only from files (no built-in ROMs), copy of the loaded ROMs kept for the IEC / fast-reset patches; RAM, ROMs, color RAM in SRAM; no rewind buffer (about 100 MB); joysticks from `C64_ESP32.i`; `ESP32_FrameDone()` after each frame (statistics); autostart can type `LOAD"name",8,1` |
| `VIC.cpp` | `TextColorTable` (512 KB) replaced by a 2 KB mask table, identical output (checked for all combinations) |
| `SID.cpp` | filters in `float` instead of `double`; I2S output instead of SDL audio; 22050 Hz |
| `Prefs.cpp` | settings parsed by hand instead of `std::regex` (regex recursion overflowed the task stack); no SDL controller mapping |
| `Display.h` | no SDL; RGB565 palette; second buffer pointer `lcd_pixels` |
| `Display.cpp`, `main.cpp` | not compiled on ESP32 (replaced by `Display_ESP32.cpp`, `main_ESP32.cpp`) |
| `sysdeps.h`, `1541fs.cpp`, `1541t64.cpp` | ESP-IDF has no `tmpfile()`: `FRODO_TMPFILE(size)` uses `fmemopen()` in RAM. Without this, .t64 and directory listings gave `?FILE NOT FOUND` |
| `CPU_emulline.h` | indexed stores (`STA abs,X`, `abs,Y`, `(ind),Y`) do the 6510 dummy read when it hits a CIA interrupt register (`$DC0D` / `$DD0D`), which acknowledges the CIA interrupt like on a real C64. Needed e.g. by Montezuma's Revenge (black screen without it). The original Frodo Lite has the same gap (the cycle-exact Frodo SC does the dummy read); its `CIAIRQHack` option does not help, because it clears the flag but not the IRQ line |
| removed | cycle-exact version (`*_SC.cpp`, `CPU_emulcycle.h`), SAM monitor, GTK UI (`Prefs_gtk.h`, `Frodo.ui`), Catweasel SID, built-in ROMs (`*_ROM.h`), `Makefile.am` |
| added | the `*_ESP32.*` files, `board_config.h`, `sysconfig.h`, `esp32_platform.h` (see the table above) |

Not changed: CPU (except the dummy read above), CIA, VIA, IEC, 1541 disk/GCR/T64 code (except `tmpfile`), tape, cartridges, REU.
The Frodo settings editor (SDL/GTK) is replaced by NAV.

## Host test harness

NAV, input and loading were also tested on Linux with a small harness that compiles the Frodo core plus
`nav_ESP32.cpp`, `input_ESP32.cpp`, `vkbd_ESP32.cpp` and `lang_ESP32.cpp` with stubs for the hardware and dumps the LCD
picture to PNG. The NAV and LCD keyboard screenshots in `docs/img/` come from it. The web screenshots are the real page
rendered in Chrome (844x390, phone in landscape) with sample data.

---

<a id="polski"></a>

# Esp32s3_c64Frodo – jak działa program

[English](#esp32s3_c64frodo--how-the-program-works) | **Polski**

> Dokumentacja użytkownika (funkcje, obsługiwane pliki, wgrywanie): [README.md](README.md)

## Katalogi

| Ścieżka | Zawartość |
|---|---|
| `frodoPc/` | oryginalny kod Frodo (tylko wzorzec, **nie jest kompilowany**); commit w `frodoPc/ORIGIN.txt`. Porównanie: `diff -ru frodoPc/src frodo` |
| `frodo/` | Frodo dostosowane do ESP32 = `src_dir` PlatformIO |
| `data/` | obraz LittleFS: `roms/`, `games/`, `wifi.cfg` |
| `docs/img/` | zrzuty ekranu do README |
| `tools/fs_tool.py` | skrypt PlatformIO (znajduje `mklittlefs` dla `buildfs` / `uploadfs`) |
| `platformio.ini`, `partitions.csv` | pioarduino 55.03.35 (Arduino 3.3.5, ESP-IDF 5.5, GCC 14, `-std=gnu++20`), program 3 MB + LittleFS ~13 MB |

Zasada: pliki Frodo zostają jak najbliżej oryginału. Zmiany są w blokach `#ifdef FRODO_ESP32`, a kod sprzętu ESP32
jest w osobnych plikach `*_ESP32.*`.

## Architektura

```
            rdzeń 1                                  rdzeń 0
 ┌──────────────────────────────┐    ┌───────────────────────────────────────┐
 │ zadanie "frodo" (emu_task)   │    │ "lcd"        klatka -> RGB565 -> DMA   │
 │  C64::Run(): CPU, VIC, CIA,  │    │ "sid_audio"  bufor SID -> I2S          │
 │  SID, 1541, co linię rastra  │    │ "frodo_log"  [stat], tekst z ekranu,   │
 │  vblank -> Display::Update,  │    │              klawiatura z konsoli      │
 │  PollKeyboard (przyciski,    │    │ esp_http_server  strona, API, WebSocket│
 │  NAV, żądania ze strony)     │    │ stos WiFi                              │
 └──────────────────────────────┘    └───────────────────────────────────────┘
```

* `setup()` (`main_ESP32.cpp`): konsola, nośnik plików (`ESP32_StorageBegin`), szukanie ROM-ów w `roms/`, ustawienia NAV,
  WiFi, LCD, potem zadanie emulatora na `EMU_CORE` (1) i zadanie logów na rdzeniu 0.
* Używana jest wersja Frodo „Lite” (emulacja liniami rastra; cyklowa wersja `*_SC.cpp` usunięta). Daje 100 % prędkości
  C64 z zapasem; ograniczenie prędkości to mechanizm Frodo (`LimitSpeed`, turbo w NAV je wyłącza).

### Pamięć

* RAM C64, ROM-y, pamięć kolorów i bufor klatki VIC (384x272, 8-bitowy indeks koloru) są w wewnętrznej SRAM
  (`ESP32_AllocFast`), bo są używane w każdym cyklu.
* `heap_caps_malloc_extmem_enable(4096)`: każdy inny blok od 4 KB w górę trafia do PSRAM (ścieżki GCR 1541 ~270 KB,
  zapisy stanu, drugi bufor obrazu, pliki tymczasowe). Dla WiFi zostaje ok. 70 KB SRAM.
* `VIC.cpp`: tablica `TextColorTable` (512 KB) nie mieści się w SRAM; zastąpiona tablicą masek 2 KB z identycznym wynikiem.

### Obraz

1. VIC rysuje każdą linię rastra do bufora klatki w SRAM (`Display::BitmapBase`).
2. W vblank `Display::Update()` (`Display_ESP32.cpp`) sprawdza `ESP32_LCDIdle()`. Przy `LCD_DOUBLE_BUFFER 1` zamienia
   bufor VIC z drugim buforem w PSRAM (zamiana wskaźników, bez kopiowania) i budzi zadanie LCD. Gdy LCD jest zajęty,
   klatka jest pomijana (emulacja nigdy nie czeka na LCD).
3. Zadanie LCD (`lcd_ESP32.cpp`, LovyanGFX) bierze gotową klatkę, wycina okno 320x240 (x=32, y=16 z 384x272;
   `LCD_SRC_SHIFT_X/Y`, większy panel pokazuje ją wyśrodkowaną), zamienia po 8 linii na RGB565 przez paletę i wysyła je
   DMA (dwa bufory linii po 5 KB SRAM na zmianę). Menu NAV albo klawiatura ekranowa są nakładane linia po linii.
4. Przy SPI 40 MHz LCD pokazuje ok. 30 klatek/s, przy 80 MHz ok. 50; emulator ma stale 50 klatek/s.

Podwójny bufor usuwa rozrywanie obrazu (poziome pasy w Giana Sisters), bo LCD nigdy nie czyta bufora, do którego rysuje VIC.

Nakładka klawiatury ekranowej (`vkbd_ESP32.cpp`) ma własny podwójny bufor (2 x ok. 27 KB w PSRAM). Zadanie emulatora rysuje
zmienioną klawiaturę do bufora zapasowego i dopiero wtedy robi z niego bufor pokazywany; zadanie LCD oznacza bufor, który
wysyła (`ESP32_VKbdOverlay` ... `ESP32_VKbdOverlayDone`), a emulator nigdy do niego nie rysuje (czeka klatkę). Wcześniej
jeden bufor był przerysowywany w trakcie wysyłania na LCD, co dawało artefakty przy przesuwaniu i wciskaniu klawiszy (PAD WWW, przyciski).

### Dźwięk

`SID.cpp` liczy próbki (filtry na `float`, FPU ESP32-S3 liczy tylko pojedynczą precyzję) z `ESP32_SAMPLE_FREQ` 22050 Hz.
`audio_ESP32.cpp` ma zadanie, które woła `buffer_proc()` z Frodo (jak wątek audio SDL) i zapisuje do I2S.
Głośność 0..12 co 3 dB, wyciszenie.

### Sterowanie

* `input_ESP32.cpp` czyta przyciski GPIO (albo krzyżak ADC) do bitów `IN_UP 1, IN_DOWN 2, IN_LEFT 4, IN_RIGHT 8, IN_A 16,
  IN_B 32, IN_SELECT 64, IN_START 128, IN_MENU 256, IN_MUTE 512, IN_KBD 1024`.
* `ESP32_InputRead()` = przyciski fizyczne | przyciski wirtualne ze strony PAD. Strony JOY ustawiają osobny joystick
  dla każdego portu; SPACJA ze strony JOY to klawisz spacji C64 (i B w NAV).
* `C64_ESP32.i` zastępuje kod joysticków SDL z Frodo; `ESP32_PollJoystick(port)` zwraca joystick dla portu 1/2.
* `PollKeyboard` (wołane z vblank Frodo, rdzeń 1) obsługuje: B/SELECT/START → klawisze C64 z `board_config.h`,
  MENU → NAV, MUTE, KBD → klawiatura ekranowa, maska klawiszy ze strony KLAWIATURA, uruchamianie gier ze strony.
* `vkbd_ESP32.cpp`: klawiatura ekranowa (układ, kursor, zatrzaskiwane SHIFT/C=/CTRL, RESTORE = NMI) i maska klawiszy
  ze strony (z zabezpieczeniem 1,5 s). Gdy klawiatura jest widoczna, joystick nie trafia do C64.
  Każde wciśnięcie klawisza ze strony trafia do kolejki (razem z SHIFT/C=/CTRL wciśniętymi w tej chwili) i jest podawane
  do C64 po jednym: 3 klatki wciśnięty, 2 klatki puszczony, liczone w cyklach C64 (`C64::CycleCounter()`), a nie
  w wywołaniach: przy limicie prędkości Frodo odpytuje klawiaturę 4 razy na klatkę (`C64.cpp`, raster 1/4, 2/4, 3/4
  i vblank), więc „3 wywołania” to było tylko ok. 15 ms, mniej niż okres skanowania KERNAL-a (1/60 s), i stuknięcia
  ginęły losowo. KERNAL bierze też tylko jeden z kilku klawiszy wciśniętych naraz, więc szybkie pisanie albo paczka
  z WiFi („1 2 3” w jednym pakiecie) gubiły klawisze. SPACJA ze stron Joy jest trzymana tak samo (3 klatki w cyklach C64,
  `input_ESP32.cpp`). Klawisz trzymany dłużej
  zostaje wciśnięty (auto-repeat, gry), aż zostanie puszczony albo zacznie się następny klawisz z kolejki.
* Klawiatura z konsoli (`SERIAL_KEYBOARD`): tekst z `Serial`/`Serial0` zamieniany na PETSCII i wpisywany do bufora
  klawiatury KERNAL (`$0277`, licznik `$C6`), maks. 10 znaków naraz.

### Menu NAV (`nav_ESP32.cpp`)

Działa w zadaniu emulatora przy zatrzymanej emulacji i dźwięku. Rysuje czcionką z char ROM C64 na przyciemnionej klatce
gry. Ogólna lista (tytuł, pozycje, wartości, linia pomocy, strony). Obsługa gier:
`use_disk` (d64/x64/g64/t64 → stacja 8, `DrivePath[0]` z Frodo; g64 wymusza emulację procesora 1541),
`use_tape` (.tap → `TapePath`, LOAD + PLAY), `use_prg` (`LoadProgram` + RUN), `use_cartridge` (`CartridgePath` + reset).
Autostart używa łatki ROM z Frodo; dla pliku wybranego z katalogu dyskietki `C64.cpp` wpisuje `LOAD"nazwa",8,1`.
Zapisy stanu przez `SaveSnapshot` / `LoadSnapshot` z Frodo. Ustawienia trafiają do `frodo.cfg` (ustawienia Frodo) i
`esp32.cfg` (`volume`, `mute`, `brightness`, `emul1541`, `lang`).
Nośniki w `frodo.cfg` (`DrivePath8..11`, `TapePath`, `Cartridge`) to „stan uruchomienia” (`startup_media`
w `nav_ESP32.cpp`): wczytywany przy starcie w `ESP32_NavLoadSettings()`, zmieniany tylko przez Wysuń / zmień nośnik →
Zapisz stan uruchomienia. `save_settings()` zapisuje bieżące ustawienia z tymi nośnikami zamiast włożonych (i pustym
`LoadProgram`), więc włożenie / wysunięcie nigdy nie zapisuje się przy okazji (wcześniej każdy zapis ustawień zapisywał
też włożony cartridge).

### WiFi i serwer WWW (`wifi_ESP32.cpp`)

* Tryb STA z `wifi.cfg` / `board_config.h` przez 15 s, inaczej AP (`C64-Frodo`, otwarta sieć przy pustym haśle). mDNS `c64.local`.
* `esp_http_server` (ESP-IDF). Strona `webpage_ESP32.h` to jeden plik HTML/JS w PROGMEM, wysyłany kawałkami; serwer
  wstawia za `%LANG%` i `%LANGJSON%` napisy z `webpage_lang_ESP32.h`.
* API HTTP:

| URI | Metoda | Do czego |
|---|---|---|
| `/`, `/joy1`, `/pad` … | GET | strona |
| `/api/files?dir=` | GET | lista JSON z `games/`, wolne miejsce, `src` (SD / flash) |
| `/api/upload` | POST | wgranie pliku gry |
| `/api/run` | POST | start gry (w kolejce, wykonuje `ESP32_NavPoll` w vblank) |
| `/api/delete` | POST | usunięcie pliku albo pustego folderu |
| `/api/wifi` | GET / POST | odczyt / zapis `wifi.cfg` |
| `/api/restart` | POST | restart urządzenia |
| `/ws` | WebSocket | sterowanie na żywo |

* Ramki tekstowe WebSocket:

| Ramka | Znaczenie |
|---|---|
| `B:<n>` | strona PAD: maska przycisków `IN_*` (`& 0x7ff`) |
| `1:<n>`, `2:<n>` | JOY 1 / JOY 2: bity joysticka (1 góra, 2 dół, 4 lewo, 8 prawo, 16 fire, 32 spacja) |
| `K:<hex>` | strona KLAWIATURA: 64-bitowa maska klawiszy C64 (bit = wiersz*8 + kolumna matrycy C64) |
| `R` | RESTORE (NMI) |
| `V` | klawiatura na LCD wł./wył. |
| `t <tekst>` | wpisanie tekstu (jak z konsoli) |

  Po zamknięciu połączenia wszystkie przyciski i klawisze ze strony są puszczane.

### Języki (`lang_ESP32.h/.cpp`)

Wszystkie napisy NAV i logów są w jednej tabeli X-macro `X(ID, "polski", "english")`; `T(ID)` zwraca napis w bieżącym
języku. Domyślny `UI_LANGUAGE` w `board_config.h`, zmiana w NAV, zapis jako `lang = pl/en` w `esp32.cfg`.

### Nośnik plików (`storage_ESP32.cpp`)

`STORAGE_SOURCE` wybiera LittleFS (`/littlefs`) albo kartę SD (`/sd`, SD_MMC 1- albo 4-bitowo). Wszystkie ścieżki są
budowane z `FS_MOUNT_POINT`. Gdy karty nie da się zamontować, LittleFS jest montowany w tym samym miejscu, więc reszta
kodu się nie zmienia.

### Logi

Opis niżej: [Logi w konsoli](#logi-w-konsoli).

## Pliki w `frodo/`

| Plik | Rola |
|---|---|
| `board_config.h` | **wszystkie piny i opcje** (LCD, przyciski, I2S, WiFi, SD, język, logi) |
| `sysconfig.h` | zamiast nagłówka z autoconf |
| `esp32_platform.h` | interfejs między Frodo a kodem ESP32 |
| `main_ESP32.cpp` | `setup()`, szukanie ROM-ów, zadania emulatora i logów, klawiatura z konsoli, statystyki |
| `Display_ESP32.cpp` | `Display` Frodo dla ESP32: bufory klatki, paleta RGB565, zamiana buforów |
| `lcd_ESP32.cpp` | zadanie LCD (LovyanGFX), okno obrazu, DMA, nakładanie NAV / klawiatury |
| `audio_ESP32.cpp` | zadanie SID → I2S |
| `C64_ESP32.i` | joysticki (dołączany do `C64.cpp`) |
| `input_ESP32.cpp` | przyciski, wejście wirtualne / WWW, klawisze C64, MENU, MUTE, KBD |
| `vkbd_ESP32.cpp` | klawiatura C64 na LCD i klawisze ze strony |
| `nav_ESP32.cpp` | menu NAV |
| `wifi_ESP32.cpp` | WiFi, serwer HTTP, API, WebSocket |
| `webpage_ESP32.h`, `webpage_lang_ESP32.h` | strona WWW i jej napisy PL/EN (PROGMEM) |
| `lang_ESP32.h`, `lang_ESP32.cpp` | napisy NAV i logów PL/EN |
| `storage_ESP32.cpp` | LittleFS / karta SD |
| `log_ESP32.h` | makra logów, przełącznik dla każdej grupy |
| pozostałe pliki | rdzeń emulacji Frodo 4.5 (CPU, VIC, SID, CIA, 1541, IEC, taśma, cartridge, REU) |

## Logi w konsoli

### Jak powstaje linia logu

1. **Wyjście:** `console_init()` w `main_ESP32.cpp` przekierowuje `stdout` i `stderr` do funkcji, która wysyła każdy
   bajt na oba porty: natywne USB (`Serial`, HWCDC) i UART0 (`Serial0`). Dzięki temu `printf()` z naszego kodu
   i `fprintf(stderr, ...)` z rdzenia Frodo trafiają do tej samej konsoli. `pio device monitor` (115200, filtr
   `log2file`) zapisuje je też do `logs/device-monitor-*.log`.
2. **Makra:** nasz kod nie woła `printf()` dla logów bezpośrednio. `log_ESP32.h` ma jedno makro na grupę, np.
   ```cpp
   LOGF_NAV("cartridge: %s\n", path.c_str());   // -> "[nav] cartridge: /littlefs/games/x.crt"
   LOGE("fs", "BLAD: nie mozna zamontowac LittleFS\n");   // błąd, -> "[fs] BLAD: ..."
   ```
   Gdy przełącznik grupy istnieje, makro zamienia się w `printf("[" LOG_NAV "] " fmt, ...)`; znacznik jest doklejany
   przy kompilacji. Gdy go nie ma, makro to pusta instrukcja `do { } while (0)`: nie ma napisu, wywołania ani
   liczenia argumentów.
3. **Większe fragmenty** potrzebne tylko do logu też są w `#ifdef`: pomiar klatek w `ESP32_FrameDone()` i zegar
   `[stat]` (`LOG_STAT`), czytanie ekranu `print_screen()` (`LOG_SCREEN`), lista plików w `roms/` (`LOG_ROM`),
   skanowanie sieci WiFi po nieudanym połączeniu (`LOG_WIFI`), nagłówek przy starcie (`LOG_SYS`).
4. **Logi okresowe** działają w zadaniu `frodo_log` na rdzeniu 0 (co 50 ms sprawdza zegary), więc wypisywanie nie
   spowalnia emulatora na rdzeniu 1: `[stat]` co `LOG_INTERVAL_MS`, `[ekran]` sprawdzany co 1 s.

### Grupy

| Przełącznik w `board_config.h` | Znacznik | Gdzie | Co |
|---|---|---|---|
| `LOG_SYS` | `[sys]` | `main_ESP32.cpp` | nagłówek z wersją, CPU, SRAM/PSRAM, rdzeń emulatora |
| `LOG_FS` | `[fs]` | `storage_ESP32.cpp` | zamontowany LittleFS / karta SD, rozmiar |
| `LOG_ROM` | `[rom]` | `main_ESP32.cpp` | pliki w `roms/`, wybrane ROM-y |
| `LOG_PREFS` | `[prefs]` | `main_ESP32.cpp` | wczytany `frodo.cfg` |
| `LOG_DISPLAY` | `[display]` | `Display_ESP32.cpp` | bufor VIC, podwójny bufor |
| `LOG_LCD` | `[lcd]` | `lcd_ESP32.cpp` | panel, rozdzielczość, zegar SPI |
| `LOG_AUDIO` | `[audio]` | `audio_ESP32.cpp` | I2S, wyciszenie wł./wył. |
| `LOG_INPUT` | `[input]` | `input_ESP32.cpp` | piny przycisków |
| `LOG_KBD` | `[klaw]` | `vkbd_ESP32.cpp` | klawiatura LCD wł./wył. |
| `LOG_NAV` | `[nav]` | `nav_ESP32.cpp` | NAV otwarte/zamknięte, start gier, zapisy stanu, ustawienia, język |
| `LOG_WIFI` | `[wifi]` | `wifi_ESP32.cpp` | sieć, adres, wgrywanie/usuwanie plików, połączenie joysticka WWW |
| `LOG_FRODO` | `[frodo]` | `Display_ESP32.cpp`, `main_ESP32.cpp` | komunikaty Frodo (cartridge włożony, C64 crashed …) |
| `LOG_1541` | `[1541]` | `Display_ESP32.cpp` | dioda stacji wł./wył. |
| `LOG_STAT` | `[stat]` | `main_ESP32.cpp` | klatki/s, % prędkości C64, klatki LCD/s, najdłuższy odstęp, wolna SRAM |
| `LOG_SCREEN` | `[ekran]` | `main_ESP32.cpp` | tekst z ekranu C64 ($0400), gdy się zmieni |
| `LOG_ERRORS` | znacznik grupy | wszędzie | linie z BLAD / UWAGA (błędy, ostrzeżenia) |

### Jak wyłączyć logi

W `frodo/board_config.h`, sekcja *logi na port szeregowy*:

```cpp
#define LOG_NAV      "nav"      // włączone: linie "[nav] ..."
//#define LOG_1541   "1541"     // wyłączone: w programie nie ma kodu tej grupy
#define LOG_STAT     "stat"
#define LOG_INTERVAL_MS  3000   //   co ile [stat] (ms)
//#define LOG_SCREEN "ekran"    // wyłączone
#define LOG_SCREEN_TEXT  1      //   1 = tylko gdy BASIC czeka na tekst, 2 = zawsze
#define LOG_ERRORS       1      // błędy widać nawet przy wyłączonej grupie
```

* Zakomentuj linię (`//#define ...`), żeby usunąć grupę; potem skompiluj i wgraj (`pio run -t upload`).
* Zmień napis, żeby zmienić znacznik, np. `#define LOG_NAV "menu"` wypisze `[menu] ...`.
* Całkiem cicha konsola: zakomentuj wszystkie przełączniki `LOG_*` razem z `LOG_ERRORS`. Zostają tylko ostrzeżenia
  rdzenia Frodo (`WARNING: ...`, np. zła linia w ustawieniach), rzadkie i bez przełącznika.
* `SERIAL_KEYBOARD` to nie log: decyduje, czy tekst wpisany w konsoli trafia do klawiatury C64.

### Dodawanie nowego logu

Użyj istniejącego makra (`LOGF_WIFI(...)`, `LOGE("wifi", ...)`) i dołącz `log_ESP32.h`. Dla nowej grupy dopisz
`#define LOG_XYZ "xyz"` w `board_config.h` i blok `LOGF_XYZ` w `log_ESP32.h` (kopia istniejącego).
Nie wołaj `printf()` bezpośrednio dla logów, bo takiej linii nie da się wyłączyć.

## Zmiany względem oryginalnego Frodo (PC)

| Plik | Zmiana |
|---|---|
| `C64.h`, `C64.cpp` | bez SDL; ROM-y tylko z plików (bez wbudowanych), kopia wczytanych ROM-ów dla łatek IEC / szybkiego resetu; RAM, ROM-y, pamięć kolorów w SRAM; bez bufora przewijania (ok. 100 MB); joysticki z `C64_ESP32.i`; `ESP32_FrameDone()` po każdej klatce (statystyki); autostart może wpisać `LOAD"nazwa",8,1` |
| `VIC.cpp` | `TextColorTable` (512 KB) zastąpiona tablicą masek 2 KB, wynik identyczny (sprawdzone dla wszystkich kombinacji) |
| `SID.cpp` | filtry na `float` zamiast `double`; wyjście I2S zamiast SDL audio; 22050 Hz |
| `Prefs.cpp` | ustawienia parsowane ręcznie zamiast `std::regex` (rekurencja regex przepełniała stos zadania); bez mapowania kontrolerów SDL |
| `Display.h` | bez SDL; paleta RGB565; wskaźnik drugiego bufora `lcd_pixels` |
| `Display.cpp`, `main.cpp` | nie kompilowane na ESP32 (zastąpione przez `Display_ESP32.cpp`, `main_ESP32.cpp`) |
| `sysdeps.h`, `1541fs.cpp`, `1541t64.cpp` | ESP-IDF nie ma `tmpfile()`: `FRODO_TMPFILE(size)` używa `fmemopen()` w RAM. Bez tego .t64 i katalogi dawały `?FILE NOT FOUND` |
| `CPU_emulline.h` | zapisy indeksowane (`STA abs,X`, `abs,Y`, `(ind),Y`) robią odczyt pomocniczy 6510, gdy trafia on w rejestr przerwań CIA (`$DC0D` / `$DD0D`), co kasuje przerwanie CIA jak w prawdziwym C64. Potrzebne np. w Montezuma's Revenge (bez tego czarny ekran). Oryginalne Frodo Lite ma ten sam brak (cyklowe Frodo SC robi ten odczyt); jego opcja `CIAIRQHack` nie pomaga, bo kasuje flagę, ale nie linię IRQ |
| usunięte | wersja cyklowa (`*_SC.cpp`, `CPU_emulcycle.h`), monitor SAM, interfejs GTK (`Prefs_gtk.h`, `Frodo.ui`), SID Catweasel, wbudowane ROM-y (`*_ROM.h`), `Makefile.am` |
| dodane | pliki `*_ESP32.*`, `board_config.h`, `sysconfig.h`, `esp32_platform.h` (tabela wyżej) |

Bez zmian: CPU (poza odczytem pomocniczym opisanym wyżej), CIA, VIA, IEC, kod dyskietek/GCR/T64 1541 (poza `tmpfile`), taśma, cartridge, REU.
Edytor ustawień Frodo (SDL/GTK) zastąpiło menu NAV.

## Testy na PC

NAV, sterowanie i wczytywanie gier były też testowane na Linuksie małym programem, który kompiluje rdzeń Frodo oraz
`nav_ESP32.cpp`, `input_ESP32.cpp`, `vkbd_ESP32.cpp` i `lang_ESP32.cpp` z zaślepkami sprzętu i zapisuje obraz LCD do PNG.
Z niego pochodzą zrzuty NAV i klawiatury LCD w `docs/img/`. Zrzuty stron WWW to prawdziwa strona wyrenderowana
w Chrome (844x390, telefon poziomo) z przykładowymi danymi.
