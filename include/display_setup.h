#pragma once
#include <Arduino_GFX_Library.h>

// Pin mapping for the common Sunton 8048S050 boards — verify against your
// board's schematic/silkscreen, pinouts vary between vendor batches.
Arduino_ESP32RGBPanel *bus = new Arduino_ESP32RGBPanel(
    40 /*DE*/, 41 /*VSYNC*/, 39 /*HSYNC*/, 42 /*PCLK*/,
    45,48,47,21,14,             // R0-R4
    5,6,7,15,16,4,              // G0-G5
    8,3,46,9,1,                 // B0-B4
    0,210,30,16, 0,22,13,10     // timings: hsync/vsync front/back/pulse
);

Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
    800, 480, bus, 0, true
);

#include <Wire.h>
#define TOUCH_SDA 19
#define TOUCH_SCL 20
#define TOUCH_INT -1
#define TOUCH_RST 38
// GT911 read via a lightweight driver — TAMC_GT911 works well:
#include <TAMC_GT911.h>
TAMC_GT911 touch(TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST, 800, 480);

void display_init() {
    gfx->begin();
    gfx->fillScreen(BLACK);
    Wire.begin(TOUCH_SDA, TOUCH_SCL);
    touch.begin();
}