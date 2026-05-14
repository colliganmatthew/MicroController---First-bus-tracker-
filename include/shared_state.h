#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <string>

#define MAX_ARRIVALS 5

struct BusArrival {
    char    lineRef[8];       // e.g. "1", "72A"
    char    destination[32];  // e.g. "City Centre"
    int     minsUntil;        // minutes until arrival (-1 = due)
    bool    isRealtime;       // true = live GPS, false = scheduled
};

struct BusState {
    BusArrival arrivals[MAX_ARRIVALS];
    int        count         = 0;
    bool       wifiConnected = false;
    bool       fetchOk       = false;
    char       lastError[64] = "";
    uint32_t   lastFetchMs   = 0;
};

extern BusState          g_bus;
extern SemaphoreHandle_t g_busMutex;

void sharedStateInit();

struct BusLock {
    BusLock()  { xSemaphoreTake(g_busMutex, portMAX_DELAY); }
    ~BusLock() { xSemaphoreGive(g_busMutex); }
};