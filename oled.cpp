#include "oled.h"
#include <Streaming.h>

#define OLED_SCREEN_I2C_ADDRESS 0x3C

void oled::init() {
    display.begin(SSD1306_SWITCHCAPVCC, OLED_SCREEN_I2C_ADDRESS);
    // library splash screen
    display.display();
    delay(2000);
    display.clearDisplay();
    display.setCursor(0, 0);
    // a line is 21 chars at this size
    display.setTextSize(1);
    display.setTextColor(WHITE);
}

void oled::bootFrame(uint8_t frame) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display << "Connecting to WiFi";

    // progress bar: outline, then a fill that grows and starts again
    display.drawRect(0, 30, 128, 10, WHITE);
    // 0..120 px wide
    display.fillRect(2, 32, (frame % 21) * 6, 6, WHITE);
    display.display();
}

void oled::outName(String n) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display << "\n\n" << n << "\n";
    display.display();
}

void oled::outNameS(String n) {
    display.clearDisplay();
    display.setCursor(0, 0);
    // displays:
    /*
        ***

      portfolio


    */
    // as example
    display << "    ***\n\n" << n << "\n";
    display.display();
}

void oled::outAPI(String name, int httpCode, int serviceCode, String info) {
    display.clearDisplay();
    display.setCursor(0, 0);
    // the name of the service
    // the API status code
    // service downstream code
    // service downstream code info
    display << "Service: " << name << "\n";
    display << "Status code: " << httpCode << "\n";
    display << "Service code: " << serviceCode << "\n";
    display << "Info: " << info;
    display.display();
}
