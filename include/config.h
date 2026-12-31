#pragma once

#include <Arduino.h>

// Identity shared by startup and the WebUI.
#define FIRMWARE_VERSION "1.6.0-dev"

constexpr const char* PROJECT_NAME = "ESP32S3-Weather";
constexpr const char* PROJECT_REPO_URL = "https://github.com/anthonyjclarke/ESP32S3-Weather";
constexpr const char* AP_NAME = "ESP32S3-Weather";
constexpr const char* kFwVersion = FIRMWARE_VERSION;

namespace cfg {

constexpr int kScreenWidth  = 800;
constexpr int kScreenHeight = 480;

// Location settings:
// 1. Set kLocationName to the label you want to use for this dashboard.
// 2. Set latitude/longitude in decimal degrees. South is negative, east is positive.
// 3. kMapZoom controls the startup zoom. kMapZoomMin/kMapZoomMax set the touch-cycle
//    range. RainViewer radar is available up to zoom 7; higher zooms show the
//    base map without radar. OWM overlays retain the configured zoom range.
// 4. kDefaultMapStyle selects startup map base: 0 = dark, 1 = topo, 2 = OSM.
// 5. The base-map contrast/brightness values tune tile visibility on the LCD.

constexpr const char* kLocationName = "Putney, NSW, Australia";
constexpr double kLocationLatitude  = -33.8261;
constexpr double kLocationLongitude = 151.1063;
constexpr int kMapZoom    = 7;
constexpr int kMapZoomMin = 5;   // minimum touch-cycle zoom
constexpr int kMapZoomMax = 12;  // maximum touch-cycle zoom
constexpr int kRadarMaxZoom = 7; // RainViewer public API limit; higher zooms show base map only
constexpr int kDefaultMapStyle = 1;          // 0 = dark, 1 = topo, 2 = OSM
constexpr int kBaseMapContrastPercent = 125; // 100 = unchanged
constexpr int kBaseMapBrightness = 18;       // -255 to 255, applied after contrast
constexpr int kRadarOverlayAlphaPercent = 50; // 0 = invisible, 100 = opaque
constexpr int kCloudOverlayAlphaPercent = 50; // 0 = invisible, 100 = opaque
constexpr int kRainOverlayAlphaPercent  = 50; // 0 = invisible, 100 = opaque

constexpr const char* kWifiApName  = "ESP32S3-Weather";
constexpr const char* kOtaHostname = "ESP32S3-Weather";
constexpr const char* kNtpTimezone = "AEST-10AEDT,M10.1.0,M4.1.0/3";
constexpr int         kLayerCycleSecs = 30;
constexpr int         kRealtimeRefreshSecs = 3600; // hourly weather/map API refresh and cache freshness
constexpr int         kWeatherRetrySecs = 300; // retry failed weather/tiles after 5 minutes
constexpr uint32_t    kRenderTaskStackBytes = 32768;
constexpr UBaseType_t kRenderTaskPriority = 1;
constexpr uint32_t    kRenderStallWarnMs = 10000;
constexpr uint32_t    kRenderStallRepeatMs = 10000;

// Night sleep schedule:
// kSleepScheduleEnabled: master on/off (default off — enable via WebUI or set true here).
// kSleepOnHour / kSleepOnMinute: sleep-start time (display turns off). Window may cross
//   midnight (e.g. 22:00–07:00).
// kSleepOffHour / kSleepOffMinute: wake time (display turns back on).
// kSleepWakeDurationSecs: how long to stay awake after a touch during the sleep window.
// All values are overridden by NVS once saved from the WebUI.

constexpr bool kSleepScheduleEnabled  = false;
constexpr int  kSleepOnHour           = 22;
constexpr int  kSleepOnMinute         = 0;
constexpr int  kSleepOffHour          = 7;
constexpr int  kSleepOffMinute        = 0;
constexpr int  kSleepWakeDurationSecs = 300;

// Default hardware PWM level during the sleep window (0 off, 255 full).
constexpr uint8_t kSleepDimBrightness = 70;

}  // namespace cfg
