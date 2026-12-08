#include <Arduino.h>
#include "wifi.h"
#include "oled.h"
#include "tmplus.h"
#include "api.h"
#include "services.h"

/*
ESP8266 service monitor

polls health endpoints over HTTPS. Each returns JSON:
    {"service-code": <number>, "info": "<text>"}
- LEDs: one per service; a down service blinks for 10 s every minute (until muted)
- OLED: home screen = highlighted service name (*** = selected);
    details pop up for 10s on a new result or button 7 (7seg display)
- 7-seg: up/down summary, "no net" when WiFi is down, or a countdown (button 6)

buttons (value from t.button() -> action):
1 - left
2 - right
4 - select
8 - deselect
16  force a check (selected service)
32  countdown to next (selected service)
64  show details (selected service)
128 mute its LED (selected service)

Wiring (breadboard row 3 = 3V3, row 4 = GND):
OLED   SDA -> D2, SCL -> D1, address 0x3C
TM1638 STB -> D5, CLK -> D6, DIO -> D7, powered from 3V3
*/

wifi w;
oled o;
tmplus t;
api a;

// name, URL, shared api object, how often to check
// 10 minutes
const unsigned long CHECK_MS = 10UL * 60UL * 1000UL;
services s0("portfolio", "https://theapi.beano-net.co.uk/health?code=200", a, CHECK_MS);
services s1("second", "https://theapi.beano-net.co.uk/health/service", a, CHECK_MS);

// one per LED
const uint8_t MAX_SERVICES = 8;
// the rest are nullptr
services* list[MAX_SERVICES] { &s0, &s1 };
const uint8_t SERVICE_COUNT = 2;

// menu
// highlighted service
uint8_t idx = 0;
// selected service, -1 = none
int selected = -1;

// buttons
const unsigned long BTN_COOLDOWN = 200;
unsigned long lastPress = 0;

// OLED details screen
const unsigned long DETAILS_MS = 10000;
bool showingDetails = false;
unsigned long detailsStart = 0;

// 7-seg countdown
const unsigned long COUNTDOWN_MS = 10000;
bool showingCountdown = false;
unsigned long countdownStart = 0;
unsigned long lastCountdownDraw = 0;

// WiFi
const unsigned long RETRY_MS = 10000;
bool wasOnline = true;
unsigned long lastRetry = 0;

// stuff to help with OLED's info display process & 7segs

// OLED: the highlighted service's name (with *** if it's the selected one)
void drawHome() {
    showingDetails = false;
    if (!list[idx]) return;
    if (selected == idx) o.outNameS(list[idx]->getName());
    else o.outName(list[idx]->getName());
}

// OLED: one service's last result, for DETAILS_MS
void showDetails(uint8_t i) {
    if (!list[i]) return;
    o.outAPI(list[i]->getName(), list[i]->getCode(), list[i]->getServiceCode(), list[i]->getInfo());
    showingDetails = true;
    detailsStart = millis();
}

// 7-seg default: "UP1  dn1", or "no net" while WiFi is down
void drawSummary() {
    if (!w.isConnected()) {
        // padded to 8 so no old characters are left behind
        t.text("no net  ");
        return;
    }
    unsigned int up = 0;
    unsigned int down = 0;
    for (uint8_t i = 0; i < MAX_SERVICES; i++) {
        if (!list[i]) continue;
        if (list[i]->isUp()) up++;
        else down++;
    }
    char buf[12];
    snprintf(buf, sizeof(buf), "UP%u  dn%u", up, down);
    t.text(buf);
}

// 7-seg: time until the highlighted service's next check, e.g. "nt  9.45"
void drawCountdown() {
    if (!list[idx]) return;
    unsigned long ms = list[idx]->msUntilNext();
    unsigned long mins = ms / 60000UL;
    unsigned long secs = (ms / 1000UL) % 60;
    char buf[12];
    snprintf(buf, sizeof(buf), "nt  %2lu.%02lu", mins, secs);
    t.text(buf);
}

// after a check: details on the OLED, refresh the summary (unless the countdown is up)
void showResult(uint8_t i) {
    showDetails(i);
    if (!showingCountdown) drawSummary();
}

