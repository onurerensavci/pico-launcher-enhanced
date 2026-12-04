#pragma once
#include "core/math/Rgb.h"

/// @brief Metacritic's own bands: green from 75, yellow from 50, red below.
inline Rgb<8, 8, 8> ScoreColor(int score)
{
    if (score >= 75)
        return Rgb<8, 8, 8>(102, 204, 51);
    if (score >= 50)
        return Rgb<8, 8, 8>(255, 204, 51);
    return Rgb<8, 8, 8>(240, 60, 60);
}
