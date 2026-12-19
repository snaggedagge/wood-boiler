#ifndef WEBSERVER_CONFIGURATION_H
#define WEBSERVER_CONFIGURATION_H

#include <ESP8266WebServer.h>

class WebserverConfiguration {
private:
    const char* ssid;
    const char* password;
    ESP8266WebServer server;

    void connectToWiFi();
    void setupOtp();

    static const int MIN_TARGET_TEMPERATURE = 185;
    static const int MAX_TARGET_TEMPERATURE = 230;

    void handleStats();
    void handleTarget();
    void handleLogs();
    void handleNotFound();
public:
    WebserverConfiguration(const char* wifi_ssid, const char* wifi_password) : 
    ssid(wifi_ssid), password(wifi_password), server(80) { }

    void init(void (*resetDamper)());
    void handleUpdate();
    void reconnectIfDisconnected();
};

#endif