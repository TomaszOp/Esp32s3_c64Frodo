/*
 *  lcd_ESP32.cpp - obraz C64 na LCD przez LovyanGFX
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 *
 *  Typ panelu, rozmiar, obrot i piny: board_config.h (LCD_*, TFT_*).
 *  Zadanie na rdzeniu 0 czeka na koniec klatki (ESP32_DisplayFrame z
 *  Display::Update), zamienia 8-bitowe indeksy kolorow VIC na RGB565
 *  paskami po LCD_LINES linii i wysyla je przez DMA (dwa bufory na zmiane).
 *  Gdy LCD nie nadaza, klatki sa pomijane - emulator nie zwalnia.
 */

#include "board_config.h"

#if LCD_ENABLED

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <algorithm>
#include <atomic>

#include "log_ESP32.h"
#include "esp32_platform.h"
#include "Display.h"		// DISPLAY_X, DISPLAY_Y


#define LCD_STR2(x) #x
#define LCD_STR(x) LCD_STR2(x)

static constexpr int LCD_LINES = 8;	// linii na jeden bufor DMA (2 x 5 KB SRAM)


class LGFX : public lgfx::LGFX_Device {
	lgfx::LCD_PANEL _panel;
	lgfx::Bus_SPI _bus;
	lgfx::Light_PWM _light;

public:
	LGFX()
	{
		{
			auto cfg = _bus.config();
			cfg.spi_host = LCD_SPI_HOST;
			cfg.spi_mode = 0;
			cfg.freq_write = LCD_SPI_FREQ;
			cfg.freq_read = 16000000;
			cfg.spi_3wire = false;
			cfg.use_lock = true;
			cfg.dma_channel = SPI_DMA_CH_AUTO;
			cfg.pin_sclk = TFT_SCLK;
			cfg.pin_mosi = TFT_MOSI;
			cfg.pin_miso = TFT_MISO;
			cfg.pin_dc = TFT_DC;
			_bus.config(cfg);
			_panel.setBus(&_bus);
		}
		{
			auto cfg = _panel.config();
			cfg.pin_cs = TFT_CS;
			cfg.pin_rst = TFT_RST;
			cfg.pin_busy = -1;
			cfg.panel_width = LCD_WIDTH;
			cfg.panel_height = LCD_HEIGHT;
			cfg.memory_width = LCD_MEM_WIDTH;
			cfg.memory_height = LCD_MEM_HEIGHT;
			cfg.offset_x = LCD_OFFSET_X;
			cfg.offset_y = LCD_OFFSET_Y;
			cfg.offset_rotation = 0;
			cfg.dummy_read_pixel = 8;
			cfg.dummy_read_bits = 1;
			cfg.readable = (TFT_MISO >= 0);
			cfg.invert = LCD_INVERT;
			cfg.rgb_order = LCD_BGR;
			cfg.dlen_16bit = false;
			cfg.bus_shared = false;		// true, gdy na tym SPI bedzie karta SD
			_panel.config(cfg);
		}
#if TFT_BL >= 0
		{
			auto cfg = _light.config();
			cfg.pin_bl = TFT_BL;
			cfg.invert = false;
			cfg.freq = 44100;
			cfg.pwm_channel = 7;
			_light.config(cfg);
			_panel.setLight(&_light);
		}
#endif
		setPanel(&_panel);
	}
};


static LGFX lcd;
static SemaphoreHandle_t frame_sem = nullptr;
static const uint8_t * volatile frame_pixels = nullptr;
static const uint16_t * volatile frame_palette = nullptr;
static std::atomic<uint32_t> lcd_frames{0};
static std::atomic<bool> lcd_busy{false};		// a frame is being sent to the LCD


uint32_t ESP32_LCDFrames()
{
	return lcd_frames.exchange(0);
}

// true = LCD has sent the last frame and can take a new one
bool ESP32_LCDIdle()
{
	return frame_sem == nullptr || ! lcd_busy;
}


/*
 *  Called by Display::Update() (emulator task) at the end of each frame
 */

void ESP32_DisplayFrame(const uint8_t * pixels, const uint16_t * palette)
{
	if (frame_sem == nullptr) {
		return;
	}
	frame_pixels = pixels;
	frame_palette = palette;
	lcd_busy = true;
	xSemaphoreGive(frame_sem);		// binary semaphore: LCD busy = frame skipped
}


static volatile int lcd_brightness = LCD_BRIGHTNESS;
static volatile bool lcd_ready = false;

void ESP32_LCDSetBrightness(int level)
{
	lcd_brightness = level < 0 ? 0 : (level > 255 ? 255 : level);
	if (lcd_ready) {
		lcd.setBrightness(lcd_brightness);
	}
}


/*
 *  Part of the C64 picture visible on the LCD (same for C64 frames and NAV)
 */

static int lcd_w() { return (LCD_ROTATION & 1) ? LCD_HEIGHT : LCD_WIDTH; }
static int lcd_h() { return (LCD_ROTATION & 1) ? LCD_WIDTH : LCD_HEIGHT; }

