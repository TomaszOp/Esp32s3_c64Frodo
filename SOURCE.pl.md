# Esp32s3_c64Frodo – jak działa program

[English](SOURCE.md) | **Polski**

> Dokumentacja użytkownika (funkcje, obsługiwane pliki, wgrywanie): [README.pl.md](README.pl.md)

## Katalogi

| Ścieżka | Zawartość |
|---|---|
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
`create_blank_disk()` tworzy `games/diskNN.d64` (`CreateDiskImageFile` z Frodo), sprawdza wolne miejsce i rozmiar gotowego pliku.
`tape_screen()` = magnetofon (`SetTapeButtons`, `RewindTape`, `TapePosition` z `C64.cpp`).

### WiFi i serwer WWW (`wifi_ESP32.cpp`)

* Tryb STA z `wifi.cfg` / `board_config.h` przez 15 s, inaczej AP (`C64-Frodo`, otwarta sieć przy pustym haśle). mDNS `c64.local`.
* `esp_http_server` (ESP-IDF). Strona `webpage_ESP32.h` to jeden plik HTML/JS w PROGMEM, wysyłany kawałkami; serwer
  wstawia za `%LANG%` i `%LANGJSON%` kod języka i napisy `WWW(...)` z `lang_xx.h`.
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

Każdy język to jeden plik UTF-8 `lang_xx.h` (pl, en, es, fr, de, cs) ze wszystkimi napisami: `NAV(L_ID, "tekst")` dla menu
na LCD i odpowiedzi serwera, `WWW(klucz, "tekst")` dla strony WWW. `T(L_ID)` zwraca napis w bieżącym języku.
Domyślny `UI_LANGUAGE` w `board_config.h`, zmiana w NAV, zapis jako `lang = xx` w `esp32.cfg`. Wszystkie napisy to stałe
w pamięci flash, nie zajmują SRAM (ok. 4 KB flash na język).

* `lang_ESP32.h`: lista języków (`LANG_LIST`) i napisów NAV z największą długością każdego (`LANG_STRINGS`).
  `webpage_lang_ESP32.h`: lista kluczy strony WWW (`LANG_WEB_KEYS`).
* `lang_check_ESP32.h` wczytuje jeden język i **sprawdza go w czasie kompilacji**: brak napisu, napis podany dwa razy, za
  długi na menu z 39 kolumnami, znak bez wzoru w czcionce, inne pola `%u` niż w `lang_pl.h`, `"` albo `\` w napisie WWW.
  Błąd kompilatora podaje nazwę napisu, np. `LangCheckNav<lang_texts_de, lang_texts_pl, L_EJECT_DISK>`.
* `navfont_ESP32.h`: litery ze znakami diakrytycznymi. Char ROM C64 ma tylko ASCII, więc litera jest brana z ROM-u, a znak
  dorysowany nad nią (`nav_accents`), albo litera ma własny wzór 8x8 (`nav_glyphs`: ł, ß, ď ...).
  Szerokość tekstu w NAV jest liczona w znakach, nie w bajtach (`text_width()`).
* **Nowy język:** skopiuj `lang_en.h` jako `lang_xx.h` i przetłumacz, dopisz `X(LANG_XX, xx)` w `LANG_LIST` i wiersze
  `LANG_ID` / `LANG_FILE` / `#include` w `lang_ESP32.cpp`.
* **Nowy napis:** dopisz ID z limitem w `LANG_STRINGS` (albo klucz w `LANG_WEB_KEYS`) i tekst w każdym `lang_xx.h`.

### Nośnik plików (`storage_ESP32.cpp`)

`STORAGE_SOURCE` wybiera LittleFS (`/littlefs`) albo kartę SD (`/sd`; `SD_BUS`: SD_MMC 1- albo 4-bitowo, albo SPI na SPI3). Wszystkie ścieżki są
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
| `webpage_ESP32.h`, `webpage_lang_ESP32.h` | strona WWW (PROGMEM) i lista kluczy jej napisów |
| `lang_ESP32.h`, `lang_ESP32.cpp` | lista języków i napisów, bieżący język |
| `lang_pl.h`, `lang_en.h`, `lang_es.h`, `lang_fr.h`, `lang_de.h`, `lang_cs.h` | napisy jednego języka (NAV i strona WWW) |
| `lang_check_ESP32.h` | wczytanie pliku języka, sprawdzanie w czasie kompilacji |
| `navfont_ESP32.h` | litery ze znakami diakrytycznymi dla NAV, UTF-8 |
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
| `Tape.h`, `Tape.cpp`, `CPU_emulline.h` | odczyt .tap we Frodo Lite: w oryginale działa tylko we Frodo SC (w Lite plik nie był nawet otwierany). `EmulateCycles()` po każdej instrukcji CPU, a przerwanie od impulsu taśmy jest obsługiwane od razu, nie na początku następnej linii. Nagrywania nie ma |
| `1541d64.*`, `1541gcr.*`, `IEC.*`, `C64.*` | `SyncDisks()`: sekundę po ostatnim zapisie sektora (i przy otwarciu NAV) BAM i plik .d64 są zapisywane na nośnik (`fflush` + `fsync`); oryginał robi to dopiero przy zamknięciu pliku, więc wyłączenie zasilania gubiło zapis |
| `1541d64.cpp` | `clear_bam()`: oryginał oznaczał o jeden wolny sektor na ścieżkę za dużo, przez co prawdziwy DOS 1541 (dokładna emulacja) odpowiadał na `SAVE` błędem `71, DIR ERROR` |
| usunięte | wersja cyklowa (`*_SC.cpp`, `CPU_emulcycle.h`), monitor SAM, interfejs GTK (`Prefs_gtk.h`, `Frodo.ui`), SID Catweasel, wbudowane ROM-y (`*_ROM.h`), `Makefile.am` |
| dodane | pliki `*_ESP32.*`, `board_config.h`, `sysconfig.h`, `esp32_platform.h` (tabela wyżej) |

Bez zmian (poza opisanymi wyżej): CPU, CIA, VIA, IEC, kod dyskietek/GCR/T64 1541, cartridge, REU.
Edytor ustawień Frodo (SDL/GTK) zastąpiło menu NAV.

## Testy na PC

NAV, sterowanie i wczytywanie gier były też testowane na Linuksie małym programem, który kompiluje rdzeń Frodo oraz
`nav_ESP32.cpp`, `input_ESP32.cpp`, `vkbd_ESP32.cpp` i `lang_ESP32.cpp` z zaślepkami sprzętu i zapisuje obraz LCD do PNG.
Z niego pochodzą zrzuty NAV i klawiatury LCD w `docs/img/`. Zrzuty stron WWW to prawdziwa strona wyrenderowana
w Chrome (844x390, telefon poziomo) z przykładowymi danymi.
