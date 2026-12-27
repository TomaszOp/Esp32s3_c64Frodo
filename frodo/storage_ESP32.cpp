/*
 *  storage_ESP32.cpp - pamiec na pliki: LittleFS we flash albo karta SD (SD_MMC / SPI)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  STORAGE_SOURCE w board_config.h:
 *    STORAGE_FLASH - LittleFS z partycji flash (obraz z katalogu data/, pio run -t uploadfs)
 *    STORAGE_SD    - karta SD przez SD_MMC (1 albo 4 bity) albo SPI (SD_BUS i piny w board_config.h);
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
#if SD_BUS == SD_BUS_SPI
#include <SPI.h>
#include <SD.h>
#define SD_CARD SD
#else
#include <SD_MMC.h>
#define SD_CARD SD_MMC
#endif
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

#if STORAGE_SOURCE == STORAGE_SD
static bool mount_sd()
{
#if SD_BUS == SD_BUS_SPI
	static SPIClass sd_spi(HSPI);		// HSPI = SPI3 na ESP32-S3 (LCD uzywa SPI2)
	if (! sd_spi.begin(SD_SPI_SCLK, SD_SPI_MISO, SD_SPI_MOSI, SD_SPI_CS)) {
		LOGE("fs", "BLAD: zle piny SPI karty SD (board_config.h)\n");
		return false;
	}
	if (! SD.begin(SD_SPI_CS, sd_spi, SD_SPI_FREQ_KHZ * 1000, FS_MOUNT_POINT, 8)) {
		LOGE("fs", "BLAD: nie mozna zamontowac karty SD (SPI SCLK=%d MOSI=%d MISO=%d CS=%d) - uzywam LittleFS z flash\n",
		       SD_SPI_SCLK, SD_SPI_MOSI, SD_SPI_MISO, SD_SPI_CS);
		return false;
	}
	static const char * const bus = "SPI";
	const int khz = SD_SPI_FREQ_KHZ;
#else
#if SD_MMC_1BIT
	bool pins = SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
#else
	bool pins = SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0, SD_MMC_D1, SD_MMC_D2, SD_MMC_D3);
#endif
	if (! pins) {
		LOGE("fs", "BLAD: zle piny SD_MMC (board_config.h)\n");
		return false;
	}
	if (! SD_MMC.begin(FS_MOUNT_POINT, SD_MMC_1BIT, false, SD_MMC_FREQ_KHZ, 8)) {
		LOGE("fs", "BLAD: nie mozna zamontowac karty SD (CLK=%d CMD=%d D0=%d) - uzywam LittleFS z flash\n",
		       SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
		return false;
	}
	static const char * const bus = SD_MMC_1BIT ? "1 bit" : "4 bity";
	const int khz = SD_MMC_FREQ_KHZ;
#endif
	static const char * const types[] = { "brak", "MMC", "SD", "SDHC/SDXC" };
	const int t = SD_CARD.cardType();
	LOGF_FS("karta SD (%s, %s, %d kHz) w %s: %llu MB, zajete %llu MB\n",
	       t >= 0 && t <= 3 ? types[t] : "?", bus, khz, FS_MOUNT_POINT,
	       SD_CARD.totalBytes() / (1024 * 1024), SD_CARD.usedBytes() / (1024 * 1024));
	return true;
}
#endif

bool ESP32_StorageBegin()
{
#if STORAGE_SOURCE == STORAGE_SD
	if (mount_sd()) {
		on_sd = true;
		mounted = true;
		return true;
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
	if (on_sd) return SD_CARD.totalBytes();
#endif
	return LittleFS.totalBytes();
}

uint64_t ESP32_StorageUsed()
{
	if (! mounted) return 0;
#if STORAGE_SOURCE == STORAGE_SD
	if (on_sd) return SD_CARD.usedBytes();
#endif
	return LittleFS.usedBytes();
}
