# Changelog

**English** | [Polski](CHANGELOG.PL.md)

> How to use the program: [README.md](README.md). Source code internals: [SOURCE.md](SOURCE.md)

## 1.0.3 – 2026-12-28

### Changed

* The program is now called **RetroBreadbox**: on the web page, in the start log and as the name of its own WiFi network. An `ap_ssid` saved in `wifi.cfg` still has priority over the new network name.

## 1.0.2 – 2026-12-28

### New

* **Text field** on the KEYBOARD web page: the sent text is typed on the C64 key by key, also many lines (e.g. a pasted BASIC program). *+ RETURN* presses RETURN at the end, RUN/STOP stops the typing.

### Changed

* **LCD keyboard** uses the full screen width: F1, F3, F5 and F7 in one column, a wider RETURN, full labels RESTORE, CTRL, STOP, SHIFT and HOME, arrows on the cursor keys.

## 1.0.1 – 2026-12-28

### Important when updating

* All files of the program are now in one folder, `64Emu/`, on the SD card and in flash. Move `roms/`, `games/`, `wifi.cfg` and the other `.cfg` files there; the old places are not searched.
* Save states of version 1.0.0 cannot be loaded.

### New

* **Game covers:** *Take screenshot* in NAVIGATION and the 📷 icon on the JOY 1, JOY 2 and PAD web pages save the game picture as a PNG in `screenshots/`, named after the full game file name. The program asks first when the game has ended and the C64 waits in BASIC.
* **Stick or d-pad** can be chosen on the JOY 1, JOY 2 and PAD web pages. The d-pad has diagonals and the finger can slide.
* **Controller settings** on the web page: directions and swap sides, saved on the device (`web.cfg`) separately for JOY 1, JOY 2 and PAD.
* `WEB_PAD_ENABLED` in `board_config.h` can hide the PAD page.
* `MAIN_DIR` in `board_config.h` sets the name of the program folder.
* The program version is shown on the main web page, in NAVIGATION → Info and in the start log.

### Changed

* Save states have the full game file name, e.g. `Great_Giana.d64_1.fss`, so `.d64`, `.t64` and `.crt` files of the same game have separate slots.
* The full screen and settings buttons on the web page are icons.
* The menu is called NAVIGATION everywhere on the web page and in the documentation.
* PlatformIO uses its own folder (`core_dir`), so projects with other platform versions no longer break the build (`xtensa-esp32s3-elf-g++: not found`).

### Fixed

* Cartridges with memory banks (e.g. Ocean, Magic Desk) continued with a wrong bank after loading a save state.
* README and SOURCE checked against the code and corrected, new screenshots.

## 1.0.0 – 2026-12-27

First version: a Commodore 64 emulator for the ESP32-S3 (16 MB flash, 8 MB PSRAM), based on Frodo 4.5 "Lite" by Christian Bauer. It runs at full C64 speed (50 frames/s PAL).

* C64 picture on an SPI LCD, SID sound over I2S, physical buttons.
* Files `.d64`, `.x64`, `.g64`, `.t64`, `.tap`, `.prg` and `.crt`, on an SD card or in flash (LittleFS).
* Menu on the LCD: games, disk directory, save states, new blank disk, datasette, settings.
* Web page over WiFi: two joysticks, gamepad, C64 keyboard, game manager with upload, WiFi settings.
* C64 keyboard on the LCD.
* User interface in Polish, English, Spanish, French, German and Czech.
* Two supported boards (`BOARD_DEVKITC`, `BOARD_SECOND`).
