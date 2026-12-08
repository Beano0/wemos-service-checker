#pragma once
#include <Arduino.h>
#include <TM1638plus.h>

// strobe line
#define STROBE_TM D5
// clock line
#define CLOCK_TM D6
// data line
#define DIO_TM D7

class tmplus {
    TM1638plus tm{STROBE_TM, CLOCK_TM, DIO_TM, false};

    public:
        void init();

        // raw button byte: bit 0 = button 1 ... bit 7 = button 8
        byte button();

        // lower byte: bit i lights LED i+1
        void setLEDs(byte m);

        // up to 8 characters; a '.' lights the dot of the character before it
        void text(const char* s);

        // boot animation while WiFi connects
        void bootFrame(uint8_t frame);
};
