/*
 *  lang_fr.h - jezyk: francuski / French (plik UTF-8)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Same teksty: wczytuje je lang_ESP32.cpp przez lang_check_ESP32.h (opis: lang_ESP32.h).
 */

LANGUAGE("fr", "Français")

/*
 *  Menu NAV na LCD i odpowiedzi serwera WWW (L_W_*). Limity dlugosci: lang_ESP32.h
 */


// ---- ogolne ----
NAV(L_YES,             "oui")
NAV(L_NO,              "non")
NAV(L_EMPTY,           "(vide)")
NAV(L_LIST_HELP,       "A/START=OK  B=retour  MENU=jeu")
NAV(L_TEXT_HELP,       "A/B=retour  MENU=jeu")
NAV(L_SAVED,           "Enregistré")
NAV(L_ERROR,           "Erreur : ")
NAV(L_MISSING,         "ABSENTE")
NAV(L_DISK,            "Disq.: ")
NAV(L_TAPE,            "Cass.: ")
NAV(L_CART,            "Cart.: ")

// ---- menu glowne ----
NAV(L_M_GAMES,         "Jeux")
NAV(L_M_DIR,           "Contenu de la disquette")
NAV(L_M_RESTART,       "Relancer (démarrage auto)")
NAV(L_M_EJECT,         "Éjecter / changer de support")
NAV(L_M_SAVE,          "Enregistrer l'état")
NAV(L_M_LOAD,          "Charger l'état")
NAV(L_M_RESET,         "Reset (BASIC)")
NAV(L_M_SETTINGS,      "Réglages")
NAV(L_M_INFO,          "Infos")
NAV(L_M_BACK,          "Retour au jeu")

// ---- gry i katalog ----
NAV(L_GAMES_HELP,      "A=choisir  B=retour  </>=page")
NAV(L_NO_GAMES1,       "Aucun jeu. Copiez-les dans data/games")
NAV(L_NO_GAMES2,       "puis lancez : pio run -t uploadfs")
NAV(L_GAMES_COUNT,     "%u fichiers, %u dossiers")
NAV(L_RUN_TAPE,        "Lancer (LOAD + PLAY sur cassette)")
NAV(L_RUN_DISK,        "Lancer (LOAD\"*\",8,1 + RUN)")
NAV(L_PICK_FILE,       "Contenu - choisir un fichier")
NAV(L_INSERT_TAPE,     "Insérer seulement la cassette")
NAV(L_INSERT_DISK,     "Insérer (changement de disquette)")
NAV(L_DIR,             "Contenu")
NAV(L_DIR_ERR,         "Lecture du contenu impossible :")
NAV(L_DIR_PICK,        "  - choisir fichier")

// ---- zapis / odczyt stanu ----
NAV(L_GAME,            "Jeu : ")
NAV(L_SAVE_HELP,       "A=sauver  SELECT=effacer  B=retour")
NAV(L_LOAD_HELP,       "A=charger  SELECT=effacer  B=retour")
NAV(L_SLOT,            "Slot ")
NAV(L_SLOT_USED,       "enregistré")
NAV(L_SLOT_FREE,       "vide")
NAV(L_SLOT_DELETED,    " effacé")
NAV(L_SAVING,          "Enregistrement...")

// ---- wysuwanie ----
NAV(L_EJECT_TITLE,     "Éjecter / retirer")
NAV(L_EJECT_DISK,      "Éjecter la disquette")
NAV(L_EJECT_TAPE,      "Éjecter la cassette")
NAV(L_EJECT_CART,      "Retirer cartouche (rst)")
NAV(L_EJECT_ALL,       "Tout éjecter et reset")
NAV(L_EJECT_SAVE,      "Enregistrer l'état de démarrage")

// ---- nowa dyskietka, magnetofon ----
NAV(L_NEW_DISK,        "Nouvelle disquette vide (.d64)")
NAV(L_NEW_CREATING,    "Création de la disquette...")
NAV(L_NEW_DONE,        "Dans le lecteur 8: ")
NAV(L_NEW_NO_SPACE,    "Espace libre insuffisant")
NAV(L_NEW_ERR,         "Impossible de créer la disquette")
NAV(L_TAPE_DECK,       "Datassette")
NAV(L_TAPE_PLAY,       "PLAY (et retour au jeu)")
NAV(L_TAPE_STOP,       "STOP")
NAV(L_TAPE_REWIND,     "Rembobiner au début")
NAV(L_TAPE_POS,        "Position: ")

// ---- ustawienia ----
NAV(L_SET_HELP,        "</>=changer  A=changer/OK  B=retour")
NAV(L_SET_VOLUME,      "Volume")
NAV(L_SET_MUTE,        "Muet (MUTE)")
NAV(L_SET_JOY,         "Joystick dans le port")
NAV(L_SET_1541,        "Émulation 1541 précise")
NAV(L_NO_ROM,          "ROM absente")
NAV(L_SET_SID,         "Puce SID")
NAV(L_SID_OFF,         "désactivée")
NAV(L_SET_PALETTE,     "Palette de couleurs")
NAV(L_SET_BRIGHT,      "Luminosité LCD")
NAV(L_SET_SPEED,       "Vitesse")
NAV(L_SET_FASTRESET,   "Reset rapide")
NAV(L_SET_LANG,        "Langue / Language")
NAV(L_SET_SAVE,        "Enregistrer les réglages")

// ---- info ----
NAV(L_INFO_MEM,        "SRAM %u Ko, PSRAM %u Ko libres")
NAV(L_INFO_ON,         " sur ESP32-S3")
NAV(L_INFO_BUTTONS,    "Boutons : A=FIRE B=")
NAV(L_INFO_SOUND,      " MUTE=son")