void ESP32_LCDViewport(int & x, int & y, int & w, int & h)
{
	w = std::min<int>(lcd_w(), DISPLAY_X);
	h = std::min<int>(lcd_h(), DISPLAY_Y);
	x = std::clamp<int>((DISPLAY_X - w) / 2 + LCD_SRC_SHIFT_X, 0, DISPLAY_X - w);
	y = std::clamp<int>((DISPLAY_Y - h) / 2 + LCD_SRC_SHIFT_Y, 0, DISPLAY_Y - h);
}


static uint16_t * buf[2] = { nullptr, nullptr };	// DMA line buffers, allocated in ESP32_LCDStart()

static void lcd_task(void *)
{
	lcd.init();
	lcd.setRotation(LCD_ROTATION);
	lcd.setBrightness(lcd_brightness);
	lcd.fillScreen(TFT_BLACK);
	lcd_ready = true;

	const int W = lcd.width();
	const int H = lcd.height();

	// Visible part of the C64 picture (centered crop or centered on a bigger LCD)
	int src_x, src_y, cw, ch;
	ESP32_LCDViewport(src_x, src_y, cw, ch);
	const int dst_x = (W - cw) / 2;
	const int dst_y = (H - ch) / 2;


	LOGF_LCD("LovyanGFX %s %dx%d (obrot %d), SPI %d MHz, obraz C64 od (%d,%d) %dx%d na LCD od (%d,%d)\n",
	       LCD_STR(LCD_PANEL), W, H, LCD_ROTATION, LCD_SPI_FREQ / 1000000,
	       src_x, src_y, cw, ch, dst_x, dst_y);

	int b = 0;
	while (true) {
		xSemaphoreTake(frame_sem, portMAX_DELAY);
		const uint8_t * pixels = frame_pixels;
		const uint16_t * pal = frame_palette;
		int ov_y = 0, ov_w = 0, ov_h = 0;
		const uint8_t * ov = ESP32_VKbdOverlay(ov_y, ov_w, ov_h);	// keyboard on the LCD (vkbd_ESP32.cpp)
		if (ov != nullptr && ov_w != cw) ov = nullptr;

		lcd.startWrite();
		lcd.setAddrWindow(dst_x, dst_y, cw, ch);
		for (int y = 0; y < ch; y += LCD_LINES) {
			const int n = std::min(LCD_LINES, ch - y);
			uint16_t * d = buf[b];
			for (int l = 0; l < n; ++l) {
				const uint8_t * s = pixels + (src_y + y + l) * DISPLAY_X + src_x;
				const int oy = y + l - ov_y;
				if (ov != nullptr && oy >= 0 && oy < ov_h) {
					const uint8_t * o = ov + oy * ov_w;
					for (int x = 0; x < cw; ++x) {
						*d++ = pal[o[x] != 0xff ? o[x] : s[x]];
					}
				} else {
					for (int x = 0; x < cw; ++x) {
						*d++ = pal[s[x]];
					}
				}
			}
			lcd.writePixelsDMA(buf[b], cw * n, false);	// palette is already byte-swapped
			b ^= 1;
		}
		lcd.endWrite();
		ESP32_VKbdOverlayDone();	// keyboard buffer free for the emulator again
		lcd_frames++;
		lcd_busy = false;

		// LovyanGFX waits for the DMA in a busy loop, and at 40 MHz one frame
		// (~31 ms) takes longer than the C64 frame (20 ms), so the semaphore is
		// always ready. Give the IDLE task of core 0 a moment, otherwise the
		// task watchdog fires.
		vTaskDelay(1);
	}
}


void ESP32_LCDStart()
{
	// Allocate the DMA buffers now, before the emulator takes the internal SRAM
	int x, y, w, h;
	ESP32_LCDViewport(x, y, w, h);
	for (auto & b : buf) {
		b = (uint16_t *) heap_caps_malloc(w * LCD_LINES * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
		if (b == nullptr) {
			LOGE("lcd", "BLAD: brak pamieci DMA na bufor linii - LCD wylaczony\n");
			return;
		}
	}
	frame_sem = xSemaphoreCreateBinary();
	xTaskCreatePinnedToCore(lcd_task, "lcd", 4096, nullptr, 2, nullptr, 0);
}

#else

#include <algorithm>
#include "esp32_platform.h"
#include "Display.h"
void ESP32_LCDStart() {}
uint32_t ESP32_LCDFrames() { return 0; }
bool ESP32_LCDIdle() { return true; }
void ESP32_LCDSetBrightness(int) {}
void ESP32_LCDViewport(int & x, int & y, int & w, int & h)
{
	w = 320; h = 240;		// no LCD: NAV draws into the middle of the C64 picture
	x = (DISPLAY_X - w) / 2; y = (DISPLAY_Y - h) / 2;
}

#endif // LCD_ENABLED
