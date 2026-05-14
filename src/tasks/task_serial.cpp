#include "task_serial.h"
#include "shared_state.h"
#include <Arduino.h>

static void taskSerialDebug(void* /*pv*/) {
    for (;;) {
        BusState snap;
        {
            BusLock lock;
            snap = g_bus;
        }

        Serial.println("─────────────────────────────");
        Serial.printf("WiFi: %s  |  Fetch: %s\n",
                      snap.wifiConnected ? "OK" : "DOWN",
                      snap.fetchOk       ? "OK" : "FAIL");

        if (snap.fetchOk && snap.count > 0) {
            Serial.printf("%-6s %-20s %4s  RT\n", "Line", "Destination", "Mins");
            for (int i = 0; i < snap.count; i++) {
                const BusArrival& a = snap.arrivals[i];
                char arrStr[8];
                if (a.minsUntil <= 0)
                    strlcpy(arrStr, "Due ", sizeof(arrStr));
                else
                    snprintf(arrStr, sizeof(arrStr), "%d", a.minsUntil);

                Serial.printf("%-6s %-20s %4s  %s\n",
                              a.lineRef,
                              a.destination,
                              arrStr,
                              a.isRealtime ? "live" : "sched");
            }
        } else if (!snap.fetchOk) {
            Serial.printf("Error: %s\n", snap.lastError);
        } else {
            Serial.println("No buses due");
        }

        vTaskDelay(pdMS_TO_TICKS(10000));  // print every 10 s
    }
}

void taskSerialStart() {
    xTaskCreatePinnedToCore(taskSerialDebug, "SerialDbg", 2048, nullptr, 2, nullptr, 0);
}