// ---- WiFi (Info, strona WWW) ----
NAV(L_WIFI_STARTING,   "démarrage...")
NAV(L_WIFI_ERR,        "erreur de démarrage")
NAV(L_WIFI_AP_ERR,     "erreur AP")

// ---- odpowiedzi serwera WWW ----
NAV(L_W_BAD_DIR,       "dossier non valide")
NAV(L_W_NO_DIR,        "dossier introuvable")
NAV(L_W_BAD_FILE,      "nom ou type de fichier non valide (.d64 .g64 .x64 .t64 .prg .crt .tap)")
NAV(L_W_NO_SPACE,      "espace insuffisant sur LittleFS")
NAV(L_W_CREATE_ERR,    "impossible de créer le fichier")
NAV(L_W_WRITE_ERR,     "erreur d'écriture")
NAV(L_W_BAD_NAME,      "nom non valide")
NAV(L_W_NO_FILE,       "fichier introuvable")
NAV(L_W_DIR_NOT_EMPTY, "le dossier n'est pas vide")
NAV(L_W_DEL_ERR,       "suppression impossible")
NAV(L_W_TOO_MUCH,      "trop de données")
NAV(L_W_SSID_LEN,      "Le nom du réseau doit comporter de 1 à 32 caractères")
NAV(L_W_PASS_LEN,      "Le mot de passe doit comporter de 8 à 63 caractères ou être vide")
NAV(L_W_CFG_ERR,       "Impossible d'enregistrer wifi.cfg")

/*
 *  Strona WWW (HTML, lista kluczy: webpage_lang_ESP32.h)
 */

WWW(swap,        "&#8644; inverser les côtés")
WWW(fs,          "&#9974; plein écran")
WWW(fsExit,      "&#9974; quitter")
WWW(hint,        "Tournez le téléphone à l'horizontale")
WWW(games,       "JEUX")
WWW(kbd,         "CLAVIER")
WWW(kbHelp,      "SHIFT, C=, CTRL : touchez, ils s'appliquent à la touche suivante. &#9000; LCD = clavier sur l'écran de l'appareil.")
WWW(vkBtn,       "&#9000; CLAVIER")
WWW(menuHelp,    "Joy 1 = port 1, Joy 2 = port 2 (la plupart des jeux), Pad = boutons de l'appareil (NAVIGATION ouvre le menu, &#9000; CLAVIER = clavier sur le LCD), Jeux = fichiers de jeux, Clavier = clavier du C64.<br>Plus pratique avec le téléphone à l'horizontale. Joy 1 / Joy 2 commandent aussi le menu NAV (FIRE = A, ESPACE = B retour).")
WWW(navSmall,    "menu")
WWW(space,       "ESPACE")
WWW(spaceSmall,  "dans NAV = B")
WWW(gUp,         "&#8593; dossier parent")
WWW(gRef,        "&#8635; actualiser")
WWW(gAdd,        "&#8679; Envoyer des fichiers")
WWW(gHelp,       "Jeux sur l'appareil : dossier games (.d64 .g64 .x64 .t64 .prg .crt .tap). Touchez un dossier pour l'ouvrir. &#9654; lance le jeu.")
WWW(gLoading,    "Chargement...")
WWW(gFree,       "Espace libre : ")
WWW(gOf,         " sur ")
WWW(gEmpty,      "Aucun fichier")
WWW(gFolder,     "dossier")
WWW(gDel,        "Supprimer")
WWW(gListErr,    "Impossible de charger la liste : ")
WWW(gRunning,    "Lancement : ")
WWW(gErr,        "Erreur : ")
WWW(gDelAsk,     "Supprimer ")
WWW(gDelDir,     "le dossier (il doit être vide)")
WWW(gDelFile,    "le fichier")
WWW(gDeleted,    "Supprimé : ")
WWW(gBroken,     "connexion perdue")
WWW(gUploading,  "Envoi ")
WWW(gUploaded,   "Fichiers envoyés : ")
WWW(gUpErr,      "Erreur d'envoi")
WWW(wMode,       "Mode")
WWW(wModeAp,     "Réseau propre (l'ESP32 crée un point d'accès)")
WWW(wModeSta,    "Se connecter à un routeur (réseau domestique)")
WWW(wSsid,       "Nom du réseau (SSID)")
WWW(wPass,       "Mot de passe <small>(vide = réseau ouvert, sinon 8-63 caractères)</small>")
WWW(wShow,       "afficher le mot de passe")
WWW(wSave,       "Enregistrer")
WWW(wRestart,    "Redémarrer")
WWW(wHelp,       "Les changements s'appliquent après le redémarrage de l'appareil. Si la connexion au routeur échoue (15 s), l'appareil crée son propre réseau. L'ESP32 ne prend en charge que les réseaux 2.4 GHz.")
WWW(wLoading,    "Chargement...")
WWW(wLoadErr,    "Impossible de charger les réglages")
WWW(wNow,        "Actuellement : ")
WWW(wSsidLen,    "Le nom du réseau doit comporter de 1 à 32 caractères")
WWW(wPassLen,    "Le mot de passe doit comporter au moins 8 caractères ou être vide")
WWW(wSaving,     "Enregistrement...")
WWW(wSaved,      "Enregistré. Redémarrez l'appareil pour appliquer les changements.")
WWW(wConnErr,    "Erreur de connexion")
WWW(wRestartAsk, "Redémarrer l'appareil maintenant ? L'état du jeu non enregistré sera perdu.")
WWW(wRestarting, "Redémarrage... Connectez-vous au nouveau réseau et rouvrez cette page.")
