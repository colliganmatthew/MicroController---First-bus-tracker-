#include "task_fetch.h"
#include "shared_state.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <cstring>

// Convert "HH:MM" → minutes from now
static int minsFromHHMM(const char* timeStr) {
    int h, m;
    if (sscanf(timeStr, "%d:%d", &h, &m) != 2) return -1;

    time_t now = time(nullptr);
    struct tm* nowTm = localtime(&now);

    struct tm t = *nowTm;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = 0;

    time_t target = mktime(&t);

    int diff = (int)difftime(target, now) / 60;
    if (diff < 0) diff += 1440; // next day rollover

    return diff;
}

static void taskFetch(void* /*pv*/) {
    vTaskDelay(pdMS_TO_TICKS(3000));

    // NTP sync
    configTime(0, 0, "pool.ntp.org");
    struct tm timeinfo = {};
    int attempts = 0;
    while (!getLocalTime(&timeinfo) && attempts++ < 20) {
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    for (;;) {
        bool wifi;
        {
            BusLock lock;
            wifi = g_bus.wifiConnected;
        }

        if (!wifi) {
            Serial.println("[Fetch] No WiFi");
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        // ✅ Build URL EXACTLY like Python
        String url = "https://transportapi.com/v3/uk/bus/stop/";
        url += String(BUS_STOP_ATCO);
        url += "/live.json?";
        url += "app_id=" + String(TRANSPORT_API_APP_ID);
        url += "&app_key=" + String(TRANSPORT_API_APP_KEY);
        url += "&group=no";
        url += "&nextbuses=yes";
        url += "&limit=10";

        Serial.println("[Fetch] URL:");
        Serial.println(url);

        HTTPClient http;
        http.begin(url);
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http.setTimeout(10000);

        int code = http.GET();

        if (code != 200) {
            Serial.printf("[Fetch] HTTP error %d\n", code);

            if (code == 301 || code == 302) {
                Serial.println("Redirect to:");
                Serial.println(http.getLocation());
            }

            BusLock lock;
            g_bus.fetchOk = false;
            snprintf(g_bus.lastError, sizeof(g_bus.lastError),
                     "HTTP %d", code);

            http.end();
            vTaskDelay(pdMS_TO_TICKS(FETCH_INTERVAL_MS));
            continue;
        }

        String payload = http.getString();
        http.end();

        // Parse JSON
        DynamicJsonDocument doc(8192);
        DeserializationError err = deserializeJson(doc, payload);

        if (err) {
            Serial.printf("[Fetch] JSON error: %s\n", err.c_str());
            BusLock lock;
            g_bus.fetchOk = false;
            snprintf(g_bus.lastError, sizeof(g_bus.lastError),
                     "JSON err");

            vTaskDelay(pdMS_TO_TICKS(FETCH_INTERVAL_MS));
            continue;
        }

        JsonArray departures = doc["departures"]["all"].as<JsonArray>();

        Serial.println("\n=== BUS DEPARTURES ===");
        Serial.println("LINE  DESTINATION                     DUE   REALTIME");
        Serial.println("------------------------------------------------------");

        if (!departures.isNull()) {
    for (JsonObject dep : departures) {

        const char* line = dep["line_name"] | "?";
        const char* dest = dep["direction"] | "Unknown";

        const char* aimed    = dep["aimed_departure_time"];
        const char* expected = dep["expected_departure_time"];

        // Choose best time to show
        const char* timeStr = (expected && strlen(expected))
                                ? expected
                                : aimed;

        bool realtime = (expected && strlen(expected));

        Serial.printf("%-5s %-30s %-5s %-8s\n",
                      line,
                      dest,
                      timeStr ? timeStr : "--:--",
                      realtime ? "LIVE" : "SCHEDULED");
    }
        } else {
            Serial.println("No departures found.");
        }

        BusArrival newArrivals[MAX_ARRIVALS];
        int count = 0;

        for (JsonObject dep : departures) {
            if (count >= BUSES_TO_SHOW) break;

            const char* expected = dep["expected_departure_time"];
            const char* aimed    = dep["aimed_departure_time"];

            const char* timeStr = expected && strlen(expected) ? expected : aimed;
            if (!timeStr) continue;

            BusArrival& a = newArrivals[count];

            strlcpy(a.lineRef,
                    dep["line_name"] | "?",
                    sizeof(a.lineRef));

            strlcpy(a.destination,
                    dep["direction"] | "Unknown",
                    sizeof(a.destination));

            a.minsUntil = minsFromHHMM(timeStr);
            a.isRealtime = (expected && strcmp(expected, aimed) != 0);

            count++;
        }

        {
            BusLock lock;
            memcpy(g_bus.arrivals, newArrivals, sizeof(BusArrival) * count);
            g_bus.count       = count;
            g_bus.fetchOk     = (count > 0);
            g_bus.lastFetchMs = millis();
            g_bus.lastError[0] = '\0';
        }

        Serial.printf("[Fetch] Got %d buses\n", count);

        vTaskDelay(pdMS_TO_TICKS(FETCH_INTERVAL_MS));
    }
}

void taskFetchStart() {
    xTaskCreatePinnedToCore(taskFetch, "Fetch", 8192, nullptr, 3, nullptr, 0);
}