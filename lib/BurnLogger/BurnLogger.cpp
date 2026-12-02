#include <LittleFS.h>
#include <ArduinoJson.h>
#include <time.h>
#include "BurnLogger.h"

Stats BurnLogger::stats;
bool firstLog = true;

void BurnLogger::addEntry(int burnTimeMinutes, int exhaustTemperature, float correction)
{
    fs::File logs = LittleFS.open(getLogFilename(), firstLog ? "w" : "r+");
    if (logs.size() > 0)
        logs.seek(1, SeekEnd);
    logs.printf("%c{\"correction\":%.2f,\"exhaustTemperature\":%d,\"burnTimeMinutes\":%d}]",
        firstLog ? '[' : ',', correction, exhaustTemperature, burnTimeMinutes);
    logs.close();
    firstLog = false;
}

void BurnLogger::shutdown(unsigned long effectiveBurnTimeMinutes)
{
    fs::File info = LittleFS.open(getInfoFilename(), LittleFS.exists(getInfoFilename()) ? "r+" : "w");
    JsonDocument doc;
    time_t now;
    time(&now);
    if (info.size() > 0) {
        deserializeJson(doc, info);
    }
    else {
        doc["completeBurnTimeMinutes"] = 0;
        doc["numberOfBurns"] = 0;
        doc["since"] = now;
    }
    doc["completeBurnTimeMinutes"] = effectiveBurnTimeMinutes + doc["completeBurnTimeMinutes"].as<unsigned long>();
    doc["numberOfBurns"] = doc["numberOfBurns"].as<unsigned long>() + 1;
    info.seek(0, SeekSet);
    serializeJson(doc, info);
    info.close();

    bool fileExists = LittleFS.exists(getStatisticsFilename());
    fs::File statistics = LittleFS.open(getStatisticsFilename(), fileExists ? "r+" : "w");
    if (statistics.size() > 0)
        statistics.seek(1, SeekEnd);
    statistics.printf("%c{\"effectiveBurnTimeMinutes\":%ld,\"time\":%lld}]",
        !fileExists ? '[' : ',', effectiveBurnTimeMinutes, now);
    statistics.close();
}

// Total burn time of all completed (logged) burns, 0 if none yet.
unsigned long BurnLogger::getCompleteBurnTimeMinutes()
{
    if (!LittleFS.exists(getInfoFilename()))
        return 0;
    fs::File info = LittleFS.open(getInfoFilename(), "r");
    JsonDocument doc;
    deserializeJson(doc, info);
    info.close();
    return doc["completeBurnTimeMinutes"].as<unsigned long>();
}

const char* BurnLogger::getLogFilename()
{
    return "/logs.json";
}

const char* BurnLogger::getInfoFilename()
{
    return "/info.json";
}

const char* BurnLogger::getStatisticsFilename()
{
    return "/statistics.json";
}

Stats& BurnLogger::getStats()
{
    return stats;
}