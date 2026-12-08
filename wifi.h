#pragma once
#include <ESP8266WiFi.h>

class wifi {
    // password redacted
    const char* SSID = "mywifinetwork";
    const char* PASS = "mywifipassword";

    public:
        // station (client) mode
        void init();

        // start connecting; returns straight away
        void begin();
        bool isConnected();

        // nudge a reconnect
        void reconnect();
};
