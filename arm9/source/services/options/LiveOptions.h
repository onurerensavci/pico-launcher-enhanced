#pragma once
#include "common.h"

/// @brief The settings the views read while they run, copied from AppSettings at
///        start and changed from the options sheet behind the display settings.
struct LiveOptions
{
    /// AppSettings::autoDim is an index into this; 0 is off.
    static constexpr u16 kAutoDimSeconds[] = { 0, 15, 30, 60, 120 };

    u8 clock = 1;
    u8 autoDim = 0;
    bool coverBackground = false;
};

extern LiveOptions gLiveOptions;
