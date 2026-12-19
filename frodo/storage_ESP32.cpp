/*
 *  storage_ESP32.cpp - pamiec na pliki: LittleFS we flash albo karta SD (SD_MMC)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  STORAGE_SOURCE w board_config.h:
 *    STORAGE_FLASH - LittleFS z partycji flash (obraz z katalogu data/, pio run -t uploadfs)
 *    STORAGE_SD    - karta SD przez SD_MMC (1 albo 4 bity, piny w board_config.h);
 *                    na karcie te same katalogi co w data/: roms/, games/, saves/ i pliki .cfg.
 *                    Gdy karty nie ma albo nie da sie jej zamontowac, uzywany jest
 *                    LittleFS (ten sam punkt montowania, wiec sciezki sie nie zmieniaja).
 *  Reszta programu uzywa zwyklych sciezek FS_MOUNT_POINT "/..." (fopen, opendir).
 */

#include "board_config.h"
#include "log_ESP32.h"
#include "esp32_platform.h"

#include <LittleFS.h>
#if STORAGE_SOURCE == STORAGE_SD
#include <SD_MMC.h>
#endif

#include <cstdio>

static bool on_sd = false;
static bool mounted = false;

static bool mount_flash()
{
	if (! LittleFS.begin(true, FS_MOUNT_POINT)) {
		LOGE("fs", "BLAD: nie mozna zamontowac LittleFS\n");
		return false;
	}
	LOGF_FS("LittleFS (flash) w %s: %u / %u B zajete\n", FS_MOUNT_POINT,
	       (unsigned) LittleFS.usedBytes(), (unsigned) LittleFS.totalBytes());
	return true;
}

bool ESP32_StorageBegin()
{
#if STORAGE_SOURCE == STORAGE_SD
#if SD_MMC_1BIT
	bool pins = SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
#else
	bool pins = SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0, SD_MMC_D1, SD_MMC_D2, SD_MMC_D3);
#endif
	if (! pins) {
		LOGE("fs", "BLAD: zle piny SD_MMC (board_config.h)\n");
	} else if (SD_MMC.begin(FS_MOUNT_POINT, SD_MMC_1BIT, false, SD_MMC_FREQ_KHZ, 8)) {
		static const char * const types[] = { "brak", "MMC", "SD", "SDHC/SDXC" };
		const int t = SD_MMC.cardType();
		LOGF_FS("karta SD (%s, %s, %d kHz) w %s: %llu MB, zajete %llu MB\n",
		       t >= 0 && t <= 3 ? types[t] : "?", SD_MMC_1BIT ? "1 bit" : "4 bity", SD_MMC_FREQ_KHZ, FS_MOUNT_POINT,
		       SD_MMC.totalBytes() / (1024 * 1024), SD_MMC.usedBytes() / (1024 * 1024));
		on_sd = true;
		mounted = true;
		return true;
	} else {
		LOGE("fs", "BLAD: nie mozna zamontowac karty SD (CLK=%d CMD=%d D0=%d) - uzywam LittleFS z flash\n",
		       SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
	}
#endif
	mounted = mount_flash();
	return mounted;
}

bool ESP32_StorageIsSD()
{
	return on_sd;
}

uint64_t ESP32_StorageTotal()
{
	if (! mounted) return 0;
#if STORAGE_SOURCE == STORAGE_SD
	if (on_sd) return SD_MMC.totalBytes();
#endif
	return LittleFS.totalBytes();
}

uint64_t ESP32_StorageUsed()
{
	if (! mounted) return 0;
#if STORAGE_SOURCE == STORAGE_SD
	if (on_sd) return SD_MMC.usedBytes();
#endif
	return LittleFS.usedBytes();
}
