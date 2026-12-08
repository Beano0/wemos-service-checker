#include "tmplus.h"

void tmplus::init() {
    // prep function for setup()
    tm.displayBegin();
}

byte tmplus::button() {
    // return a byte of button data
    return tm.readButtons();
}

void tmplus::setLEDs(byte m) {
    // LED handling wrapper
    tm.setLEDs(m);
}

void tmplus::text(const char* s) {
    // 7seg output
    tm.displayText(s);
}

void tmplus::bootFrame(uint8_t frame) {
    // one segment runs round the outer ring of a digit (bits 0-5 = segments a-f),
    // then moves on to the next digit
    uint8_t pos = (frame / 6) % 8;
    // the digit before, wrapping 0 -> 7
    uint8_t prev = (pos + 7) % 8;
    // clear it, or every digit stays lit
    tm.display7Seg(prev, 0);
    tm.display7Seg(pos, 1 << (frame % 6));
}
