#pragma once
#include <Arduino.h>

// stateless request tool: calls one health endpoint and hands the results back
// this purely exists to make life easier
class api {
    public:
        // Returns true if the server answered with JSON.
        // On any failure the outputs hold: httpCode -1 (or the real HTTP code),
        // serviceCode -1, info "no response"
        bool callAPI(const char* url, int& httpCode, int& serviceCode, String& info);
};
