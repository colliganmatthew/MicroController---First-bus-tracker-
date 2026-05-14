#include <Arduino.h>
#include <config.h>
#include "task_error.h"
#include "shared_state.h"
static void taskErrorWatch(void* /*pv*/) {
    for (;;) {
        uint32_t lastFetch;
        bool     fetchOk;
        bool     wifi;
        {
            BusLock lock;
            lastFetch = g_bus.lastFetchMs;
            fetchOk   = g_bus.fetchOk;
            wifi      = g_bus.wifiConnected;
        }

        uint32_t age = millis() - lastFetch;

        // Flag stale data — fetch should run every FETCH_INTERVAL_MS
        // Allow 2x interval before flagging
        if (fetchOk && age > (FETCH_INTERVAL_MS * 2)) {
            BusLock lock;
            g_bus.fetchOk = false;
            snprintf(g_bus.lastError, sizeof(g_bus.lastError),
                     "Stale: %lus", (unsigned long)(age / 1000));
            Serial.printf("[Error] Fetch stale for %lu s\n", age / 1000);
        }

        // Heap check — warn if below 20 KB free
        uint32_t freeHeap = esp_get_free_heap_size();
        if (freeHeap < 20480) {
            Serial.printf("[Error] Low heap: %lu bytes\n",
                          (unsigned long)freeHeap);
        }

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void taskErrorStart() {
    xTaskCreatePinnedToCore(taskErrorWatch, "ErrorWatch", 2048, nullptr, 1, nullptr, 1);
}