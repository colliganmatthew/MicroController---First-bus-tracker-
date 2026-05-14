#pragma once

// WiFi
#define WIFI_SSID       "TP-Link_8080_EXT"
#define WIFI_PASSWORD   "70203455"

// BODS API — https://data.bus-data.dft.gov.uk
#define TRANSPORT_API_APP_ID   "4986ea46"
#define TRANSPORT_API_APP_KEY "09e5594b6f320997976ca806dca136e3"
#define BUS_STOP_ATCO "0100BRP90207"


// Stop ATCO code — find yours at https://www.transportapi.com/map/
// Example: Bristol Bus Station stop

// How many buses to show (max MAX_ARRIVALS)
#define BUSES_TO_SHOW   4

// Fetch interval in ms (30 seconds is polite to the API)
#define FETCH_INTERVAL_MS  30000

// OLED
#define OLED_ADDRESS    0x3C
#define OLED_WIDTH      128
#define OLED_HEIGHT     64

// Display refresh
#define DISPLAY_REFRESH_MS  500