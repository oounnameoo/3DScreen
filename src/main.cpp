#include <Arduino.h>
#include <WiFi.h>
#include "display_setup.h"
#include "lvgl_setup.h"
#include "moonraker_client.h"
#include "ui.h"

const char* WIFI_SSID = "your-ssid";
const char* WIFI_PASS = "your-pass";
const char* PRINTER_IP = "192.168.1.50"; // your Moonraker host

unsigned long lastUiUpdate = 0;

void setup() {
    Serial.begin(115200);
    display_init();
    lvgl_init();
    ui_create();

    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) { delay(200); }

    moonraker_init(PRINTER_IP);
}

void loop() {
    lv_timer_handler();
    ws.loop();

    if (millis() - lastUiUpdate > 500) {
        ui_update();
        lastUiUpdate = millis();
    }
    delay(5);
}