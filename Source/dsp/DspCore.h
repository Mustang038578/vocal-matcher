// Small DSP building blocks shared by the real-time engine and the offline analysis.
// Formulas are ports of prototype/js/dsp.js and must stay bit-compatible in behaviour.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vm
{
constexpr double kPi = 3.14159265358979323846;

inline double dbToLin (double db) { return std::pow (10.0, db / 20.0); }
inline double linToDb (double x) { return 20.0 * std::log10 (std::max (1e-12, x)); }
template <typename T> inline T clampv (T v, T lo, T hi) { return std::max (lo, std::min (hi, v)); }

enum class BqType { hp, lp, bp, peak, lowshelf, highshelf };

/** RBJ biquad, transposed direct form II, double precision (same as the JS prototype). */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    static Biquad make (BqType type, double fs, double f0, double gainDb, double q)
    {
        Biquad f;
        f.setCoefs (type, fs, f0, gainDb, q);
        return f;
    }

    /** Recompute coefficients, keeping the filter state (for smooth parameter changes). */
    void setCoefs (BqType type, double fs, double f0, double gainDb, double q)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * std::min (f0, fs * 0.45) / fs;
        const double cs = std::cos (w0), sn = std::sin (w0);
        const double alpha = sn / (2.0 * q);
        double B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;
        switch (type)
        {
            case BqType::hp:
                B0 = (1 + cs) / 2; B1 = -(1 + cs); B2 = (1 + cs) / 2; A0 = 1 + alpha; A1 = -2 * cs; A2 = 1 - alpha; break;
            case BqType::lp:
                B0 = (1 - cs) / 2; B1 = 1 - cs; B2 = (1 - cs) / 2; A0 = 1 + alpha; A1 = -2 * cs; A2 = 1 - alpha; break;
            case BqType::bp:
                B0 = alpha; B1 = 0; B2 = -alpha; A0 = 1 + alpha; A1 = -2 * cs; A2 = 1 - alpha; break;
            case BqType::peak:
                B0 = 1 + alpha * A; B1 = -2 * cs; B2 = 1 - alpha * A; A0 = 1 + alpha / A; A1 = -2 * cs; A2 = 1 - alpha / A; break;
            case BqType::lowshelf:
            {
                const double s2 = 2 * std::sqrt (A) * alpha;
                B0 = A * ((A + 1) - (A - 1) * cs + s2); B1 = 2 * A * ((A - 1) - (A + 1) * cs); B2 = A * ((A + 1) - (A - 1) * cs - s2);
                A0 = (A + 1) + (A - 1) * cs + s2; A1 = -2 * ((A - 1) + (A + 1) * cs); A2 = (A + 1) + (A - 1) * cs - s2;
                break;
            }
            case BqType::highshelf:
            {
                const double s2 = 2 * std::sqrt (A) * alpha;
                B0 = A * ((A + 1) + (A - 1) * cs + s2); B1 = -2 * A * ((A - 1) + (A + 1) * cs); B2 = A * ((A + 1) + (A - 1) * cs - s2);
                A0 = (A + 1) - (A - 1) * cs + s2; A1 = 2 * ((A - 1) - (A + 1) * cs); A2 = (A + 1) - (A - 1) * cs - s2;
                break;
            }
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    inline double tick (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }

    /** Magnitude in dB at frequency f. */
    double magDb (double fs, double f) const
    {
        const double w = 2 * kPi * f / fs;
        const double nr = b0 + b1 * std::cos (w) + b2 * std::cos (2 * w), ni = -(b1 * std::sin (w) + b2 * std::sin (2 * w));
        const double dr = 1 + a1 * std::cos (w) + a2 * std::cos (2 * w), di = -(a1 * std::sin (w) + a2 * std::sin (2 * w));
        return 10 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di) + 1e-30);
    }
};

/** Power-of-two ring buffer with fractional read (linear interpolation, as modDelayRead in the JS). */
struct Ring
{
    std::vector<double> buf;
    uint32_t mask = 0;
    int64_t w = 0; // absolute index of the next write

    void allocate (int minSize)
    {
        uint32_t n = 1;
        while ((int) n < minSize + 4) n <<= 1;
        buf.assign (n, 0.0);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0); w = 0; }
    inline void push (double x) { buf[(uint32_t) w & mask] = x; ++w; }
    /** Value written at absolute index idx (0 if before the start). */
    inline double at (int64_t idx) const { return idx < 0 ? 0.0 : buf[(uint32_t) idx & mask]; }
    /** JS modDelayRead: read (i - delay) where i is the index of the sample just pushed. */
    inline double readDelayed (double delaySamples) const
    {
        const int64_t i = w - 1;
        const double pos = (double) i - delaySamples;
        if (pos < 0) return 0.0;
        const int64_t i0 = (int64_t) std::floor (pos);
        const double fr = pos - (double) i0;
        return at (i0) * (1 - fr) + (i0 + 1 <= i ? at (i0 + 1) : 0.0) * fr;
    }
};
} // namespace vm
