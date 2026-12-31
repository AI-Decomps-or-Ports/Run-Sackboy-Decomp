#include "Analytics.h"

#include <stdio.h>
#include <string.h>

Analytics::Analytics() {
    enabled = true;
    masterSwitch = false;
    memset(trackerIds, 0, sizeof(trackerIds));
    memset(active, 0, sizeof(active));
}

void Analytics::InitialiseTracker(AnalyticsTracker tracker, const char* id) {
    if (active[tracker])
        return;
    strncpy(trackerIds[tracker], id, ID_SIZE - 1);
    Resource::AnalyticsInitialiseTracker(trackerIds[tracker]);
    active[tracker] = true;
}

bool Analytics::GetTracker(AnalyticsTracker tracker) { return active[tracker]; }
const char* Analytics::GetTrackerString(AnalyticsTracker tracker) { return trackerIds[tracker]; }

/** ORIGINAL BEHAVIOR: finds the first tracker that has a different id; the test for strcmp is the wrong way round. */
int Analytics::GetTrackerID(const char* id) {
    for (u32 i = 0; i < TRACKER_COUNT; i++)
        if (strcmp(id, trackerIds[i]))
            return i;
    return 0;
}

void Analytics::MasterSwitch(bool on) {
    masterSwitch = on;
    if (on == true)
        Resource::AnalyticsEnable(enabled);
    else
        Resource::AnalyticsEnable(false);
}

void Analytics::Enable(bool enable) {
    enabled = enable;
    if (masterSwitch)
        Resource::AnalyticsEnable(enable);
    else
        Resource::AnalyticsEnable(false);
}

void Analytics::StartSession() {
    for (int i = 0; i < TRACKER_COUNT; i++)
        if (active[i])
            Resource::AnalyticsSendEvent(trackerIds[i], "Session", "Start", "Yes", 1);
}

void Analytics::EndSession() {
    for (int i = 0; i < TRACKER_COUNT; i++)
        if (active[i])
            Resource::AnalyticsSendEvent(trackerIds[i], "Session", "End", "Yes", 1);
}

void Analytics::SendEvent(AnalyticsTracker tracker, const char* category, const char* action, const char* label, int value) {
    if (active[tracker])
        Resource::AnalyticsSendEvent(trackerIds[tracker], category, action, label, value);
}

void Analytics::SendCustomDimension(AnalyticsTracker tracker, AnalyticsDimensions dimension, const char* value) {
    if (active[tracker])
        Resource::AnalyticsSendCustomDimension(trackerIds[tracker], dimension, value);
}

void Analytics::SendCustomMetric(AnalyticsTracker tracker, AnalyticsMetrics metric, int value) {
    if (active[tracker]) {
        char text[128];
        sprintf(text, "%d", value);
        Resource::AnalyticsSendCustomMetric(trackerIds[tracker], metric, text);
    }
}

void Analytics::SendSocial(AnalyticsTracker tracker, const char* network, const char* action, const char* target) {
    if (active[tracker])
        Resource::AnalyticsSendSocial(trackerIds[tracker], network, action, target);
}

Analytics::~Analytics() {}
