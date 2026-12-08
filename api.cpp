#include "api.h"
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>

bool api::callAPI(const char* url, int& httpCode, int& serviceCode, String& info) {
    // failure values first: every path below only overwrites what it actually received
    httpCode = -1;
    serviceCode = -1;
    info = "no response";

    if (WiFi.status() != WL_CONNECTED) return false;

    BearSSL::WiFiClientSecure client;
    // partial encryption
    // TLS
    // MITM is possible
    // fix WOULD be root CA + NTP buuuut saving time cause this is big enough for me
    client.setInsecure();

    HTTPClient https;
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    // info + debug to serial
    Serial.println(url);

    if (!https.begin(client, url)) {
        Serial.println("Could not start the request (bad URL?)");
        return false;
    }
    https.addHeader("User-Agent", "WeMos-D1-R2");
    https.addHeader("Accept", "application/json");

    int code = https.GET();
    if (code <= 0) {
        // negative = no HTTP response at all (DNS, TLS, timeout...)
        Serial.printf("Connection failed: %s\n", https.errorToString(code).c_str());
        https.end();
        return false;
    }

    httpCode = code;
    Serial.printf("HTTP status: %d\n", code);

    // read the body even when it isn't 200 (e.g. a 503 still carries JSON)
    String payload = https.getString();
    https.end();

    // doc is just json storage
    // err is if json transfer to doc worked or not
    // payload's json is put into doc
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err) {
        // e.g. Cloudflare's HTML error page when the tunnel is down
        Serial.println("Non-JSON response");
        return false;
    }

    serviceCode = doc["service-code"] | -1;
    info = doc["info"] | "no info";
    Serial.printf("Service code: %d\n", serviceCode);
    return true;
}
