// moonraker_client.h
#pragma once
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

WebSocketsClient ws;

struct PrinterState {
    float extruder_temp = 0, extruder_target = 0;
    float bed_temp = 0, bed_target = 0;
    float progress = 0;
    String state = "unknown"; // printing / paused / standby / error
} printerState;

void requestSubscribe() {
    StaticJsonDocument<512> doc;
    doc["jsonrpc"] = "2.0";
    doc["method"] = "printer.objects.subscribe";
    doc["id"] = 1;
    JsonObject objects = doc["params"]["objects"].to<JsonObject>();
    objects["extruder"].to<JsonArray>();
    objects["heater_bed"].to<JsonArray>();
    objects["print_stats"].to<JsonArray>();
    objects["virtual_sdcard"].to<JsonArray>();

    String out;
    serializeJson(doc, out);
    ws.sendTXT(out);
}

void handleStatusUpdate(JsonObject status) {
    if (status["extruder"]) {
        printerState.extruder_temp = status["extruder"]["temperature"] | printerState.extruder_temp;
        printerState.extruder_target = status["extruder"]["target"] | printerState.extruder_target;
    }
    if (status["heater_bed"]) {
        printerState.bed_temp = status["heater_bed"]["temperature"] | printerState.bed_temp;
        printerState.bed_target = status["heater_bed"]["target"] | printerState.bed_target;
    }
    if (status["print_stats"]) {
        const char* s = status["print_stats"]["state"] | nullptr;
        if (s) printerState.state = s;
    }
    if (status["virtual_sdcard"]) {
        printerState.progress = status["virtual_sdcard"]["progress"] | printerState.progress;
    }
}

void wsEvent(WStype_t type, uint8_t *payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            Serial.println("Connected to Moonraker");
            requestSubscribe();
            break;
        case WStype_TEXT: {
            DynamicJsonDocument doc(4096);
            DeserializationError err = deserializeJson(doc, payload, length);
            if (err) return;

            // Initial subscribe response
            if (doc["result"]["status"]) {
                handleStatusUpdate(doc["result"]["status"].as<JsonObject>());
            }
            // Push notifications
            if (doc["method"] == "notify_status_update") {
                handleStatusUpdate(doc["params"][0].as<JsonObject>());
            }
            break;
        }
        default: break;
    }
}

void moonraker_init(const char* host, uint16_t port = 7125) {
    ws.begin(host, port, "/websocket");
    ws.onEvent(wsEvent);
    ws.setReconnectInterval(3000);
}