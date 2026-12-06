#pragma once

#include <cmath>

namespace character
{
// Yin projects the original host positions 1–20 onto its 1:1–2:1 range.
constexpr float hostToYinRatio (float hostRatio) noexcept
{
    return 1.0f + (hostRatio - 1.0f) / 19.0f;
}

constexpr float yinToHostRatio (float yinRatio) noexcept
{
    return 1.0f + (yinRatio - 1.0f) * 19.0f;
}

// Preserve the existing 1:1–20:1 host positions. The next unit of travel
// reaches infinite compression, then continues through negative output slopes.
constexpr float hostToYangReciprocal (float hostRatio) noexcept
{
    return hostRatio <= 20.0f ? 1.0f / hostRatio
         : hostRatio <= 21.0f ? (21.0f - hostRatio) / 20.0f
                              : -(hostRatio - 21.0f) / 19.0f;
}

inline float hostToYangRatio (float hostRatio) noexcept
{
    const auto reciprocal = hostToYangReciprocal (hostRatio);
    return std::abs (reciprocal) < 1.0e-6f ? INFINITY : 1.0f / reciprocal;
}

inline float yangToHostRatio (float ratio) noexcept
{
    if (std::isinf (ratio)) return 21.0f;
    if (ratio < 0.0f) return 21.0f - 19.0f / ratio;
    return ratio <= 20.0f ? ratio : 21.0f - 20.0f / ratio;
}
}
