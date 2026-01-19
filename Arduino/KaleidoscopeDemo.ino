/*
  Waveshare ESP32-S3-Touch-AMOLED-1.75
  Kaleidoscope demo
  Brian McMullan, 2025
  
  Arduino IDE Board:  "Waveshare ESP32-S3-Touch-AMOLED-1.8" (there isn't one for 1.75 version)
    Board Settings are important!
  USB CDC on Boot: Enabled
  USB DFU on Boot: Enabled
  Partition:       16M Flash (3MP APP/9.9MB FATFS)
  PSRAM:           Enabled  

  Libraries:       This project uses only stock libraries from within Arduino Library Manager
                   The waveshare demo used an older v 1.5.9, newer versions wouldn't compile

  Arduino_GFX_Library    (in Arduino IDE Library Manager, easiest to search for "moononournation", or "GFX Library for Arduino")
  1.5.9 came with demo;  1.6.0 works too
                         1.6.1 FIXED: fails to compile, ah, Arduino_GFX constructor takes one less parameter, the IPS parm
                               Update contructor removing IPS boolean.  
                         1.6.4 FIXED: fails to compile, but only because of colors (eg WHITE --> RGB565_WHITE).

  pin_config.h      from Original Waveshare demo, just include in project folder vs messing with library folder
  lv_conf.h         not using LVGL here, but same action - include in project folder
*/

#include "Arduino_GFX_Library.h"     // https://github.com/moononournation/Arduino_GFX (NOT Adafruit!)
#include "pin_config.h"
#include <Wire.h>
#include "HWCDC.h"
// HWCDC USBSerial;

/*
Arduino IDE Board:  "Waveshare ESP32-S3-Touch-AMOLED-1.8" (there isn't one for 1.75 version)
  Board Settings are important!
USB CDC on Boot: Enabled
USB DFU on Boot: Enabled
Partition:       16M Flash (3MP APP/9.9MB FATFS)
PSRAM:           Enabled  

Brian McMullan 20251231
  Kaleidoscope using Arduino_GFX graphics library
  Nice high res screen, show it off!  
  Integer math for performance
  If just black screen, make sure PSRAM is enabled!!
*/ 

// ----- Graphics Library instantiation ------
Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_GFX *gfx = new Arduino_CO5300(bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
// Double Buffer in PSRAM
Arduino_Canvas *canvas = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, gfx, 0, 0, true);

// Color definitions from Arduino_GFX.h v1.6.1
#ifndef DISABLE_COLOR_DEFINES
#define BLACK RGB565_BLACK
#define NAVY RGB565_NAVY
#define DARKGREEN RGB565_DARKGREEN
#define DARKCYAN RGB565_DARKCYAN
#define MAROON RGB565_MAROON
#define PURPLE RGB565_PURPLE
#define OLIVE RGB565_OLIVE
#define LIGHTGREY RGB565_LIGHTGREY
#define DARKGREY RGB565_DARKGREY
#define BLUE RGB565_BLUE
#define GREEN RGB565_GREEN
#define CYAN RGB565_CYAN
#define RED RGB565_RED
#define MAGENTA RGB565_MAGENTA
#define YELLOW RGB565_YELLOW
#define WHITE RGB565_WHITE
#define ORANGE RGB565_ORANGE
#define GREENYELLOW RGB565_GREENYELLOW
#define PALERED RGB565_PALERED
#endif

// --- High Speed Lookup Table ---
float sinLUT[360];
void initLUT() {
    for (int i = 0; i < 360; i++) sinLUT[i] = sin(i * M_PI / 180.0);
}
float fastSin(float a) {
    int angle = (int)(a * 57.295) % 360;
    if (angle < 0) angle += 360;
    return sinLUT[angle];
}
float fastCos(float a) { return fastSin(a + 1.5707); }

// --- Animation State ---
uint32_t frameCount = 0;
float colorShift = 0;
const int cx = 233;
const int cy = 233;

// ---------------- SETUP --------------------

void setup() {
    initLUT();
    if (!canvas->begin()) while(1);
    canvas->fillScreen(BLACK);
}

// ---------------- LOOP --------------------
void loop() {
    frameCount++;
    float t = frameCount * 0.05f;
    colorShift += 0.01f;

    // 1. Optimized Motion Blur (Block Dimming)
    // Instead of random pixels, we dim the canvas in a pattern to save CPU
    uint16_t *buffer = canvas->getFramebuffer();
    for (int i = 0; i < (LCD_WIDTH * LCD_HEIGHT); i += 7) { // Skip-processing for speed
        uint16_t c = buffer[i];
        if (c != 0) {
            // Fast 16-bit dimming (shifts RGB channels)
            buffer[i] = ((c & 0xF800) >> 1) & 0x7800 | ((c & 0x07E0) >> 1) & 0x03E0 | ((c & 0x001F) >> 1);
        }
    }

    // 2. High-Speed Kaleidoscope Core
    float angle = t * 0.2f;
    float s = fastSin(angle);
    float c = fastCos(angle);
    float zoom = 0.04f + (0.01f * fastSin(t * 0.5f));

    // We only calculate 1/8th of the screen
    for (int x = 0; x < cx; x += 3) { // Increase step to 3 for extreme speed if needed
        for (int y = 0; y <= x; y += 3) {
            
            // Fast rotation matrix
            float nx = (x * c - y * s) * zoom;
            float ny = (x * s + y * c) * zoom;
            
            // High-speed pseudo-noise
            float n1 = fastSin(nx + t) + fastCos(ny - t);
            float n2 = fastSin(nx * 1.5f - t) * 0.5f;
            float noiseVal = (n1 + n2 + 1.5f) * 0.33f;

            // Fluid Color Mapping
            float m = fastSin(colorShift);
            uint8_t r = (uint8_t)((0.5f + 0.5f * fastCos(6.28f * (noiseVal + (m * 0.5f)))) * 255);
            uint8_t b = (uint8_t)((0.5f + 0.5f * fastCos(6.28f * (noiseVal + 0.67f - (m * 0.5f)))) * 255);
            uint16_t col = (noiseVal > 0.95f) ? WHITE : canvas->color565(r, (uint8_t)(noiseVal * 120), b);

            // Manual 8-way mirroring (Avoids fillRect overhead)
            draw8Way(x, y, col);
        }
    }
    canvas->flush();
}

void draw8Way(int x, int y, uint16_t col) {
    // We use fillRect 3x3 to match our loop step, creating large organic "blobs"
    canvas->fillRect(cx + x, cy + y, 3, 3, col);
    canvas->fillRect(cx - x, cy + y, 3, 3, col);
    canvas->fillRect(cx + x, cy - y, 3, 3, col);
    canvas->fillRect(cx - x, cy - y, 3, 3, col);
    canvas->fillRect(cx + y, cy + x, 3, 3, col);
    canvas->fillRect(cx - y, cy + x, 3, 3, col);
    canvas->fillRect(cx + y, cy - x, 3, 3, col);
    canvas->fillRect(cx - y, cy - x, 3, 3, col);
}