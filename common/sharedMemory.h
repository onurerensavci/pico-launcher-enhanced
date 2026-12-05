#pragma once

#define SHARED_KEY_XY           (*(vu16*)0x02FFFFA8)
#define SHARED_TOUCH_X          (*(vu16*)0x02FFFFAA)
#define SHARED_TOUCH_Y          (*(vu16*)0x02FFFFAC)
/// @brief Battery state the ARM7 reads about once a second, see BatteryState.
#define SHARED_BATTERY          (*(vu16*)0x02FFFFAE)

/// @brief The time of day for the app bar's clock, which the ARM7 reads from the RTC
///        itself twice a second on its main loop: SHARED_CLOCK_VALID, then the
///        hour (24 hour) and the minute as the RTC gives them, in BCD.
///        Read this way, not over the RTC's IPC channel: a read every second there
///        ran the RTC from the ARM7's IPC interrupt and, with the theme's music
///        playing, crashed the ARM7 in some builds.
#define SHARED_CLOCK            (*(vu32*)0x02FFFFB0)
#define SHARED_CLOCK_VALID      (1u << 31)
#define SHARED_CLOCK_HOUR(v)    (((v) >> 8) & 0x3F)
#define SHARED_CLOCK_MINUTE(v)  ((v) & 0x7F)

/// @brief Values of SHARED_BATTERY.
///        DS and DS Lite only say whether the battery is low, and the DS Lite
///        whether a charger is plugged in; a DSi or 3DS in DSi mode gives a level.
enum BatteryState
{
    BATTERY_STATE_UNKNOWN = 0,
    /// DS/DS Lite: not low. DSi: three quarters or more.
    BATTERY_STATE_GOOD = 1,
    /// DS Lite: charger plugged in. DSi: a quarter to a half.
    BATTERY_STATE_MEDIUM = 2,
    /// DS/DS Lite: low (the power LED turns red). DSi: almost empty.
    BATTERY_STATE_LOW = 3
};
