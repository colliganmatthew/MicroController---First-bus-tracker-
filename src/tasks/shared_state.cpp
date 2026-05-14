#include "shared_state.h"
#include <cstring>

// ✅ DEFINE globals (not extern here)
BusState g_bus;
SemaphoreHandle_t g_busMutex;

// ✅ DEFINE the function
void sharedStateInit() {
    g_busMutex = xSemaphoreCreateMutex();
    g_bus = {};
    // Optional: initialize struct safely
    // memset(&g_bus, 0, sizeof(g_bus));

}