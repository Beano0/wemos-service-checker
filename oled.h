#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED display width, in pixels
#define SCREEN_WIDTH 128
// OLED display height, in pixels
#define SCREEN_HEIGHT 64

class oled {
    Adafruit_SSD1306 display{SCREEN_WIDTH, SCREEN_HEIGHT};

    public:
        void init();

        // boot animation while WiFi connects
        void bootFrame(uint8_t frame);

        // home screen: service name, plain or marked as selected
        void outName(String n);
        void outNameS(String n);

        // details screen
        void outAPI(String name, int httpCode, int serviceCode, String info);
};
