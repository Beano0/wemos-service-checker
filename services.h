#pragma once
#include <Arduino.h>
#include "api.h"

// one monitored service: its URL, its own last result, and its own check timer
// (pointer array)
// by default if a service does not go in the array it is a nullptr
// as seen in main.ino you can literally just add another line
// change a thing or two around in adding it into list (services**)
// and set it up in used services

class services {
    const char* name;
    const char* url;
    // the one shared api object (reference!!!)
    api& apiRef;

    // last result
    int lastCode = 0;
    int lastServiceCode = 0;
    String lastInfo = "";

    // timing
    unsigned long interval;
    unsigned long lastCall = 0;
    bool firstRun = true;

    // LEDs muted
    bool muted = false;

    public:
        services(const char* name, const char* url, api& a, unsigned long interval);

        // runs a check if one is due (or if forced); returns true when it did
        bool check(bool force = false);

        // ms until the next check is due (0 = due now)
        unsigned long msUntilNext();

        // bool (is 200)
        bool isUp();

        // get info
        const char* getName();
        int getCode();
        int getServiceCode();
        String getInfo();

        // LEDs
        void mute();
        bool isAlerting();
};
