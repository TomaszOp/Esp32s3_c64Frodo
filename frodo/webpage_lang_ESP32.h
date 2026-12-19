/*
 *  webpage_lang_ESP32.h - napisy strony WWW w wersji PL i EN (zasoby w pamieci flash)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Serwer (wifi_ESP32.cpp) wstawia w strone w miejsce %LANGJSON% tekst w jezyku
 *  ustawionym w NAV (Ustawienia -> Jezyk), a %LANG% zamienia na "pl" / "en".
 *  W HTML element z data-t="klucz" dostaje napis L.klucz, w JavaScript t('klucz').
 *  Oba slowniki musza miec te same klucze. Format: obiekt JSON (UTF-8).
 */

#ifndef WEBPAGE_LANG_ESP32_H
#define WEBPAGE_LANG_ESP32_H

#include <pgmspace.h>

static const char WEB_LANG_PL[] PROGMEM = R"JSON({
"swap":"&#8644; zamień strony",
"fs":"&#9974; pełny ekran",
"fsExit":"&#9974; zamknij pełny ekran",
"hint":"Obróć telefon poziomo",
"games":"GRY",
"kbd":"KLAWIATURA",
"kbHelp":"SHIFT, C=, CTRL: dotknij, działają z następnym klawiszem. &#9000; LCD = klawiatura na ekranie urządzenia.",
"vkBtn":"&#9000; KLAWIATURA",
"menuHelp":"Joy 1 = port 1, Joy 2 = port 2 (większość gier), Pad = przyciski urządzenia (MENU otwiera NAV, &#9000; KLAWIATURA = klawiatura na LCD), Gry = pliki gier, Klawiatura = klawiatura C64.<br>Najwygodniej z telefonem trzymanym poziomo. Joy 1 / Joy 2 sterują też menu NAV (FIRE = A, SPACJA = B wstecz).",
"navSmall":"menu",
"space":"SPACJA",
"spaceSmall":"w NAV = B",
"gUp":"&#8593; wyżej",
"gRef":"&#8635; odśwież",
"gAdd":"&#8679; Wgraj pliki",
"gHelp":"Gry na urządzeniu: folder games (.d64 .g64 .x64 .t64 .prg .crt .tap). Dotknij folderu, żeby go otworzyć. &#9654; uruchamia grę.",
"gLoading":"Wczytuję...",
"gFree":"Wolne miejsce: ",
"gOf":" z ",
"gEmpty":"Brak plików",
"gFolder":"folder",
"gDel":"Usuń",
"gListErr":"Nie mogę wczytać listy: ",
"gRunning":"Uruchamiam: ",
"gErr":"Błąd: ",
"gDelAsk":"Usunąć ",
"gDelDir":"folder (musi być pusty)",
"gDelFile":"plik",
"gDeleted":"Usunięto: ",
"gBroken":"zerwane połączenie",
"gUploading":"Wgrywam ",
"gUploaded":"Wgrano plików: ",
"gUpErr":"Błąd wgrywania",
"wMode":"Tryb",
"wModeAp":"Własna sieć (ESP32 tworzy punkt dostępowy)",
"wModeSta":"Połącz z routerem (sieć domowa)",
"wSsid":"Nazwa sieci (SSID)",
"wPass":"Hasło <small>(puste = sieć otwarta, inaczej 8-63 znaki)</small>",
"wShow":"pokaż hasło",
"wSave":"Zapisz",
"wRestart":"Restart",
"wHelp":"Zmiany działają po restarcie urządzenia. Gdy połączenie z routerem się nie uda (15 s), urządzenie tworzy własną sieć. ESP32 obsługuje tylko sieci 2.4 GHz.",
"wLoading":"Wczytuję...",
"wLoadErr":"Nie mogę wczytać ustawień",
"wNow":"Teraz: ",
"wSsidLen":"Nazwa sieci musi mieć od 1 do 32 znaków",
"wPassLen":"Hasło musi mieć co najmniej 8 znaków albo być puste",
"wSaving":"Zapisuję...",
"wSaved":"Zapisano. Zrestartuj urządzenie, żeby zmiany zadziałały.",
"wConnErr":"Błąd połączenia",
"wRestartAsk":"Zrestartować urządzenie teraz? Niezapisany stan gry zostanie utracony.",
"wRestarting":"Restart... Połącz się z nową siecią i otwórz tę stronę ponownie."
})JSON";

static const char WEB_LANG_EN[] PROGMEM = R"JSON({
"swap":"&#8644; swap sides",
"fs":"&#9974; full screen",
"fsExit":"&#9974; exit full screen",
"hint":"Turn the phone sideways",
"games":"GAMES",
"kbd":"KEYBOARD",
"kbHelp":"SHIFT, C=, CTRL: tap, they apply to the next key. &#9000; LCD = keyboard on the device screen.",
"vkBtn":"&#9000; KEYBOARD",
"menuHelp":"Joy 1 = port 1, Joy 2 = port 2 (most games), Pad = device buttons (MENU opens NAV, &#9000; KEYBOARD = keyboard on the LCD), Games = game files, Keyboard = C64 keyboard.<br>Best with the phone held sideways. Joy 1 / Joy 2 also control the NAV menu (FIRE = A, SPACE = B back).",
"navSmall":"menu",
"space":"SPACE",
"spaceSmall":"in NAV = B",
"gUp":"&#8593; up",
"gRef":"&#8635; refresh",
"gAdd":"&#8679; Upload files",
"gHelp":"Games on the device: folder games (.d64 .g64 .x64 .t64 .prg .crt .tap). Tap a folder to open it. &#9654; starts a game.",
"gLoading":"Loading...",
"gFree":"Free space: ",
"gOf":" of ",
"gEmpty":"No files",
"gFolder":"folder",
"gDel":"Delete",
"gListErr":"Cannot load the list: ",
"gRunning":"Starting: ",
"gErr":"Error: ",
"gDelAsk":"Delete ",
"gDelDir":"folder (must be empty)",
"gDelFile":"file",
"gDeleted":"Deleted: ",
"gBroken":"connection lost",
"gUploading":"Uploading ",
"gUploaded":"Files uploaded: ",
"gUpErr":"Upload error",
"wMode":"Mode",
"wModeAp":"Own network (ESP32 creates an access point)",
"wModeSta":"Connect to a router (home network)",
"wSsid":"Network name (SSID)",
"wPass":"Password <small>(empty = open network, otherwise 8-63 characters)</small>",
"wShow":"show password",
"wSave":"Save",
"wRestart":"Restart",
"wHelp":"Changes work after the device restarts. If the router connection fails (15 s), the device creates its own network. ESP32 supports 2.4 GHz networks only.",
"wLoading":"Loading...",
"wLoadErr":"Cannot load the settings",
"wNow":"Now: ",
"wSsidLen":"Network name must have 1 to 32 characters",
"wPassLen":"Password must have at least 8 characters or be empty",
"wSaving":"Saving...",
"wSaved":"Saved. Restart the device to apply the changes.",
"wConnErr":"Connection error",
"wRestartAsk":"Restart the device now? Unsaved game state will be lost.",
"wRestarting":"Restarting... Connect to the new network and open this page again."
})JSON";

#endif // WEBPAGE_LANG_ESP32_H
