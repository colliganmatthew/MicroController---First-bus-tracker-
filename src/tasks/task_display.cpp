#include "task_display.h"
#include "shared_state.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 g_display;

static void taskOledDisplay(void* /*pv*/) {
    for (;;) {
        // Snapshot state under lock
        BusState snap;
        {
            BusLock lock;
            snap = g_bus;
        }

        g_display.clearDisplay();
        g_display.setTextSize(1);
        g_display.setTextColor(SSD1306_WHITE);

        if (!snap.wifiConnected) {
            g_display.setCursor(0, 0);
            g_display.println("No WiFi...");

        } else if (!snap.fetchOk) {
            g_display.setCursor(0, 0);
            g_display.println("Fetching buses...");
            g_display.setCursor(0, 16);
            g_display.setTextSize(1);
            g_display.println(snap.lastError);

        } else if (snap.count == 0) {
            g_display.setCursor(0, 0);
            g_display.println("No buses due");

        } else {
            // Header row
            g_display.setCursor(0, 0);
            g_display.setTextSize(1);
            g_display.println("Bus         Arr");
            g_display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

            // Up to 3 buses fit cleanly at text size 1 (8px per row)
            int show = min(snap.count, 3);
            for (int i = 0; i < show; i++) {
                const BusArrival& a = snap.arrivals[i];
                int y = 13 + i * 17;

                // Line number — bold via textSize 1 (128px wide is tight)
                g_display.setCursor(0, y);
                g_display.setTextSize(1);
                g_display.print(a.lineRef);

                // Destination — truncated to fit
                char dest[12];
                strlcpy(dest, a.destination, sizeof(dest));
                g_display.setCursor(24, y);
                g_display.print(dest);

                // Arrival time — right-aligned
                char arrStr[8];
                if (a.minsUntil <= 0)
                    strlcpy(arrStr, "Due", sizeof(arrStr));
                else
                    snprintf(arrStr, sizeof(arrStr), "%dm", a.minsUntil);

                // Right-align: each char is 6px wide at size 1
                int strW = strlen(arrStr) * 6;
                g_display.setCursor(128 - strW, y);
                g_display.print(arrStr);

                // Realtime indicator dot
                if (a.isRealtime) {
                    g_display.drawPixel(120 - strW, y + 3, SSD1306_WHITE);
                }
            }
        }

        // Staleness warning — if last fetch was > 2 minutes ago
        if (snap.fetchOk && (millis() - snap.lastFetchMs) > 120000) {
            g_display.setCursor(0, 56);
            g_display.print("(stale)");
        }

        g_display.display();
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_REFRESH_MS));
    }
}

void taskDisplayStart() {
    xTaskCreatePinnedToCore(taskOledDisplay, "OledDisp", 4096, nullptr, 2, nullptr, 1);
}