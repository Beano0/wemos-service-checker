#include "services.h"

// construct it all together
services::services(const char* name, const char* url, api& a, unsigned long interval)
  : name(name), url(url), apiRef(a), interval(interval) {}

bool services::check(bool force) {
  unsigned long now = millis();

  // not due yet
  if (!force && !firstRun && (now - lastCall < interval)) {
    return false;
  }

  firstRun = false;
  lastCall = now;
  // a failed call still changes the stored result (to the failure values),
  // so this returns true either way: there is a new result to show
  if (!apiRef.callAPI(url, lastCode, lastServiceCode, lastInfo)) {
    Serial.printf("%s: check failed\n", name);
  }
  // recovered: next time it goes down, alert again
  if (isUp()) muted = false;
  return true;
}

unsigned long services::msUntilNext() {
  if (firstRun) return 0;
  // time since boot - last call
  unsigned long elapsed = millis() - lastCall;
  // unsigned maths: interval - elapsed would wrap to a huge number if elapsed were bigger
  if (elapsed >= interval) return 0;
  return interval - elapsed;
}

bool services::isUp() {
  // easy comparison into bool
  return lastServiceCode == 200;
}

// basic return functions
const char* services::getName() {
  return name;
}
int services::getCode() {
  return lastCode;
}
int services::getServiceCode() {
  return lastServiceCode;
}
String services::getInfo() {
  return lastInfo;
}

// stop LED flickering by force
void services::mute() {
  muted = true;
}

// is LED flickering
bool services::isAlerting() {
  return !isUp() && !muted;
}