// setup / loop

void setup() {
    // baud rate for serial monitor
    // cisco IOS XE teaches youa thing or two about serial ;]
    // and can't forget IOS on an 891F-K9!!!
    Serial.begin(115200);

    // init OLED + Tmplus
    o.init();
    t.init();

    // start connecting, animate both displays until it's up
    w.init();
    w.begin();
    uint8_t frame = 0;
    while (!w.isConnected()) {
        o.bootFrame(frame);
        t.bootFrame(frame);
        // uint8_t wraps 255 -> 0 by itself
        frame++;
        delay(100);
    }
    Serial.println("WiFi connected");

    // graphics
    drawHome();
    drawSummary();
}

void loop() {
    // WiFi -  only react when it changes, so the displays aren't redrawn every loop
    bool online = w.isConnected();
    if (online != wasOnline) {
        wasOnline = online;
        if (!showingCountdown) drawSummary();
    }
    if (!online && millis() - lastRetry >= RETRY_MS) {
        lastRetry = millis();
        w.reconnect();
    }

    // services: skipped while offline, or every service would be marked down
    if (online) {
        for (uint8_t i = 0; i < MAX_SERVICES; i++) {
            if (!list[i]) continue;
            if (list[i]->check()) showResult(i);
        }
    }

    // read the time AFTER the checks: a check can block for a few seconds, and an
    // older "now" minus a newer start time would wrap round to a huge number
    unsigned long now = millis();

    // buttons
    byte b = t.button();
    if (b && now - lastPress >= BTN_COOLDOWN) {
        lastPress = now;
        // action buttons only work on the selected service
        bool onSelected = (selected == idx) && list[idx];

        switch (b) {
            // first button
            // left
            case 1:
                if (idx == 0) idx = SERVICE_COUNT - 1;
                else idx--;
                drawHome();
                break;
            // second button
            // right
            case 2:
                if (idx == SERVICE_COUNT - 1) idx = 0;
                else idx++;
                drawHome();
                break;
            // third button
            // select (one at a time)
            case 4:
                if (selected == -1) {
                    selected = idx;
                    drawHome();
                }
                break;
            // fourth button
            // deselect
            case 8:
                selected = -1;
                drawHome();
                break;
            // fifth button
            // force an api call now
            case 16:
                if (onSelected && online) {
                    list[idx]->check(true);
                    showResult(idx);
                }
                break;
            // sixth button
            // countdown to the next check, for COUNTDOWN_MS
            case 32:
                if (onSelected) {
                    showingCountdown = true;
                    countdownStart = now;
                    lastCountdownDraw = now;
                    drawCountdown();
                }
                break;
            // seventh button
            // details
            case 64:
                if (onSelected) showDetails(idx);
                break;
            // eigth button
            // mute this service's LED until it recovers
            case 128:
                if (onSelected) list[idx]->mute();
                break;
        }
    }

    // timers
    // Re-read the time: a button (force check, details) may have started a
    // timer after `now` was read, and old now - newer start would wrap round
    now = millis();
    if (showingDetails && now - detailsStart >= DETAILS_MS) {
        drawHome();
    }
    if (showingCountdown) {
        if (now - countdownStart >= COUNTDOWN_MS) {
            showingCountdown = false;
            drawSummary();
        } else if (now - lastCountdownDraw >= 1000UL) {
            // tick once a second
            lastCountdownDraw = now;
            drawCountdown();
        }
    }

    // LEDs: bit i = service i is down and not muted
    byte alertMask = 0;
    for (uint8_t i = 0; i < MAX_SERVICES; i++) {
        if (!list[i]) continue;
        if (list[i]->isAlerting()) alertMask |= (1 << i);
    }
    // first 10 s of every minute
    bool onPhase = (now % 60000UL) < 10000UL;
    // 500 ms on, 500 ms off
    bool blinkOn = (now / 500UL) % 2 == 0;
    if (alertMask && onPhase && blinkOn) t.setLEDs(alertMask);
    else t.setLEDs(0);
}
