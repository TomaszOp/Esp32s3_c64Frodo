PL: Zawartosc tego katalogu skopiuj na karte SD (do katalogu glownego) albo wgraj do flash:
      pio run -t uploadfs      UWAGA: kasuje zapisy i ustawienia we flash
    Nazwa katalogu "64Emu" musi byc taka sama jak MAIN_DIR w frodo/board_config.h:
      #define MAIN_DIR "/64Emu"
    Gdy zmienisz MAIN_DIR, zmien tez nazwe katalogu tutaj i na karcie SD.
    MAIN_DIR "" = bez katalogu: roms, games i wifi.cfg leza bezposrednio w data/ i w katalogu glownym karty.

EN: Copy the contents of this folder to the SD card (root folder) or write it to flash:
      pio run -t uploadfs      WARNING: erases save states and settings in flash
    The folder name "64Emu" must be the same as MAIN_DIR in frodo/board_config.h:
      #define MAIN_DIR "/64Emu"
    When you change MAIN_DIR, rename the folder here and on the SD card too.
    MAIN_DIR "" = no folder: roms, games and wifi.cfg are directly in data/ and in the root of the card.
