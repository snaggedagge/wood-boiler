#include "Notifier.h"

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>

uint32_t Notifier::hashTitle(const char* title) {
    uint32_t hash = 2166136261u;  // FNV-1a
    for (; *title; title++) {
        hash = (hash ^ (uint8_t)*title) * 16777619u;
    }
    return hash;
}

bool Notifier::hasSent(const char* title) const {
    uint32_t hash = hashTitle(title);
    for (uint8_t i = 0; i < sentCount; i++) {
        if (sentTitles[i] == hash) {
            return true;
        }
    }
    return false;
}

bool Notifier::send(const char* title, const String& message, const char* tags, const char* priority) {
    if (hasSent(title)) {
        return true;
    }
    if (!post(title, message, tags, priority)) {
        return false;
    }
    if (sentCount < MAX_TITLES) {
        sentTitles[sentCount++] = hashTitle(title);
    }
    return true;
}

bool Notifier::post(const char* title, const String& message, const char* tags, const char* priority) {
    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    BearSSL::WiFiClientSecure client;
    client.setInsecure();               // No certificate validation; the topic name is the only "secret"
    client.setBufferSizes(512, 512);    // Keep TLS RAM usage low
    client.setTimeout(5000);

    HTTPClient http;
    http.setTimeout(5000);
    String url = String("https://ntfy.sh/") + topic;
    if (!http.begin(client, url)) {
        return false;
    }
    http.addHeader("Title", title);
    http.addHeader("Tags", tags);
    http.addHeader("Priority", priority);
    int code = http.POST(message);
    http.end();
    return code == 200;
}
