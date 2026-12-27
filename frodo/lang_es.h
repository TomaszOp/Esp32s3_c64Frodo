/*
 *  lang_es.h - jezyk: hiszpanski / Spanish (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("es", "Español")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "sí")
NAV(L_NO,              "no")
NAV(L_EMPTY,           "(vacío)")
NAV(L_LIST_HELP,       "A/START=OK  B=volver  MENU=juego")
NAV(L_TEXT_HELP,       "A/B=volver  MENU=juego")
NAV(L_SAVED,           "Guardado")
NAV(L_ERROR,           "Error: ")
NAV(L_MISSING,         "FALTA")
NAV(L_DISK,            "Disco: ")
NAV(L_TAPE,            "Cinta: ")
NAV(L_CART,            "Cart.: ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Juegos")
NAV(L_M_DIR,           "Directorio del disco")
NAV(L_M_RESTART,       "Reiniciar (autoarranque)")
NAV(L_M_EJECT,         "Expulsar / cambiar soporte")
NAV(L_M_SAVE,          "Guardar estado")
NAV(L_M_LOAD,          "Cargar estado")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Ajustes")
NAV(L_M_INFO,          "Info")
NAV(L_M_BACK,          "Volver al juego")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=elegir  B=volver  </>=página")
NAV(L_NO_GAMES1,       "No hay juegos. Cópialos en data/games")
NAV(L_NO_GAMES2,       "y ejecuta: pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "%u archivos, %u carpetas")
NAV(L_RUN_TAPE,        "Ejecutar (LOAD + PLAY en la cinta)")
NAV(L_RUN_DISK,        "Ejecutar (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Directorio - elegir un archivo")
NAV(L_INSERT_TAPE,     "Solo insertar la cinta")
NAV(L_INSERT_DISK,     "Solo insertar (cambio de disco)")
NAV(L_DIR,             "Directorio")
NAV(L_DIR_ERR,         "No se puede leer el directorio:")
NAV(L_DIR_PICK,        "  - elige un archivo")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Juego: ")
NAV(L_SAVE_HELP,       "A=guardar  SELECT=borrar  B=volver")
NAV(L_LOAD_HELP,       "A=cargar  SELECT=borrar  B=volver")
NAV(L_SLOT,            "Ranura ")
NAV(L_SLOT_USED,       "guardada")
NAV(L_SLOT_FREE,       "vacía")
NAV(L_SLOT_DELETED,    " borrada")
NAV(L_SAVING,          "Guardando...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Expulsar / quitar")
NAV(L_EJECT_DISK,      "Expulsar disco")
NAV(L_EJECT_TAPE,      "Expulsar cinta")
NAV(L_EJECT_CART,      "Quitar cartucho (reset)")
NAV(L_EJECT_ALL,       "Expulsar todo y reset")
NAV(L_EJECT_SAVE,      "Guardar estado de arranque")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "Nuevo disco vacío (.d64)")
NAV(L_NEW_CREATING,    "Creando el disco...")
NAV(L_NEW_DONE,        "En la unidad 8: ")
NAV(L_NEW_NO_SPACE,    "No hay espacio suficiente")
NAV(L_NEW_ERR,         "No se puede crear el disco")
NAV(L_TAPE_DECK,       "Datasette")
NAV(L_TAPE_PLAY,       "PLAY (y volver al juego)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Rebobinar al principio")
NAV(L_TAPE_POS,        "Posición: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=cambiar  A=cambiar/OK  B=volver")
NAV(L_SET_VOLUME,      "Volumen")
NAV(L_SET_MUTE,        "Silencio (MUTE)")
NAV(L_SET_JOY,         "Joystick en el puerto")
NAV(L_SET_1541,        "Emulación exacta 1541")
NAV(L_NO_ROM,          "sin ROM")
NAV(L_SET_SID,         "Chip SID")
NAV(L_SID_OFF,         "apagado")
NAV(L_SET_PALETTE,     "Paleta de colores")
NAV(L_SET_BRIGHT,      "Brillo del LCD")
NAV(L_SET_SPEED,       "Velocidad")
NAV(L_SET_FASTRESET,   "Reset rápido")
NAV(L_SET_LANG,        "Idioma / Language")
NAV(L_SET_SAVE,        "Guardar ajustes ahora")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u KB, PSRAM %u KB libres")
NAV(L_INFO_ON,         " en ESP32-S3")
NAV(L_INFO_BUTTONS,    "Botones: A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=sonido")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "iniciando...")
NAV(L_WIFI_ERR,        "error de inicio")
NAV(L_WIFI_AP_ERR,     "error de AP")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "carpeta no válida")
NAV(L_W_NO_DIR,        "la carpeta no existe")
NAV(L_W_BAD_FILE,      "nombre o tipo de archivo no válido (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "no hay espacio suficiente en LittleFS")
NAV(L_W_CREATE_ERR,    "no se puede crear el archivo")
NAV(L_W_WRITE_ERR,     "error de escritura")
NAV(L_W_BAD_NAME,      "nombre no válido")
NAV(L_W_NO_FILE,       "el archivo no existe")
NAV(L_W_DIR_NOT_EMPTY, "la carpeta no está vacía")
NAV(L_W_DEL_ERR,       "no se puede eliminar")
NAV(L_W_TOO_MUCH,      "demasiados datos")
NAV(L_W_SSID_LEN,      "El nombre de la red debe tener de 1 a 32 caracteres")
NAV(L_W_PASS_LEN,      "La contraseña debe tener de 8 a 63 caracteres o estar vacía")
NAV(L_W_CFG_ERR,       "No se puede guardar wifi.cfg")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; cambiar lados")
WWW(fs,          "&#9974; pantalla completa")
WWW(fsExit,      "&#9974; salir")
WWW(hint,        "Gira el teléfono en horizontal")
WWW(games,       "JUEGOS")
WWW(kbd,         "TECLADO")
WWW(kbHelp,      "SHIFT, C=, CTRL: toca, se aplican a la tecla siguiente. &#9000; LCD = teclado en la pantalla del dispositivo.")
WWW(vkBtn,       "&#9000; TECLADO")
WWW(menuHelp,    "Joy 1 = puerto 1, Joy 2 = puerto 2 (la mayoría de los juegos), Pad = botones del dispositivo (NAVIGATION abre el menú, &#9000; TECLADO = teclado en el LCD), Juegos = archivos de juegos, Teclado = teclado del C64.<br>Lo más cómodo es el teléfono en horizontal. Joy 1 / Joy 2 también controlan el menú NAV (FIRE = A, ESPACIO = B volver).")
WWW(navSmall,    "menú")
WWW(space,       "ESPACIO")
WWW(spaceSmall,  "en NAV = B")
WWW(gUp,         "&#8593; subir")
WWW(gRef,        "&#8635; actualizar")
WWW(gAdd,        "&#8679; Subir archivos")
WWW(gHelp,       "Juegos en el dispositivo: carpeta games (.d64 .g64 .x64 .t64 .prg .crt .tap). Toca una carpeta para abrirla. &#9654; inicia el juego.")
WWW(gLoading,    "Cargando...")
WWW(gFree,       "Espacio libre: ")
WWW(gOf,         " de ")
WWW(gEmpty,      "No hay archivos")
WWW(gFolder,     "carpeta")
WWW(gDel,        "Eliminar")
WWW(gListErr,    "No se puede cargar la lista: ")
WWW(gRunning,    "Iniciando: ")
WWW(gErr,        "Error: ")
WWW(gDelAsk,     "Eliminar ")
WWW(gDelDir,     "carpeta (debe estar vacía)")
WWW(gDelFile,    "archivo")
WWW(gDeleted,    "Eliminado: ")
WWW(gBroken,     "conexión perdida")
WWW(gUploading,  "Subiendo ")
WWW(gUploaded,   "Archivos subidos: ")
WWW(gUpErr,      "Error al subir")
WWW(wMode,       "Modo")
WWW(wModeAp,     "Red propia (el ESP32 crea un punto de acceso)")
WWW(wModeSta,    "Conectar a un router (red doméstica)")
WWW(wSsid,       "Nombre de la red (SSID)")
WWW(wPass,       "Contraseña <small>(vacía = red abierta, si no 8-63 caracteres)</small>")
WWW(wShow,       "mostrar contraseña")
WWW(wSave,       "Guardar")
WWW(wRestart,    "Reiniciar")
WWW(wHelp,       "Los cambios se aplican al reiniciar el dispositivo. Si falla la conexión con el router (15 s), el dispositivo crea su propia red. El ESP32 solo admite redes de 2.4 GHz.")
WWW(wLoading,    "Cargando...")
WWW(wLoadErr,    "No se pueden cargar los ajustes")
WWW(wNow,        "Ahora: ")
WWW(wSsidLen,    "El nombre de la red debe tener de 1 a 32 caracteres")
WWW(wPassLen,    "La contraseña debe tener al menos 8 caracteres o estar vacía")
WWW(wSaving,     "Guardando...")
WWW(wSaved,      "Guardado. Reinicia el dispositivo para aplicar los cambios.")
WWW(wConnErr,    "Error de conexión")
WWW(wRestartAsk, "¿Reiniciar el dispositivo ahora? Se perderá el estado del juego no guardado.")
WWW(wRestarting, "Reiniciando... Conéctate a la nueva red y vuelve a abrir esta página.")
