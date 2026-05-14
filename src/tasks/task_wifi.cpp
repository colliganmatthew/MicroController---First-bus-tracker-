#include "task_wifi.h"
#include "shared_state.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>

static void taskWifiManager(void* /*pv*/) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.println("[WiFi] Connecting...");

    for (;;) {
        bool connected = (WiFi.status() == WL_CONNECTED);

        {
            BusLock lock;
            g_bus.wifiConnected = connected;
        }

        if (!connected) {
            Serial.println("[WiFi] Lost connection, reconnecting...");
            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

            // Wait up to 20 s for reconnection
            int attempts = 0;
            while (WiFi.status() != WL_CONNECTED && attempts < 40) {
                vTaskDelay(pdMS_TO_TICKS(500));
                attempts++;
            }

            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf("[WiFi] Connected. IP: %s\n",
                              WiFi.localIP().toString().c_str());
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5000));  // check every 5 s
    }
}

void taskWifiStart() {
    xTaskCreatePinnedToCore(taskWifiManager, "WiFiMgr", 4096, nullptr, 4, nullptr, 0);
}