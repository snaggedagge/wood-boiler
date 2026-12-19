
#include "WebserverConfiguration.h"

#include <avr/pgmspace.h>
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>

#include "BurnLogger.h"
#include "BoilerPage.h"

void WebserverConfiguration::connectToWiFi() {
    WiFi.begin(ssid, password);
}

void WebserverConfiguration::setupOtp() { // Over the air programming. Enables flashing over WIFI
    ArduinoOTA.setHostname("wood-boiler");
    ArduinoOTA.begin();
}

void WebserverConfiguration::init(void (*resetDamper)()) {
    WiFi.mode(WIFI_STA);
    connectToWiFi();
    setupOtp();

    server.onNotFound([this]() { handleNotFound(); });
    server.on("/restart", [this]() { ESP.restart(); }); 
    server.on("/api/stats", [this]() { handleStats(); });
    server.on("/api/target", [this]() { handleTarget(); });
    server.serveStatic("/api/info", LittleFS, BurnLogger::getInfoFilename(), "no-cache");
    server.serveStatic("/api/logs", LittleFS, BurnLogger::getLogFilename(), "no-cache");
    server.serveStatic("/api/statistics", LittleFS, BurnLogger::getStatisticsFilename(), "no-cache");
    server.collectHeaders("Origin");
    server.on("/api/damper/reset", HTTP_POST, [this, resetDamper]() {
        const String ip = WiFi.localIP().toString();
        if (server.hostHeader() != ip || server.header("Origin") != "http://" + ip) {
            server.send(403, "text/plain", "Use the local boiler page");
            return;
        }
        if (!BurnLogger::getStats().heating) {
            server.send(409, "text/plain", "Heating is off");
            return;
        }
        resetDamper();
        server.send(204);
    });
    server.on("/", HTTP_GET, [this]() {
        server.sendHeader("Content-Encoding", "gzip");
        server.sendHeader("Cache-Control", "no-cache");
        server.send_P(200, "text/html", boilerPage, sizeof(boilerPage) - 1);
    });
    server.begin(); 
}

void WebserverConfiguration::handleUpdate() {
    ArduinoOTA.handle();
    server.handleClient();
}

void WebserverConfiguration::reconnectIfDisconnected() {
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.disconnect();
        connectToWiFi();
    }
}

void WebserverConfiguration::handleStats() {
    Stats& stats = BurnLogger::getStats();
    char json[380];
    snprintf(json, sizeof(json),
            "{\"exhaustTemperature\":%d,"
            "\"waterTemperature\":%d,"
            "\"burnTime\":%d,"
            "\"targetExhaustTemperature\":%d,"
            "\"lowerExhaustLimit\":%d,"
            "\"upperExhaustLimit\":%d,"
            "\"primaryAirDamper\":%d,"
            "\"freeHeap\":%d,"
            "\"heapFragmentation\":%d,"
            "\"resetReason\":\"%s\","
            "\"heating\":%s,"
            "\"notifyOnTarget\":%s}",
            stats.exhaustTemperature, stats.waterTemperature, stats.burnTimeMinutes, stats.targetExhaustTemperature,
            stats.lowerExhaustLimit, stats.upperExhaustLimit, stats.primaryAirDamperPosition,
            ESP.getFreeHeap(), ESP.getHeapFragmentation(), ESP.getResetReason().c_str(), stats.heating? "true" : "false",
            stats.notifyOnTarget ? "true" : "false");
  server.send(200, "application/json", json);
}

// /api/target?value=185..230&notify=0|1 (either parameter optional). Not persisted: defaults are restored on boot.
void WebserverConfiguration::handleTarget() {
    Stats& stats = BurnLogger::getStats();
    if (server.hasArg("value")) {
        int value = server.arg("value").toInt();
        if (value < MIN_TARGET_TEMPERATURE || value > MAX_TARGET_TEMPERATURE) {
            server.send(400, "text/plain", "value must be 185-230");
            return;
        }
        stats.targetExhaustTemperature = value;
    }
    if (server.hasArg("notify")) {
        stats.notifyOnTarget = server.arg("notify") == "1";
    }
    handleStats();
}

void WebserverConfiguration::handleNotFound() {
    String path = server.uri();
    if (path.startsWith("/test/")) {
        int number = path.substring(6).toInt();
        BurnLogger::getStats().primaryAirDamperPosition += number;
    }
    server.sendHeader("Location", "/",true);
    server.send(200, "text/plane","");
}