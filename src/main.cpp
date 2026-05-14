#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "shared_state.h"
#include "config.h"
#include "tasks/task_wifi.h"
#include "tasks/task_fetch.h"
#include "tasks/task_display.h"
#include "tasks/task_serial.h"
#include "tasks/task_error.h"

Adafruit_SSD1306 g_display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println("[Main] Bristol bus tracker starting...");

    Wire.begin();
    if (!g_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("[Main] OLED not found — continuing without display");
    }
    g_display.clearDisplay();
    g_display.setTextSize(1);
    g_display.setTextColor(SSD1306_WHITE);
    g_display.setCursor(0, 0);
    g_display.println("Starting...");
    g_display.display();

    sharedStateInit();

    taskWifiStart();
    taskFetchStart();
    taskSerialStart();   // Core 0 — serial alongside network
    taskDisplayStart();
    taskErrorStart();

    Serial.println("[Main] All tasks started");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}