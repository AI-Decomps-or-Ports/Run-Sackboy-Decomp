#pragma once
#include "types.h"

enum AnalyticsTracker { ANALYTICS_TRACKER_0 };
enum AnalyticsMetrics { ANALYTICS_METRIC_0 };
enum AnalyticsDimensions { ANALYTICS_DIMENSION_0 };

/** Usage reports for up to two trackers (Google Analytics properties). */
class Analytics {
public:
    enum { TRACKER_COUNT = 2, ID_SIZE = 14 };

    char trackerIds[TRACKER_COUNT][ID_SIZE];  /* 0x0 */
    bool active[TRACKER_COUNT];               /* 0x1c */
    bool enabled;                             /* 0x1e */
    bool masterSwitch;                        /* 0x1f: nothing is sent while this is off */

    Analytics();
    ~Analytics();
    void InitialiseTracker(AnalyticsTracker tracker, const char* id);
    bool GetTracker(AnalyticsTracker tracker);
    const char* GetTrackerString(AnalyticsTracker tracker);
    int GetTrackerID(const char* id);
    void MasterSwitch(bool on);
    void Enable(bool enable);
    void StartSession();
    void EndSession();
    void SendEvent(AnalyticsTracker tracker, const char* category, const char* action, const char* label, int value);
    void SendCustomDimension(AnalyticsTracker tracker, AnalyticsDimensions dimension, const char* value);
    void SendCustomMetric(AnalyticsTracker tracker, AnalyticsMetrics metric, int value);
    void SendSocial(AnalyticsTracker tracker, const char* network, const char* action, const char* target);
};

namespace Resource {
void AnalyticsInitialiseTracker(const char* id);
void AnalyticsEnable(bool enable);
void AnalyticsSendEvent(const char* id, const char* category, const char* action, const char* label, int value);
void AnalyticsSendCustomMetric(const char* id, AnalyticsMetrics metric, const char* value);
void AnalyticsSendCustomDimension(const char* id, AnalyticsDimensions dimension, const char* value);
void AnalyticsSendSocial(const char* id, const char* network, const char* action, const char* target);
}
