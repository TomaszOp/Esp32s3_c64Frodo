# RetroBreadbox – how the program works

**English** | [Polski](SOURCE.pl.md)

> User documentation (features, supported files, how to flash): [README.md](README.md)

## Project layout

| Path | Contents |
|---|---|
| `frodo/` | Frodo adapted to ESP32 = PlatformIO `src_dir` |
| `data/` | LittleFS image: `64Emu/` (= `MAIN_DIR`) with `roms/`, `games/`, `wifi.cfg` |
| `docs/img/` | screenshots used in README |
| `tools/fs_tool.py` | PlatformIO extra script (finds `mklittlefs` for `buildfs` / `uploadfs`) |
| `tools/host_test/` | PC test harness (see [Host test harness](#host-test-harness)) |
| `platformio.ini`, `partitions.csv` | pioarduino 55.03.35 (Arduino 3.3.5, ESP-IDF 5.5, GCC 14, `-std=gnu++20`), app 3 MB + LittleFS ~13 MB |

Rule used everywhere: Frodo files stay as close to the original as possible. Changes are inside `#ifdef FRODO_ESP32`
blocks, ESP32 hardware code lives in separate `*_ESP32.*` files. Exceptions without `#ifdef`: the cartridge state in snapshots
(`Cartridge.*`, `C64.cpp`) and the `float` constants in `SID.cpp`.

## Architecture

```
            core 1                                   core 0
 ┌──────────────────────────────┐    ┌───────────────────────────────────────┐
 │ task "frodo" (emu_task)      │    │ task "lcd"       frame -> RGB565 -> DMA│
 │  C64::Run(): CPU, VIC, CIA,  │    │ task "sid_audio" SID buffer -> I2S     │
 │  SID, 1541, every raster line│    │ task "frodo_log" [stat], screen text,  │
 │  vblank -> Display::Update,  │    │                  serial keyboard       │
 │  poll_input (buttons,        │    │ esp_http_server  page, API, WebSocket  │
 │  NAVIGATION, web requests)   │    │ WiFi stack                             │
 └──────────────────────────────┘    └───────────────────────────────────────┘
```

* `setup()` (`main_ESP32.cpp`): serial console, storage (`ESP32_StorageBegin`), ROM search in `roms/`,
  NAVIGATION settings, WiFi driver and web server, LCD, then the emulator task on `EMU_CORE` (1) and the log task on core 0
  (one second later it connects to the network or starts the AP).
* Frodo "Lite" is used (line-based emulation, `*_SC.cpp` cycle-exact version removed). It runs at 100 % C64 speed
  with spare time; the speed limit is Frodo's own (`LimitSpeed`, turbo in NAVIGATION turns it off).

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
   them by DMA (two 5 KB SRAM line buffers alternate). The NAVIGATION menu or the on-screen keyboard is composited per line.
4. At 40 MHz SPI the LCD shows about 17 frames/s (measured on the board, `[stat]` log): sending one frame takes about 31 ms, so with
   the double buffer every third C64 frame is shown. The emulator stays at 50 frames/s.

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
  joystick per port; SPACE on a JOY page is mapped to the C64 space key (and to B in NAVIGATION).
* `C64_ESP32.i` replaces Frodo's SDL joystick code; `ESP32_PollJoystick(port)` returns the joystick for port 1/2.
  Its call for port 1 also handles MENU → NAVIGATION, MUTE, KBD → on-screen keyboard and start requests from the web page.
* `ESP32_PollKeyboard()` (from `Display::PollKeyboard`) handles: B/SELECT/START → C64 keys from `board_config.h`,
  web keyboard key mask, SPACE from the JOY pages. Both run on core 1, called by `C64::poll_input()`.
* `vkbd_ESP32.cpp`: on-screen keyboard (layout, cursor, latched SHIFT/C=/CTRL, RESTORE = NMI) and the web keyboard mask
  (with a 1.5 s safety timeout). While visible, the joystick is not passed to the C64.
  Every key press from the web page goes into a queue (with the SHIFT/C=/CTRL held at that moment) and is played to the
  C64 one at a time: 3 frames pressed, 2 frames released, counted in C64 cycles (`C64::CycleCounter()`), not in calls:
  with the speed limit on, Frodo polls the keyboard 4 times per frame (`C64.cpp`, raster 1/4, 2/4, 3/4 and vblank), so
  "3 calls" was only ~15 ms, shorter than the KERNAL scan period (1/60 s), and taps were lost at random. The KERNAL also
  takes only one of several keys pressed together, so fast typing or a WiFi burst ("1 2 3" in one packet) lost keys.
  SPACE from the Joy pages is held the same way (3 frames in C64 cycles, `input_ESP32.cpp`). A key still held after its turn stays pressed
  (auto repeat, games) until released or until the next queued key starts.
  Text from the text field (`ESP32_WebType()`, queue of 4096 characters) is played the same way when the key queue is empty: `char_keys()` turns a character
  into a key (and SHIFT); upper case letters get SHIFT only with the lower case character set (`$D018`). Nothing is written to the C64 RAM, so
  text sent during a game does not break it. RUN/STOP from the page clears the queue. Accented letters and `£ ↑ ← π` are turned into ASCII (`\ ^ _ ~`) by `kbAscii()` on the page.
* On-screen keyboard layout: key widths in pixels for a 320 px LCD (`row0`–`row4`), row sums checked at compile time; scaled down on a narrower LCD.
* Serial keyboard (`SERIAL_KEYBOARD`): text from `Serial`/`Serial0` is converted to PETSCII and put in the KERNAL
  keyboard buffer (`$0277`, counter `$C6`), at most 10 characters at a time.

### NAVIGATION menu (`nav_ESP32.cpp`)

Runs in the emulator task while emulation and sound are paused. Draws with the C64 character ROM over the darkened
game frame. Generic list widget (title, items, values, help line, pages). Game handling:
`use_disk` (d64/x64/g64/t64 → drive 8, Frodo `DrivePath[0]`; g64 forces 1541 processor emulation),
`use_tape` (.tap → `TapePath`, LOAD + PLAY), `use_prg` (`LoadProgram` + RUN), `use_cartridge` (`CartridgePath` + reset).
Autostart uses Frodo's ROM patch; for a file chosen from the disk directory `C64.cpp` types `LOAD"name",8,1`.
Snapshots use Frodo's `SaveSnapshot` / `LoadSnapshot`; the name is the full game file name (`game_id()`, characters other than letters,
digits, `-`, `_` and `.` become `_`, at most 57 characters because of LittleFS) + `_<slot>.fss`. Settings go to `frodo.cfg` (Frodo prefs) and `esp32.cfg`
(`volume`, `mute`, `brightness`, `emul1541`, `lang`).
Media in `frodo.cfg` (`DrivePath8..11`, `TapePath`, `Cartridge`) are the "startup state" (`startup_media` in
`nav_ESP32.cpp`): read at boot in `ESP32_NavLoadSettings()`, changed only by Eject / change media → Save startup state.
`save_settings()` writes the current prefs with these media instead of the inserted ones (and `LoadProgram` empty), so
inserting / ejecting is never saved by the way (before, any settings save also stored the inserted cartridge).
`create_blank_disk()` makes `games/diskNN.d64` (Frodo's `CreateDiskImageFile`), checks free space and the size of the finished file.
`tape_screen()` = datasette (`SetTapeButtons`, `RewindTape`, `TapePosition` of `C64.cpp`).

### Screenshots (`shot_ESP32.cpp`)

`ESP32_NavGamePath()` = file started last (set by the `use_*` functions; for startup media, Restart and Load state: the inserted medium).
NAVIGATION calls `ESP32_ShotTake()`: the emulator is paused and `BitmapBase()` is the finished frame. The web server calls
`ESP32_ShotRequest()` and waits; `Display::Update()` → `ESP32_ShotPoll()` copies the finished frame (4 bits per pixel, PSRAM) on core 1,
encoding and writing run in the server task on core 0. Own PNG encoder (fixed Huffman deflate): needs little stack, so it fits
the 6 KB server task. The file is written as `.part` and renamed. "Waits in BASIC" is read from KERNAL variables, only when a picture
is taken: `$9D` bit 7 (direct mode, cleared by `RUN`), `$CC` = 0 (cursor blinks), `$0288` = 4.

### WiFi and web server (`wifi_ESP32.cpp`)

* STA with `wifi.cfg` / `board_config.h` for 15 s, otherwise AP (`RetroBreadbox`, open when the password is empty). mDNS `c64.local`.
* `esp_http_server` (ESP-IDF). The page `webpage_ESP32.h` is one PROGMEM HTML/JS file, sent in chunks; the server
  replaces `%LANG%` and `%LANGJSON%` with the language code and the `WWW(...)` strings from `lang_xx.h`, and `%CTLJSON%` with the settings of JOY 1 / JOY 2 / PAD (`web.cfg`, line `joy1 = <swap> <analog>`).
  Constant values (`%APPNAME%`, `%VERSION%`, `%PADON%`, key names of B / SELECT / START) are put in once at boot.
* HTTP API:

| URI | Method | Purpose |
|---|---|---|
| `/`, `/joy1`, `/pad` … | GET | page |
| `/api/files?dir=` | GET | JSON list of `games/`, free space, `src` (SD / flash) |
| `/api/upload?path=` | POST | upload a game file |
| `/api/run?path=` | POST | start a game (queued, executed at the next input poll by `ESP32_NavPoll`) |
| `/api/delete?path=` | POST | delete a file or empty folder |
| `/api/wifi` | GET / POST | read / write `wifi.cfg` |
| `/api/ctl?c=&swap=&analog=` | POST | save the settings of `joy1`, `joy2` or `pad` in `web.cfg` |
| `/api/shot?force=` | POST | screenshot; 404 = no game started, 409 = BASIC on the screen (repeat with `force=1`), 503 = NAVIGATION open |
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
| `t <text>` | text field of the KEYBOARD page: ASCII text typed key by key (max. 248 characters per frame, the page sends 200) |

  When the socket closes, the PAD buttons and keyboard keys are released at once. The page repeats the state every 250 ms while something
  is pressed; without a new frame everything, the JOY joysticks too, is released after 1.5 s.

### Languages (`lang_ESP32.h/.cpp`)

Each language is one UTF-8 file `lang_xx.h` (pl, en, es, fr, de, cs) with all its texts: `NAV(L_ID, "text")` for the LCD menu
and the server answers, `WWW(key, "text")` for the web page. `T(L_ID)` returns the text in the current language.
Default `UI_LANGUAGE` in `board_config.h`, changed in NAVIGATION and saved as `lang = xx` in `esp32.cfg`. All texts are
constants in flash, they take no SRAM (about 4 KB of flash per language).

* `lang_ESP32.h`: list of languages (`LANG_LIST`) and of NAVIGATION texts with the maximum length of each (`LANG_STRINGS`).
  `webpage_lang_ESP32.h`: list of web page keys (`LANG_WEB_KEYS`).
* `lang_check_ESP32.h` loads one language and **checks it at compile time**: missing text, text given twice, too long
  for the 39-column menu, a character without a glyph, different `%u` fields than in `lang_pl.h`, `"` or `\` in a web text.
  The compiler error names the text, e.g. `LangCheckNav<lang_texts_de, lang_texts_pl, L_EJECT_DISK>`.
* `navfont_ESP32.h`: letters with diacritics. The C64 character ROM has only ASCII, so the letter is taken from the ROM
  and the accent is drawn over it (`nav_accents`), or the letter has its own 8x8 pattern (`nav_glyphs`: ł, ß, ď ...).
  Text widths in NAVIGATION are counted in characters, not bytes (`text_width()`).
* **New language:** copy `lang_en.h` to `lang_xx.h` and translate it, add `X(LANG_XX, xx)` to `LANG_LIST`, add the
  `LANG_ID` / `LANG_FILE` / `#include` lines in `lang_ESP32.cpp`.
* **New text:** add the ID with its limit to `LANG_STRINGS` (or the key to `LANG_WEB_KEYS`) and the text to every `lang_xx.h`.

### Storage (`storage_ESP32.cpp`)

`STORAGE_SOURCE` selects LittleFS (`/littlefs`) or SD card (`/sd`; `SD_BUS`: SD_MMC 1- or 4-bit, or SPI on SPI3). All paths are built from
`MAIN_PATH` = `FS_MOUNT_POINT` + `MAIN_DIR` (`/64Emu`, empty = root folder); the folder is created at boot when it is missing. If the SD card cannot be mounted, LittleFS is mounted at the same mount point, so the rest of the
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
| `shot_ESP32.h`, `shot_ESP32.cpp` | game screenshots (PNG) |
| `version_ESP32.h` | program name (`APP_NAME`: web page, log) and version (`APP_VERSION`); `Version.h` is the Frodo version |
| `nav_ESP32.cpp` | NAVIGATION menu |
| `wifi_ESP32.cpp` | WiFi, HTTP server, API, WebSocket |
| `webpage_ESP32.h`, `webpage_lang_ESP32.h` | web page (PROGMEM) and the list of its text keys |
| `lang_ESP32.h`, `lang_ESP32.cpp` | list of languages and texts, current language |
| `lang_pl.h`, `lang_en.h`, `lang_es.h`, `lang_fr.h`, `lang_de.h`, `lang_cs.h` | texts of one language (NAVIGATION and web page) |
| `lang_check_ESP32.h` | loads a language file, compile-time checks |
| `navfont_ESP32.h` | letters with diacritics for NAVIGATION, UTF-8 |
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
   LOGF_NAV("cartridge: %s\n", path.c_str());   // -> "[nav] cartridge: /littlefs/64Emu/games/x.crt"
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
| `LOG_FS` | `[fs]` | `storage_ESP32.cpp` | LittleFS / SD card mounted, size, program folder created |
| `LOG_ROM` | `[rom]` | `main_ESP32.cpp` | files in `roms/`, chosen ROMs |
| `LOG_PREFS` | `[prefs]` | `main_ESP32.cpp` | `frodo.cfg` loaded |
| `LOG_DISPLAY` | `[display]` | `Display_ESP32.cpp` | VIC buffer, double buffer |
| `LOG_LCD` | `[lcd]` | `lcd_ESP32.cpp` | panel, resolution, SPI clock |
| `LOG_AUDIO` | `[audio]` | `audio_ESP32.cpp` | I2S, mute on/off |
| `LOG_INPUT` | `[input]` | `input_ESP32.cpp` | button pins |
| `LOG_KBD` | `[klaw]` | `vkbd_ESP32.cpp` | LCD keyboard on/off, keys from the web keyboard |
| `LOG_NAV` | `[nav]` | `nav_ESP32.cpp`, `shot_ESP32.cpp` | NAVIGATION open/closed, games started, save states, screenshots, settings, language |
| `LOG_WIFI` | `[wifi]` | `wifi_ESP32.cpp` | network, address, uploads/deletes, saved web settings, web page connected |
| `LOG_FRODO` | `[frodo]` | `Display_ESP32.cpp`, `main_ESP32.cpp` | Frodo notifications (cartridge inserted, C64 crashed …) |
| `LOG_1541` | `[1541]` | `Display_ESP32.cpp` | drive LED on/off |
| `LOG_STAT` | `[stat]` | `main_ESP32.cpp` | frames/s, % C64 speed, LCD frames/s, longest gap, free SRAM |
| `LOG_SCREEN` | `[ekran]` | `main_ESP32.cpp` | C64 text screen ($0400) when it changes |
| `LOG_ERRORS` | tag of the group, `[shot]` for screenshots | all | errors and warnings (mostly lines with BLAD / UWAGA) |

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
| `C64.h`, `C64.cpp` | no SDL; ROMs only from files (no built-in ROMs), copy of the loaded ROMs kept for the IEC / fast-reset patches; RAM, ROMs, color RAM (also RAM and ROM of the 1541) in SRAM; no rewind buffer (about 100 MB); joysticks from `C64_ESP32.i`; `ESP32_FrameDone()` after each frame (statistics); autostart can type `LOAD"name",8,1` |
| `VIC.cpp` | `TextColorTable` (512 KB) replaced by a 2 KB mask table, identical output (checked for all combinations) |
| `SID.cpp` | filters in `float` instead of `double`; I2S output instead of SDL audio; 22050 Hz |
| `Prefs.cpp` | settings parsed by hand instead of `std::regex` (regex recursion overflowed the task stack); no SDL controller mapping |
| `Display.h` | no SDL; RGB565 palette; second buffer pointer `lcd_pixels` |
| `Display.cpp`, `main.cpp` | not compiled on ESP32 (replaced by `Display_ESP32.cpp`, `main_ESP32.cpp`) |
| `sysdeps.h`, `1541fs.cpp`, `1541t64.cpp` | ESP-IDF has no `tmpfile()`: `FRODO_TMPFILE(size)` uses `fmemopen()` in RAM. Without this, .t64 and directory listings gave `?FILE NOT FOUND` |
| `CPU_emulline.h` | indexed stores (`STA abs,X`, `abs,Y`, `(ind),Y`) do the 6510 dummy read when it hits a CIA interrupt register (`$DC0D` / `$DD0D`), which acknowledges the CIA interrupt like on a real C64. Needed e.g. by Montezuma's Revenge (black screen without it). The original Frodo Lite has the same gap (the cycle-exact Frodo SC does the dummy read); its `CIAIRQHack` option does not help, because it clears the flag but not the IRQ line |
| `Tape.h`, `Tape.cpp`, `CPU_emulline.h` | .tap reading in Frodo Lite: the original has it only in Frodo SC (Lite did not even open the file). `EmulateCycles()` after every CPU instruction; the interrupt of a tape pulse is taken at once, not at the start of the next line. No recording |
| `1541d64.*`, `1541gcr.*`, `IEC.*`, `C64.*` | `SyncDisks()`: one second after the last sector write (and when NAVIGATION opens) the BAM and the .d64 file are written to the storage (`fflush` + `fsync`); the original does it only when the file is closed, so switching the power off lost the data |
| `1541d64.cpp` | `clear_bam()`: the original marked one sector per track too many as free, so the real 1541 DOS (accurate emulation) answered `SAVE` with `71, DIR ERROR` |
| `Cartridge.h`, `Cartridge.cpp`, `C64.cpp` | save states also keep the selected bank and the memory mapping of the cartridge (`CartridgeState`). The original does not save them, so a banked cartridge (e.g. Ocean, Magic Desk) continued with a wrong bank after loading a state. `.fss` files of the original Frodo and of older versions cannot be loaded |
| removed | cycle-exact version (`*_SC.cpp`, `CPU_emulcycle.h`), SAM monitor, GTK UI (`Prefs_gtk.h`, `Frodo.ui`), Catweasel SID, built-in ROMs (`*_ROM.h`), `Makefile.am` |
| added | the `*_ESP32.*` files, `lang_xx.h`, `board_config.h`, `sysconfig.h`, `esp32_platform.h` (see the table above) |

Not changed (except as described above): CPU, CIA, VIA, IEC, 1541 disk/GCR/T64 code, cartridges, REU.
The Frodo settings editor (SDL/GTK) is replaced by NAVIGATION.

## Host test harness

NAVIGATION, input and loading were also tested on Linux with a small harness that compiles the Frodo core plus
`nav_ESP32.cpp`, `input_ESP32.cpp`, `vkbd_ESP32.cpp`, `shot_ESP32.cpp`, `Display_ESP32.cpp` and `lang_ESP32.cpp` with stubs for the hardware and dumps the LCD
picture to a PPM file (`tools/host_test/build.sh`, then `./frodo_host "<script>"`; it needs the ROMs and games under `MAIN_PATH`). The NAVIGATION and LCD keyboard screenshots in `docs/img/` come from it. The web screenshots are the real page
rendered in Chrome (844x390, phone in landscape) with sample data.
