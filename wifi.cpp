#include "wifi.h"

void wifi::init() {
    // set WiFi mode
    WiFi.mode(WIFI_STA);
}

void wifi::begin() {
    // start to connect
    WiFi.begin(SSID, PASS);
    Serial.println("Connecting to WiFi...");
}

bool wifi::isConnected() {
    // easy bool for "are we connected"
    return WiFi.status() == WL_CONNECTED;
}

void wifi::reconnect() {
    Serial.println("WiFi down, retrying");
    WiFi.reconnect();
}
