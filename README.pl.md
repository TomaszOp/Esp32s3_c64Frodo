# Emulator Commodore 64 dla ESP32-S3

[English](README.md) | **Polski**

> Jak działa kod i lista zmian względem oryginalnego Frodo: [SOURCE.pl.md](SOURCE.pl.md). Lista wersji: [CHANGELOG.PL.md](CHANGELOG.PL.md)
>
> Katalogi: `frodo/` = kod emulatora dla ESP32 (kompilowany), `data/64Emu/` = ROM-y, gry i `wifi.cfg` dla LittleFS albo karty SD.

## Opis ogólny

Projekt to emulator Commodore 64 dla **ESP32-S3** (sprawdzany na ESP32-S3-DevKitC-1 **N16R8**: 16 MB flash, 8 MB PSRAM).
Bazuje na **Frodo 4.5** Christiana Bauera ([cebix/frodo4](https://github.com/cebix/frodo4), GNU GPL v2), w wersji
„Frodo Lite” (emulacja liniami rastra), która na jednym rdzeniu ESP32-S3 daje pełną prędkość C64 (50 klatek/s PAL).

Co daje:

* obraz C64 na LCD SPI (domyślnie ILI9341 320x240, każdy panel obsługiwany przez LovyanGFX), dźwięk SID przez I2S (zewnętrzny DAC),
* fizyczne przyciski (joystick + klawisze C64), **menu NAVIGATION** na LCD: gry, zapisy stanu, ustawienia,
* **stronę WWW przez WiFi** (telefon albo PC): dwa joysticki, pad, pełna klawiatura C64, menedżer gier z wgrywaniem plików, ustawienia WiFi,
* **klawiaturę C64 na ekranie LCD**,
* **okładki gier**: obraz uruchomionej gry zapisany jako PNG,
* gry i ROM-y we flash (LittleFS) **albo** na karcie SD (SD_MMC albo SPI),
* interfejs **po polsku, angielsku, hiszpańsku, francusku, niemiecku i czesku** (NAVIGATION i strona WWW).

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
| **.fss** | zapis stanu Frodo | tworzy go NAVIGATION *Zapisz stan* (4 sloty na plik gry, katalog `saves/`) |

ROM-y (wymagane, trzeba je dodać samemu): `basic*` 8192 B, `kernal*` 8192 B, `char*` 4096 B, opcjonalnie `*1541*` 16384 B
(plik jest rozpoznawany po słowie w nazwie i dokładnym rozmiarze, wielkość liter bez znaczenia). Bez ROM-u 1541 dyskietki działają przez szybką
emulację IEC; ROM 1541 jest potrzebny tylko dla .g64 i dokładnej emulacji 1541.

## Opis funkcjonalny

### Przyciski

| Przycisk (GPIO) | W grze | W NAVIGATION |
|---|---|---|
| GÓRA / DÓŁ / LEWO / PRAWO (1 / 2 / 39 / 40) | joystick | wybór / zmiana wartości, strona |
| A (16) | FIRE | OK |
| B (18) | klawisz C64 `BTN_B_KEY` (SPACE) | wstecz |
| SELECT (41) | klawisz C64 `BTN_SELECT_KEY` (F1) | usuń zapis stanu |
| START (7; `BOARD_SECOND`: 8) | klawisz C64 `BTN_START_KEY` (RETURN) | OK |
| MENU (15) | otwiera NAVIGATION | powrót do gry |
| MUTE (0, przycisk BOOT) | dźwięk wł./wył. | dźwięk wł./wył. |
| KBD (17) | pokaż / ukryj klawiaturę na LCD | – |

Przycisk zwiera pin do GND (wewnętrzny pull-up). `-1` = brak przycisku. Krzyżak może też być na 2 wejściach ADC jak w
Odroid-GO (`DPAD_MODE DPAD_ANALOG`). Joystick jest w porcie 2 (port 1 do wybrania w NAVIGATION).

### Menu NAVIGATION

MENU zatrzymuje emulację i otwiera menu na przyciemnionym obrazie gry.

![Menu główne NAVIGATION](docs/img/nav_main_pl.png)

| Opcja | Co robi |
|---|---|
| **Gry** | przeglądarka katalogu `games/` z podkatalogami i stronami (LEWO/PRAWO). Wybór pliku daje akcje opisane niżej |
| **Katalog dyskietki** | lista plików na włożonej dyskietce; wybrany startuje przez `LOAD"nazwa",8,1` + `RUN` |
| **Uruchom ponownie (autostart)** | reset i ponowny start włożonego nośnika |
| **Wysuń / zmień nośnik** | wysuń dyskietkę (stacja 8), wysuń taśmę, wyjmij cartridge (reset), wysuń wszystko i reset, zapisz stan uruchomienia, nowa pusta dyskietka, magnetofon (opis niżej) |
| **Zapisz stan** / **Wczytaj stan** | 4 sloty na plik gry (`saves/<plik gry>_<n>.fss`, np. `Great_Giana.d64_1.fss`, ok. 70 KB); SELECT usuwa slot. Aby wczytać stan po włączeniu zasilania, najpierw uruchom ten sam plik |
| **Zrób print screen** | zapisuje obraz gry jako `screenshots/<plik gry>.png` (patrz *Okładki gier*); aktywne po uruchomieniu gry |
| **Reset (BASIC)** | reset C64 do BASIC-a |
| **Ustawienia** | opis niżej |
| **Info** | wersja programu (`version_ESP32.h`), wersja Frodo, wolna SRAM/PSRAM, znalezione ROM-y, włożone nośniki, adres WiFi, przyciski |
| **Powrót do gry** | zamyka NAVIGATION (MENU robi to samo) |

<img src="docs/img/nav_games_pl.png" width="49%"> <img src="docs/img/nav_action_pl.png" width="49%">

Akcje po wyborze pliku gry:

* .d64 / .x64: *Uruchom* (`LOAD"*",8,1` + RUN), *Katalog dyskietki – wybierz plik*, *Tylko włóż do stacji* (zmiana dysku w grach wielodyskowych),
* .g64 / .t64: *Uruchom* albo *Tylko włóż do stacji*,
* .tap: *Uruchom (LOAD + PLAY na taśmie)* albo *Tylko włóż taśmę*,
* .prg: uruchamia od razu, .crt: wkłada cartridge i resetuje.

<img src="docs/img/nav_dir_pl.png" width="49%"> <img src="docs/img/nav_eject_pl.png" width="49%">
<img src="docs/img/nav_save_pl.png" width="49%"> <img src="docs/img/nav_info_pl.png" width="49%">

**Nowa pusta dyskietka (.d64)** tworzy na nośniku plików prawdziwy, sformatowany plik `games/disk01.d64` (potem `disk02.d64` …,
pierwszy wolny numer, istniejące pliki nie są nadpisywane) i od razu wkłada go do stacji 8, bez resetu gry. `SAVE"NAZWA",8` i wyniki gier
trafiają do tego pliku. Po zapisie odczekaj około 2 sekundy przed wyłączeniem zasilania.

**Magnetofon** steruje włożoną taśmą .tap: *PLAY* (wciska PLAY i wraca do gry), *STOP*, *Przewiń na początek*; pokazuje pozycję taśmy w %.
Używaj po *Tylko włóż taśmę* i `LOAD`, gdy C64 pisze `PRESS PLAY ON TAPE`. Nagrywania na taśmę nie ma.

<img src="docs/img/nav_newdisk_pl.png" width="49%"> <img src="docs/img/nav_tape_pl.png" width="49%">

**Ustawienia** (LEWO/PRAWO albo A zmienia wartość):

![Ustawienia NAVIGATION](docs/img/nav_settings_pl.png)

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
| Język / Language | Polski / English / Español / Français / Deutsch / Čeština (NAVIGATION i strona WWW; otwartą stronę trzeba odświeżyć) |
| Zapisz ustawienia teraz | zapisuje `frodo.cfg` i `esp32.cfg` (zapis jest też przy zamknięciu NAVIGATION) |

Włożenie ani wysunięcie nośnika (dyskietka, taśma, cartridge) nie jest zapisywane. **Wysuń / zmień nośnik → Zapisz stan
uruchomienia** zapisuje włożone teraz nośniki do `frodo.cfg`; po włączeniu zasilania są wkładane ponownie (cartridge od razu
startuje). Zapis ustawień zostawia nośniki zapisane ostatnio. Żeby startować bez nośników: wysuń wszystko i wybierz Zapisz
stan uruchomienia. Plik `.prg` nigdy nie jest przywracany (jest wczytywany do RAM, to nie nośnik).

### Okładki gier (print screen)

*NAVIGATION → Zrób print screen* albo ikona 📷 na górze stron JOY 1, JOY 2 i PAD zapisuje obraz gry bez menu i bez klawiatury
LCD: `games/Great_Giana.d64` → `screenshots/Great_Giana.d64.png` (PNG 320x240, 16 kolorów, kilka KB, podfoldery takie same
jak w `games/`). Jeden obrazek na grę, nowy zastępuje stary. Strona WWW pokazuje tylko napis „Zapisano”.

Nazwa to plik uruchomiony ostatnio z NAVIGATION albo ze strony WWW. Program wczytany ręcznie przez `LOAD` nie jest rozpoznawany, a dyskietka
z kilkoma grami ma jedną okładkę. Gdy gra się skończyła i C64 czeka w BASIC-u, program pyta przed zapisem.

### Klawiatura na ekranie (LCD)

Otwiera ją przycisk KBD albo strona WWW (*⌨ KLAWIATURA* na stronach PAD / JOY). Działa tylko w trakcie gry (nie w NAVIGATION).

![Klawiatura LCD](docs/img/lcd_keyboard_pl.png)

* krzyżak (albo joystick ze strony) przesuwa żółty kursor, **A / FIRE** naciska klawisz (zielony, gdy wciśnięty),
* SHIFT, C= i CTRL są zatrzaskiwane (szare) i działają z następnym klawiszem,
* klawisze specjalne: HOME, DEL, RETURN, RUN/STOP (STOP), RESTORE, kursory (↑↓ = dół, ←→ = prawo; z SHIFT = góra, lewo), F1–F7 w kolumnie po prawej,
* **B** zamyka klawiaturę (KBD też). Gdy klawiatura jest widoczna, joystick nie trafia do C64.

### Strona WWW (WiFi)

Otwórz `http://<adres urządzenia>` albo `http://c64.local`. Najwygodniej z telefonem trzymanym poziomo. Wszystkie przyciski
idą przez WebSocket i działają dokładnie jak fizyczne przyciski (także w NAVIGATION). Po zerwaniu połączenia wszystko jest puszczane (joystick najpóźniej po 1,5 s).

![Menu strony WWW](docs/img/www_menu_pl.png)

| Strona | Co robi |
|---|---|
| **JOY 1 / JOY 2** | dotykowy joystick (8 kierunków) i FIRE dla portu 1 / 2, do tego **SPACJA** (w NAVIGATION działa jak B = wstecz), **NAVIGATION** (otwiera menu) i **⌨ KLAWIATURA** (klawiatura na LCD wł./wył.). Na PC: strzałki, Spacja/Ctrl = FIRE |
| **PAD** | przyciski urządzenia: krzyżak, A, B, SELECT, START, NAVIGATION (= MENU), MUTE, ⌨ KLAWIATURA. Na PC: strzałki, Ctrl/Spacja = A, X = B, Tab = SELECT, Enter = START, Esc = MENU, M = MUTE |
| **KLAWIATURA** | pełna klawiatura C64 (SHIFT, C=, CTRL zatrzaskiwane, RESTORE, klawisze F, *⌨ LCD* włącza klawiaturę na LCD) i pole tekstowe, którego treść jest wpisywana w C64 |
| **GRY** | lista `games/` z folderami, ▶ uruchom, usuń, wgrywanie plików z przeglądarki, wolne miejsce i nośnik (SD / flash) |
| **⚙ WIFI** | tryb (własna sieć albo router domowy), nazwa sieci, hasło, zapisz, restart |

Na górze stron JOY 1, JOY 2 i PAD są skróty JOY1 / JOY2 / PAD / KLAWIATURA, ikona ustawień ⚙ i ikona pełnego ekranu (inna, gdy pełny ekran jest włączony).

* **ANALOG / KRZYŻAK** przełącza gałkę i krzyżak (przycisk pokazuje, na co zmieni). Oba dają 8 kierunków;
  na krzyżaku rogi to skosy, a palec można przesuwać bez odrywania.
* **⚙ ustawienia** otwiera ustawienia kontrolera, który jest na ekranie: kierunki (gałka albo krzyżak) i zamiana stron. Działają od razu;
  **Zapamiętaj** zapisuje je na urządzeniu w `web.cfg`, osobno dla JOY 1, JOY 2 i PAD, wspólnie dla wszystkich telefonów.
* **Pole tekstowe** na stronie KLAWIATURA: **Wyślij** (albo Enter) wpisuje tekst w C64 klawisz po klawiszu, ok. 10 znaków na sekundę, do 4000 znaków.
  RETURN na końcu jest naciskany tylko przy zaznaczonym *+ RETURN* (przeglądarka to pamięta). Wklejony tekst może mieć wiele linii (Shift+Enter = nowa linia),
  koniec linii to RETURN, więc można wkleić program w BASIC-u. Wielkość liter jest zachowana tylko w trybie małych liter C64 (C= + SHIFT), w zwykłym
  trybie wszystkie litery są wielkie. Polskie litery tracą ogonki (ą → a), a znaki, których C64 nie ma, są pomijane z komunikatem. **RUN/STOP** na tej stronie przerywa wpisywanie.
  Podczas `LOAD` C64 nie czyta klawiatury, więc tekst wysłany w tym czasie zginie.
* `WEB_PAD_ENABLED 0` w `board_config.h` ukrywa stronę PAD. Wtedy ze strony WWW nie da się usunąć zapisu stanu (potrzebny jest SELECT).
* Strona główna pokazuje nazwę i wersję programu.

<img src="docs/img/www_joy2_pl.png" width="49%"> <img src="docs/img/www_pad_pl.png" width="49%">
<img src="docs/img/www_kbd_pl.png" width="49%"> <img src="docs/img/www_games_pl.png" width="49%">
<img src="docs/img/www_wifi_pl.png" width="49%"> <img src="docs/img/www_menu_portrait_pl.png" width="20%">

### WiFi

* `wifi.cfg` (w `data/64Emu/` albo w `64Emu/` na karcie SD) lub `board_config.h`: `ssid`, `password` (router domowy), `ap_ssid`, `ap_password` (własna sieć).
* Gdy router jest ustawiony, urządzenie próbuje 15 s, potem tworzy własną sieć **RetroBreadbox** (`http://192.168.4.1`). Nazwę sieci ustawia `ap_ssid` albo `WIFI_AP_SSID`.
* Puste `ap_password` / `WIFI_AP_PASSWORD ""` = sieć otwarta; inaczej 8–63 znaki. Tylko sieci 2.4 GHz.
* Adres jest w logu (`[wifi]`) i w NAVIGATION → Info. `WIFI_ENABLED 0` wyłącza WiFi.

### Konsola (port szeregowy)

`pio device monitor` (115200). Tekst wpisany w monitorze trafia do bufora klawiatury C64 (litery, cyfry, Enter; działa
w BASIC-u i programach czytających klawisze przez KERNAL), gdy `SERIAL_KEYBOARD` ma wartość 1 (domyślnie wyłączone).
Każda grupa logów ma swój przełącznik w `board_config.h` (`LOG_SYS`, `LOG_FS`, `LOG_ROM`, `LOG_NAV`, `LOG_WIFI`, `LOG_STAT`,
`LOG_SCREEN` …); zakomentowany przełącznik usuwa kod tych logów z programu (teraz wyłączone: `LOG_KBD`, `LOG_NAV`, `LOG_1541`, `LOG_SCREEN`). `[stat]` co `LOG_INTERVAL_MS` pokazuje klatki/s,
prędkość C64 w %, klatki LCD/s i wolną SRAM; `[ekran]` (`LOG_SCREEN`) wypisuje tekst z ekranu C64, gdy się zmieni. Logi zapisują się też do `logs/device-monitor-*.log`.

## Sprzęt

| Funkcja | GPIO |
|---|---|
| LCD MOSI / SCLK / MISO, `BOARD_DEVKITC` | 11 / 12 / 13 |
| LCD CS / DC / RST / podświetlenie, `BOARD_DEVKITC` | 46 / 10 / 9 / 14 |
| LCD MOSI / SCLK / MISO, `BOARD_SECOND` | 11 / 12 / brak |
| LCD CS / DC / RST / podświetlenie, `BOARD_SECOND` | 10 / 9 / 14 / 21 |
| I2S DOUT / BCLK / LRC (DAC, np. MAX98357A, PCM5102A) | 4 / 5 / 6 |
| przyciski GÓRA / DÓŁ / LEWO / PRAWO | 1 / 2 / 39 / 40 |
| przyciski A / B / SELECT / START | 16 / 18 / 41 / 7 (`BOARD_SECOND`: START 8) |
| przyciski MENU / MUTE / KBD | 15 / 0 / 17 |
| karta SD (SD_MMC) CLK / CMD / D0 (4-bit: D1 / D2 / D3), `BOARD_DEVKITC` | 21 / 42 / 47 (8 / 3 / 48) |
| karta SD (SPI) SCLK / MOSI / MISO / CS, `BOARD_SECOND` | 7 / 38 / 13 / 3 |

Płytkę wybiera `BOARD_TYPE` w `frodo/board_config.h` (teraz `BOARD_SECOND`); zmienia piny LCD, karty SD i przycisku START.
`BOARD_SECOND` nie ma przycisków: wszystkim, także NAVIGATION, steruje się ze strony WWW (**PAD**). Przy włączonej karcie SD
kompilacja zatrzyma się z błędem, gdy pin karty jest już zajęty przez LCD, dźwięk albo przycisk.

Wszystko ustawia się w `frodo/board_config.h`: panel LCD (`LCD_PANEL`, rozmiar, obrót, inwersja, BGR, zegar SPI),
piny, klawisze dla B/SELECT/START, WiFi, głośność, język (`UI_LANGUAGE`: `LANG_PL`, `LANG_EN`, `LANG_ES`, `LANG_FR`, `LANG_DE`, `LANG_CS`), nośnik plików, logi.

## Jak zbudować i wgrać

Potrzebny [PlatformIO](https://platformio.org/) (VS Code albo CLI). Pierwsza kompilacja pobiera platformę pioarduino
55.03.35 (Arduino-ESP32 3.3.5, ESP-IDF 5.5, GCC 14, C++20) i LovyanGFX.

1. **ROM-y:** skopiuj pliki ROM C64 do `data/64Emu/roms/` (patrz *Obsługiwane pliki*).
2. **Gry (opcjonalnie):** skopiuj gry do `data/64Emu/games/` (mogą być podkatalogi). Można je też wgrać później ze strony WWW.
3. **WiFi (opcjonalnie):** skopiuj `data/64Emu/wifi.cfg.example` jako `data/64Emu/wifi.cfg` (nie trafia do git) i popraw:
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

**Osobny katalog PlatformIO (`core_dir`):** w `platformio.ini` jest linia
```
core_dir = ${sysenv.HOME}/.platformio-55.03.35
```
dzięki której projekt trzyma platformę i kompilator we własnym katalogu (około 5 GB, pobierane przy pierwszej kompilacji), a nie we wspólnym `~/.platformio`.
Projekty ESP32 z różnymi wersjami platformy podmieniają sobie kompilator we wspólnym katalogu i kompilacja przerywa się błędem
`xtensa-esp32s3-elf-g++: not found`. Jeśli ten błąd pokaże inny projekt, dodaj taką linię z innym katalogiem do sekcji `[platformio]` w jego
`platformio.ini`. Aby wrócić do wspólnego katalogu, usuń tę linię. W Windows, gdzie zwykle nie ma zmiennej `HOME`, użyj `${sysenv.USERPROFILE}`.
Po zmianie otwórz projekt w VS Code ponownie.

**Katalog programu:** wszystkie pliki programu są w jednym katalogu, takim samym na karcie SD i we flash: `MAIN_DIR "/64Emu"` w `board_config.h`.
Katalog w `data/` musi mieć tę samą nazwę. `MAIN_DIR ""` = katalog główny. Brakujący katalog program tworzy przy starcie (pusty, bez ROM-ów).

**Karta SD albo flash:** `STORAGE_SOURCE` w `board_config.h` wybiera `STORAGE_SD` (tak jest teraz) albo `STORAGE_FLASH` (wtedy wgraj pliki przez `uploadfs`). Dla karty SD sformatuj kartę w FAT32 i skopiuj na nią
zawartość `data/`, żeby na karcie był katalog `64Emu/`, a w nim `roms/`, `games/`, `wifi.cfg`. Katalogi i pliki `saves/`, `screenshots/`, `frodo.cfg`, `esp32.cfg`, `web.cfg` program utworzy sam.
Sposób podłączenia ustawia `SD_BUS`: `SD_BUS_MMC` albo `SD_BUS_SPI` (SCLK, MOSI, MISO, CS). SD_MMC w trybie 1-bitowym (`SD_MMC_1BIT 1`) potrzebuje CLK, CMD, D0; 4-bitowy także D1–D3. Gdy karty nie da się zamontować, program
używa LittleFS z flash (w logu: `[fs] ...`).

Partycje (`partitions.csv`): program 3 MB, LittleFS ok. 13 MB.

## Licencja

Frodo © Christian Bauer, GNU GPL w wersji 2 lub (według wyboru) dowolnej nowszej. Ten port ma tę samą licencję, pełny tekst: [COPYING](COPYING). ROM-y C64 nie są dołączone.

Inspiracja: [c64-go](https://github.com/Schuemi/c64-go) (Schuemi), port Frodo na ODROID-GO. Kod z tego projektu nie został użyty.

Nieoficjalny projekt, niepowiązany z Espressif, Commodore ani autorem Frodo. Nazwy i znaki towarowe należą do ich właścicieli.
