/*
 *  webpage_lang_ESP32.h - lista napisow strony WWW (teksty sa w lang_xx.h: WWW(klucz, "tekst"))
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Serwer (wifi_ESP32.cpp) wstawia w strone w miejsce %LANGJSON% obiekt JSON z napisami
 *  jezyka ustawionego w NAV (Ustawienia -> Jezyk), a %LANG% zamienia na jego kod ("pl", "en", ...).
 *  W HTML element z data-t="klucz" dostaje napis L.klucz, w JavaScript t('klucz').
 *  Teksty moga miec znaczniki HTML, ale bez cudzyslowu " i znaku \ (pilnuje tego kompilator).
 */

#ifndef WEBPAGE_LANG_ESP32_H
#define WEBPAGE_LANG_ESP32_H

#define LANG_WEB_KEYS(X) \
	X(settings) X(setDirs) X(stick) X(cross) X(remember) X(remembered) \
	X(shotBasic) X(shotYes) X(shotNo) X(shotSaved) X(version) \
	X(swap) X(fs) X(fsExit) X(hint) X(games) X(kbd) \
	X(kbHelp) X(kbText) X(kbSend) X(kbSkip) X(vkBtn) X(menuHelp) X(navSmall) X(space) X(spaceSmall) \
	X(gUp) X(gRef) X(gAdd) X(gHelp) X(gLoading) X(gFree) \
	X(gOf) X(gEmpty) X(gFolder) X(gDel) X(gListErr) X(gRunning) \
	X(gErr) X(gDelAsk) X(gDelDir) X(gDelFile) X(gDeleted) X(gBroken) \
	X(gUploading) X(gUploaded) X(gUpErr) X(wMode) X(wModeAp) X(wModeSta) \
	X(wSsid) X(wPass) X(wShow) X(wSave) X(wRestart) X(wHelp) \
	X(wLoading) X(wLoadErr) X(wNow) X(wSsidLen) X(wPassLen) X(wSaving) \
	X(wSaved) X(wConnErr) X(wRestartAsk) X(wRestarting)

#endif // WEBPAGE_LANG_ESP32_H
