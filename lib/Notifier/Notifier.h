#ifndef NOTIFIER_H
#define NOTIFIER_H

#include <Arduino.h>

// Sends push notifications through ntfy (https://ntfy.sh).
// Subscribe to the same topic in the ntfy app on the phone; the Garmin watch
// mirrors the phone notification if the ntfy app is enabled in Garmin Connect.
class Notifier {
public:
    explicit Notifier(const char* topic) : topic(topic) {}

    // Blocking (a second or two). Sends at most one message per title: once ntfy has accepted a
    // message with a given title, later calls with that title are no-ops. A failed send (e.g. WiFi
    // down) is not recorded, so it is retried on the next call.
    // Returns true if the message was sent now or the title had already been sent.
    // priority: "min", "low", "default", "high", "urgent"
    bool send(const char* title, const String& message, const char* tags = "fire", const char* priority = "default");

    // True if a message with this title has already been sent successfully. Check this before
    // building an expensive message String in a condition that stays true for a long time.
    bool hasSent(const char* title) const;

private:
    static const uint8_t MAX_TITLES = 8;
    const char* topic;
    uint32_t sentTitles[MAX_TITLES];  // Hashes of sent titles, to avoid storing strings
    uint8_t sentCount = 0;

    static uint32_t hashTitle(const char* title);
    bool post(const char* title, const String& message, const char* tags, const char* priority);
};

#endif
