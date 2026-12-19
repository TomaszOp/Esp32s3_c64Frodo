/*
 *  audio_ESP32.cpp - wyjscie dzwieku SID przez I2S (zewnetrzny DAC)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Dziala jak watek audio SDL w oryginale: osobne zadanie (rdzen 0)
 *  wola DigitalRenderer::buffer_proc(), ktore liczy probki SID
 *  (16 bit mono), a my wysylamy je jako stereo do DAC.
 */

#include "log_ESP32.h"
#include "esp32_platform.h"

#include <cstdio>
#include <cstring>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/i2s_std.h>


static constexpr int FRAMES = 256;		// probek na jeden bufor (ok. 11.6 ms przy 22050 Hz)

static i2s_chan_handle_t tx_chan = nullptr;
static TaskHandle_t audio_task = nullptr;
static ESP32_AudioCallback audio_cb = nullptr;
static void * audio_user = nullptr;
static volatile bool audio_paused = false;
static volatile bool audio_quit = false;
static volatile bool audio_mute = false;
static volatile int audio_volume = AUDIO_VOLUME_DEFAULT;

// Volume 0..12 -> gain (x/256), 3 dB per step, 12 = original SID level
static const int16_t volume_gain[13] = { 0, 4, 6, 8, 11, 16, 23, 32, 45, 64, 91, 128, 181 };
static constexpr int GAIN_ONE = 181;	// gain of level 12 (divide by this, so 12 = 1.0)


static void audio_task_proc(void *)
{
	static int16_t mono[FRAMES];
	static int16_t stereo[FRAMES * 2];

	while (! audio_quit) {
		if (audio_paused) {
			memset(mono, 0, sizeof(mono));
		} else {
			audio_cb(audio_user, (uint8_t *) mono, sizeof(mono));
		}
		const int gain = audio_mute ? 0 : volume_gain[audio_volume];
		for (int i = 0; i < FRAMES; ++i) {
			int16_t v = (int16_t) ((int32_t) mono[i] * gain / GAIN_ONE);
			stereo[2 * i] = stereo[2 * i + 1] = v;
		}
		size_t written = 0;
		i2s_channel_write(tx_chan, stereo, sizeof(stereo), &written, portMAX_DELAY);
	}
	audio_task = nullptr;
	vTaskDelete(nullptr);
}


bool ESP32_AudioOpen(int freq, ESP32_AudioCallback cb, void * userdata)
{
#if AUDIO_ENABLED
	audio_cb = cb;
	audio_user = userdata;
	audio_quit = false;

	i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
	chan_cfg.dma_desc_num = 4;
	chan_cfg.dma_frame_num = FRAMES;
	chan_cfg.auto_clear = true;
	if (i2s_new_channel(&chan_cfg, &tx_chan, nullptr) != ESP_OK) {
		LOGE("audio", "i2s_new_channel nie powiodlo sie\n");
		return false;
	}

	i2s_std_config_t std_cfg = {
		.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG((uint32_t) freq),
		.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
		.gpio_cfg = {
			.mclk = I2S_GPIO_UNUSED,
			.bclk = (gpio_num_t) I2S_BCLK,
			.ws   = (gpio_num_t) I2S_LRC,
			.dout = (gpio_num_t) I2S_DOUT,
			.din  = I2S_GPIO_UNUSED,
			.invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
		},
	};
	if (i2s_channel_init_std_mode(tx_chan, &std_cfg) != ESP_OK || i2s_channel_enable(tx_chan) != ESP_OK) {
		LOGE("audio", "konfiguracja I2S nie powiodla sie\n");
		i2s_del_channel(tx_chan);
		tx_chan = nullptr;
		return false;
	}

	xTaskCreatePinnedToCore(audio_task_proc, "sid_audio", 4096, nullptr, 5, &audio_task, 0);
	LOGF_AUDIO("I2S %d Hz, BCLK=%d LRC=%d DOUT=%d\n", freq, I2S_BCLK, I2S_LRC, I2S_DOUT);
	return true;
#else
	LOGF_AUDIO("wylaczone (AUDIO_ENABLED 0)\n");
	return false;
#endif
}


void ESP32_AudioClose()
{
	if (tx_chan) {
		audio_quit = true;
		while (audio_task) {
			vTaskDelay(1);
		}
		i2s_channel_disable(tx_chan);
		i2s_del_channel(tx_chan);
		tx_chan = nullptr;
	}
}


void ESP32_AudioPause(bool pause)
{
	audio_paused = pause;
}


void ESP32_AudioSetVolume(int volume)
{
	audio_volume = volume < 0 ? 0 : (volume > 12 ? 12 : volume);
}


int ESP32_AudioGetVolume()
{
	return audio_volume;
}


void ESP32_AudioSetMute(bool mute)
{
	audio_mute = mute;
	LOGF_AUDIO("%s\n", mute ? "wyciszony (MUTE)" : "dzwiek wlaczony");
}


bool ESP32_AudioGetMute()
{
	return audio_mute;
}
