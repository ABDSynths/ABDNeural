/*
  ==============================================================================

    SIMDWrapper.h
    Created: 31 Jan 2026
    Description: Portable 4-lane SIMD wrapper in pure C++20.

  ==============================================================================
*/

#pragma once

#include <cmath>

namespace NEURONiK::DSP::Utils {

/** 4 lanes escalares: semantica exacta de SIMDRegister<float> en WASM. */
struct SIMDFloat
{
    alignas (16) float lanes[4] { 0.0f, 0.0f, 0.0f, 0.0f };

    SIMDFloat() noexcept = default;

    explicit SIMDFloat (float v) noexcept
    {
        lanes[0] = lanes[1] = lanes[2] = lanes[3] = v;
    }

    static SIMDFloat fromRawArray (const float* ptr) noexcept
    {
        SIMDFloat r;
        r.lanes[0] = ptr[0];
        r.lanes[1] = ptr[1];
        r.lanes[2] = ptr[2];
        r.lanes[3] = ptr[3];
        return r;
    }

    void copyToRawArray (float* ptr) const noexcept
    {
        ptr[0] = lanes[0];
        ptr[1] = lanes[1];
        ptr[2] = lanes[2];
        ptr[3] = lanes[3];
    }

    float operator[] (int i) const noexcept { return lanes[i]; }
};

inline SIMDFloat operator+ (SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i) r.lanes[i] = a.lanes[i] + b.lanes[i];
    return r;
}

inline SIMDFloat operator- (SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i) r.lanes[i] = a.lanes[i] - b.lanes[i];
    return r;
}

inline SIMDFloat operator* (SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i) r.lanes[i] = a.lanes[i] * b.lanes[i];
    return r;
}

inline SIMDFloat& operator+= (SIMDFloat& a, SIMDFloat b) noexcept { a = a + b; return a; }
inline SIMDFloat& operator-= (SIMDFloat& a, SIMDFloat b) noexcept { a = a - b; return a; }

/** Mascara por lanes (bool escalar por lane), como SIMDRegister. */
struct SIMDMask
{
    bool b[4] { false, false, false, false };
    bool operator[] (int i) const noexcept { return b[i]; }
};

inline SIMDMask simdGreaterThanOrEqual (SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDMask m;
    for (int i = 0; i < 4; ++i) m.b[i] = a.lanes[i] >= b.lanes[i];
    return m;
}

inline SIMDFloat loadUnaligned (const float* ptr) noexcept { return SIMDFloat::fromRawArray (ptr); }
inline void    storeUnaligned (float* ptr, SIMDFloat v) noexcept { v.copyToRawArray (ptr); }

inline SIMDFloat setAll (float v) noexcept  { return SIMDFloat (v); }
inline SIMDFloat setZero() noexcept         { return SIMDFloat (0.0f); }

inline float sumRegister (SIMDFloat v) noexcept
{
    return v.lanes[0] + v.lanes[1] + v.lanes[2] + v.lanes[3];
}

inline SIMDFloat simdSelect (SIMDMask mask, SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i)
        r.lanes[i] = mask[i] ? a.lanes[i] : b.lanes[i];
    return r;
}

inline SIMDFloat simdMax (SIMDFloat a, SIMDFloat b) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i) r.lanes[i] = a.lanes[i] > b.lanes[i] ? a.lanes[i] : b.lanes[i];
    return r;
}

inline SIMDFloat absRegister (SIMDFloat v) noexcept
{
    SIMDFloat r;
    for (int i = 0; i < 4; ++i) r.lanes[i] = std::abs (v.lanes[i]);
    return r;
}

} // namespace NEURONiK::DSP::Utils
