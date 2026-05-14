# MicroController---First-bus-tracker-
ESP32-based Bristol bus tracker built with PlatformIO and a hand-rolled FreeRTOS task architecture. Five pinned tasks distribute WiFi management, live BODS API fetching, JSON parsing, OLED display, and serial debug across both cores — with mutex-protected shared state keeping arrival data consistent between them.
