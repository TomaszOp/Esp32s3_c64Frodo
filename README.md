# Commodore 64 emulator for ESP32-S3

**English** | [Polski](README.pl.md)

> Source code internals and the list of changes against the original Frodo: [SOURCE.md](SOURCE.md). List of versions: [CHANGELOG.md](CHANGELOG.md)
>
> Folders: `frodo/` = emulator code for ESP32 (compiled), `data/64Emu/` = ROMs, games and `wifi.cfg` for LittleFS or the SD card.

## Overview

This project is a Commodore 64 emulator for the **ESP32-S3** (tested on ESP32-S3-DevKitC-1 **N16R8**: 16 MB flash, 8 MB PSRAM).
It is built on **Frodo 4.5** by Christian Bauer ([cebix/frodo4](https://github.com/cebix/frodo4), GNU GPL v2), the
"Frodo Lite" variant (line-based emulation), which runs at full C64 speed (50 frames/s PAL) on one ESP32-S3 core.

What you get:

* C64 picture on an SPI LCD (ILI9341 320x240 by default, any panel supported by LovyanGFX), SID sound over I2S (external DAC),
* physical buttons (joystick + C64 keys), a **NAVIGATION menu** on the LCD for games, save states and settings,
* a **web page over WiFi** (phone or PC): two joysticks, a gamepad, a full C64 keyboard, a game manager with upload, WiFi settings,
* an **on-screen C64 keyboard** on the LCD,
* **game covers**: a picture of the running game saved as PNG,
* games and ROMs on internal flash (LittleFS) **or** an SD card (SD_MMC or SPI),
* user interface in **Polish, English, Spanish, French, German and Czech** (NAVIGATION and the web page).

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
| **.fss** | Frodo snapshot | created by NAVIGATION *Save state* (4 slots per game file, folder `saves/`) |

ROM files (required, you supply them): `basic*` 8192 B, `kernal*` 8192 B, `char*` 4096 B, optional `*1541*` 16384 B
(a file is recognised by the word in its name and its exact size, case does not matter). Without the 1541 ROM disks still work through fast IEC
emulation; only .g64 and accurate 1541 mode need it.

## Features

### Buttons

| Button (GPIO) | In the game | In NAVIGATION |
|---|---|---|
| UP / DOWN / LEFT / RIGHT (1 / 2 / 39 / 40) | joystick | move / change value, page |
| A (16) | FIRE | OK |
| B (18) | C64 key `BTN_B_KEY` (SPACE) | back |
| SELECT (41) | C64 key `BTN_SELECT_KEY` (F1) | delete save state |
| START (7; `BOARD_SECOND`: 8) | C64 key `BTN_START_KEY` (RETURN) | OK |
| MENU (15) | opens NAVIGATION | back to the game |
| MUTE (0, BOOT button) | sound on/off | sound on/off |
| KBD (17) | show / hide the LCD keyboard | – |

A button connects the pin to GND (internal pull-up). Set `-1` for a missing button. The d-pad can also be two ADC
inputs like Odroid-GO (`DPAD_MODE DPAD_ANALOG`). The joystick is in port 2 (port 1 can be chosen in NAVIGATION).

### NAVIGATION menu

MENU pauses the emulation and opens the menu over the darkened game picture.

![NAVIGATION main menu](docs/img/nav_main_en.png)

| Option | What it does |
|---|---|
| **Games** | file browser of `games/` with folders and pages (LEFT/RIGHT). Choose a file to get the actions below |
| **Disk directory** | lists files on the inserted disk; the chosen one starts with `LOAD"name",8,1` + `RUN` |
| **Restart (autostart)** | reset and start the inserted media again |
| **Eject / change media** | eject disk (drive 8), eject tape, remove cartridge (reset), eject all and reset, save startup state, new blank disk, datasette (see below) |
| **Save state** / **Load state** | 4 slots per game file (`saves/<game file>_<n>.fss`, e.g. `Great_Giana.d64_1.fss`, about 70 KB each); SELECT deletes a slot. To load a state after power-up, start the same file first |
| **Take screenshot** | saves the game picture as `screenshots/<game file>.png` (see *Game covers*); active after a game has been started |
| **Reset (BASIC)** | C64 reset to BASIC |
| **Settings** | see below |
| **Info** | program version (`version_ESP32.h`), Frodo version, free SRAM/PSRAM, ROMs found, inserted media, WiFi address, buttons |
| **Back to game** | close NAVIGATION (MENU does the same) |

<img src="docs/img/nav_games_en.png" width="49%"> <img src="docs/img/nav_action_en.png" width="49%">

Actions after choosing a game file:

* .d64 / .x64: *Run* (`LOAD"*",8,1` + RUN), *Disk directory – choose file*, *Only insert in drive* (for disk swaps in multi-disk games),
* .g64 / .t64: *Run* or *Only insert in drive*,
* .tap: *Run (LOAD + PLAY on tape)* or *Only insert the tape*,
* .prg: runs at once, .crt: inserts the cartridge and resets.

<img src="docs/img/nav_dir_en.png" width="49%"> <img src="docs/img/nav_eject_en.png" width="49%">
<img src="docs/img/nav_save_en.png" width="49%"> <img src="docs/img/nav_info_en.png" width="49%">

**New blank disk (.d64)** creates a real, formatted file `games/disk01.d64` on the file storage (then `disk02.d64` …, the first
free number, existing files are never overwritten) and inserts it into drive 8 without resetting the game. `SAVE"NAME",8` and game
high scores go to this file. After saving, wait about 2 seconds before switching the power off.

**Datasette** controls the inserted .tap: *PLAY* (presses PLAY and returns to the game), *STOP*, *Rewind to the start*; it shows the tape
position in %. Use it after *Only insert the tape* and `LOAD`, when the C64 prints `PRESS PLAY ON TAPE`. There is no tape recording.

<img src="docs/img/nav_newdisk_en.png" width="49%"> <img src="docs/img/nav_tape_en.png" width="49%">

**Settings** (LEFT/RIGHT or A changes the value):

![NAVIGATION settings](docs/img/nav_settings_en.png)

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
| Language | Polski / English / Español / Français / Deutsch / Čeština (NAVIGATION and the web page; reload an open page) |
| Save settings now | writes `frodo.cfg` and `esp32.cfg` (also saved when NAVIGATION closes) |

Inserting or ejecting media (disk, tape, cartridge) is not saved. **Eject / change media → Save startup state** writes the
media inserted now to `frodo.cfg`; after power-up they are inserted again (a cartridge also starts). Saving settings
keeps the media saved last. To start with nothing inserted, eject all and choose Save startup state. A `.prg` is never
restored (it is loaded into RAM, not a medium).

### Game covers (screenshots)

*NAVIGATION → Take screenshot* or the 📷 icon in the header of the JOY 1, JOY 2 and PAD web pages saves the game picture without the menu and
the LCD keyboard: `games/Great_Giana.d64` → `screenshots/Great_Giana.d64.png` (PNG 320x240, 16 colors, a few KB, the same
subfolders as in `games/`). One picture per game, a new one replaces the old one. The web page only shows "Saved".

The name is the file started last from NAVIGATION or the web page. A program loaded by hand with `LOAD` is not recognised, and a disk with
several games has one cover. When the game has ended and the C64 waits in BASIC, the program asks before saving.

### On-screen keyboard (LCD)

Opened with the KBD button, or from the web page (*⌨ KEYBOARD* on PAD / JOY). Works only while a game runs (not in NAVIGATION).

![LCD keyboard](docs/img/lcd_keyboard_en.png)

* d-pad (or the web joystick) moves the yellow cursor, **A / FIRE** presses the key (green while pressed),
* SHIFT, C= and CTRL are latched (grey) and act together with the next key,
* special keys: HOME, DEL, RETURN, RUN/STOP (STOP), RESTORE, cursor keys (↑↓ = down, ←→ = right; with SHIFT = up, left), F1–F7 in a column on the right,
* **B** closes the keyboard (KBD again too). While the keyboard is shown the joystick does not reach the C64.

### Web page (WiFi)

Open `http://<device address>` or `http://c64.local`. Best on a phone held sideways. All controls go through
a WebSocket and act exactly like the physical buttons (also in NAVIGATION). When the connection drops, everything is released (the joystick after 1.5 s at the latest).

![Web menu](docs/img/www_menu_en.png)

| Page | What it does |
|---|---|
| **JOY 1 / JOY 2** | touch joystick (8 directions) and FIRE for port 1 / port 2, plus **SPACE** (acts as B = back in NAVIGATION), **NAVIGATION** (opens the menu) and **⌨ KEYBOARD** (LCD keyboard on/off). On a PC: arrows, Space/Ctrl = FIRE |
| **PAD** | the device buttons: d-pad, A, B, SELECT, START, NAVIGATION (= MENU), MUTE, ⌨ KEYBOARD. On a PC: arrows, Ctrl/Space = A, X = B, Tab = SELECT, Enter = START, Esc = MENU, M = MUTE |
| **KEYBOARD** | full C64 keyboard (SHIFT, C=, CTRL latched, RESTORE, F-keys, *⌨ LCD* toggles the LCD keyboard) and a text field whose text is typed on the C64 |
| **GAMES** | list of `games/` with folders, ▶ run, delete, upload files from the browser, free space and storage (SD / flash) |
| **⚙ WIFI** | mode (own network or home router), SSID, password, save, restart |

The header of JOY 1, JOY 2 and PAD has shortcuts JOY1 / JOY2 / PAD / KEYBOARD, a settings icon ⚙ and a full screen icon (a different one when full screen is on).

* **ANALOG / D-PAD** switches between the touch stick and the d-pad (the button shows what it changes to). Both give 8 directions;
  on the d-pad the corners are diagonals and the finger can slide.
* **⚙ settings** opens the settings of the controller on the screen: directions (stick or d-pad) and swap sides. They work at once;
  **Remember** saves them on the device in `web.cfg`, separately for JOY 1, JOY 2 and PAD, the same for every phone.
* **Text field** on the KEYBOARD page: **Send** (or Enter) types the text on the C64 key by key, about 10 characters per second, up to 4000 characters.
  RETURN is pressed at the end only when *+ RETURN* is ticked (the browser remembers it). Pasted text can have many lines (Shift+Enter = new line),
  a line end is RETURN, so a BASIC program can be pasted. Upper and lower case are kept only in the C64 lower case mode (C= + SHIFT); in the normal
  mode all letters are upper case. Accented letters lose their accents (ą → a), and characters the C64 does not have are skipped with a message. **RUN/STOP** on this page stops the typing.
  The C64 does not read the keyboard during `LOAD`, so text sent at that time is lost.
* `WEB_PAD_ENABLED 0` in `board_config.h` hides the PAD page. Then a save state cannot be deleted from the web page (it needs SELECT).
* The main page shows the program name and version.

<img src="docs/img/www_joy2_en.png" width="49%"> <img src="docs/img/www_pad_en.png" width="49%">
<img src="docs/img/www_kbd_en.png" width="49%"> <img src="docs/img/www_games_en.png" width="49%">
<img src="docs/img/www_wifi_en.png" width="49%"> <img src="docs/img/www_menu_portrait_en.png" width="20%">

### WiFi

* `wifi.cfg` (in `data/64Emu/` or in `64Emu/` on the SD card) or `board_config.h`: `ssid`, `password` (home router), `ap_ssid`, `ap_password` (own network).
* With a router set, the device tries for 15 s, then starts its own network **RetroBreadbox** (`http://192.168.4.1`). The network name is set by `ap_ssid` or `WIFI_AP_SSID`.
* Empty `ap_password` / `WIFI_AP_PASSWORD ""` = open network; otherwise 8–63 characters. Only 2.4 GHz networks.
* The address is printed in the log (`[wifi]`) and shown in NAVIGATION → Info. `WIFI_ENABLED 0` turns WiFi off.

### Serial console

`pio device monitor` (115200). Text typed in the monitor goes to the C64 keyboard buffer (letters, digits, Enter;
works in BASIC and programs that read keys through KERNAL) when `SERIAL_KEYBOARD` is 1 (off by default).
Every log group has its own switch in `board_config.h` (`LOG_SYS`, `LOG_FS`, `LOG_ROM`, `LOG_NAV`, `LOG_WIFI`, `LOG_STAT`,
`LOG_SCREEN` …); a commented-out switch removes that log code from the program (now off: `LOG_KBD`, `LOG_NAV`, `LOG_1541`, `LOG_SCREEN`). `[stat]` every `LOG_INTERVAL_MS` shows
frames/s, C64 speed %, LCD frames/s and free SRAM; `[ekran]` (`LOG_SCREEN`) prints the C64 text screen when it changes. Logs are also saved to `logs/device-monitor-*.log`.

## Hardware

| Function | GPIO |
|---|---|
| LCD MOSI / SCLK / MISO, `BOARD_DEVKITC` | 11 / 12 / 13 |
| LCD CS / DC / RST / backlight, `BOARD_DEVKITC` | 46 / 10 / 9 / 14 |
| LCD MOSI / SCLK / MISO, `BOARD_SECOND` | 11 / 12 / none |
| LCD CS / DC / RST / backlight, `BOARD_SECOND` | 10 / 9 / 14 / 21 |
| I2S DOUT / BCLK / LRC (DAC, e.g. MAX98357A, PCM5102A) | 4 / 5 / 6 |
| buttons UP / DOWN / LEFT / RIGHT | 1 / 2 / 39 / 40 |
| buttons A / B / SELECT / START | 16 / 18 / 41 / 7 (`BOARD_SECOND`: START 8) |
| buttons MENU / MUTE / KBD | 15 / 0 / 17 |
| SD card (SD_MMC) CLK / CMD / D0 (4-bit: D1 / D2 / D3), `BOARD_DEVKITC` | 21 / 42 / 47 (8 / 3 / 48) |
| SD card (SPI) SCLK / MOSI / MISO / CS, `BOARD_SECOND` | 7 / 38 / 13 / 3 |

`BOARD_TYPE` in `frodo/board_config.h` selects the board (now `BOARD_SECOND`); it changes the LCD, SD card and START pins.
`BOARD_SECOND` has no buttons: everything, NAVIGATION too, is controlled from the web page (**PAD**). With the SD card enabled,
the build stops with an error when a card pin is already used by the LCD, sound or a button.

Everything is set in `frodo/board_config.h`: LCD panel (`LCD_PANEL`, size, rotation, invert, BGR, SPI clock),
pins, keys for B/SELECT/START, WiFi, audio volume, language (`UI_LANGUAGE`: `LANG_PL`, `LANG_EN`, `LANG_ES`, `LANG_FR`, `LANG_DE`, `LANG_CS`), storage, logs.

## How to build and flash

Requirements: [PlatformIO](https://platformio.org/) (VS Code or CLI). The first build downloads the pioarduino
platform 55.03.35 (Arduino-ESP32 3.3.5, ESP-IDF 5.5, GCC 14, C++20) and LovyanGFX.

1. **ROMs:** copy the C64 ROM files to `data/64Emu/roms/` (see *Supported files*).
2. **Games (optional):** copy games to `data/64Emu/games/` (folders allowed). You can also upload them later from the web page.
3. **WiFi (optional):** copy `data/64Emu/wifi.cfg.example` as `data/64Emu/wifi.cfg` (not in git) and edit it:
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

**Separate PlatformIO folder (`core_dir`):** `platformio.ini` has the line
```
core_dir = ${sysenv.HOME}/.platformio-55.03.35
```
so this project keeps its platform and compiler in its own folder (about 5 GB, downloaded at the first build) instead of the shared `~/.platformio`.
ESP32 projects with different platform versions replace each other's compiler in the shared folder, and the build then stops with
`xtensa-esp32s3-elf-g++: not found`. If another project shows this error, add such a line with a different folder to the `[platformio]` section of its
`platformio.ini`. To use the shared folder again, delete the line. On Windows, where `HOME` is usually not set, use `${sysenv.USERPROFILE}`.
After changing it, reopen the project in VS Code.

**Program folder:** all files of the program are in one folder, the same on the SD card and in flash: `MAIN_DIR "/64Emu"` in `board_config.h`.
The folder in `data/` must have the same name. `MAIN_DIR ""` = root folder. A missing folder is created at boot (empty, without ROMs).

**SD card or flash:** `STORAGE_SOURCE` in `board_config.h` selects `STORAGE_SD` (set now) or `STORAGE_FLASH` (then flash the files with `uploadfs`). For the SD card format the card FAT32 and copy the
contents of `data/` to it, so the card has the folder `64Emu/` with `roms/`, `games/`, `wifi.cfg`. Its `saves/`, `screenshots/`, `frodo.cfg`, `esp32.cfg`, `web.cfg` are created by the program.
The wiring is set by `SD_BUS`: `SD_BUS_MMC` or `SD_BUS_SPI` (SCLK, MOSI, MISO, CS). SD_MMC in 1-bit mode (`SD_MMC_1BIT 1`) needs CLK, CMD, D0; 4-bit mode also D1–D3. If the card cannot be mounted, the program
falls back to LittleFS in flash (log: `[fs] ...`).

Partitions (`partitions.csv`): application 3 MB, LittleFS about 13 MB.

## License

Frodo © Christian Bauer, GNU GPL version 2 or (at your option) any later version. This port keeps the same license, full text in [COPYING](COPYING). C64 ROMs are not included.

Inspired by [c64-go](https://github.com/Schuemi/c64-go) by Schuemi, a Frodo port for ODROID-GO. No code from that project was used.

Unofficial project, not affiliated with Espressif, Commodore or the author of Frodo. Names and trademarks belong to their respective owners.
