#include "Params.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace vm
{
ParamSet defaultParams()
{
    ParamSet p {};
    for (int i = 0; i < kNumParams; ++i) p[(size_t) i] = kParams[i].def;
    return p;
}

int paramIndex (const std::string& id)
{
    for (int i = 0; i < kNumParams; ++i)
        if (id == kParams[i].id) return i;
    return -1;
}

float sanitize (int index, double v)
{
    const ParamDef& d = kParams[index];
    if (! std::isfinite (v)) return d.def;
    switch (d.type)
    {
        case PType::Bool: return v > 0.5 ? 1.0f : 0.0f;
        case PType::Choice: return (float) std::max (0L, std::min ((long) d.numChoices - 1, std::lround (v)));
        case PType::Mask:
        {
            const long m = std::lround (v) & 0xfff;
            return m == 0 ? d.def : (float) m;
        }
        case PType::Int: return (float) std::max ((double) d.min, std::min ((double) d.max, (double) std::lround (v)));
        case PType::Float: default: return (float) std::max ((double) d.min, std::min ((double) d.max, v));
    }
}

std::string choiceLabel (int index, int choice)
{
    const ParamDef& d = kParams[index];
    if (d.type != PType::Choice || d.numChoices == 0) return {};
    return d.choices[std::max (0, std::min (d.numChoices - 1, choice))];
}

static std::string fixed (double v, int digits)
{
    char b[64];
    std::snprintf (b, sizeof b, "%.*f", digits, v);
    return b;
}
static std::string roundStr (double v)
{
    // JS Math.round: halves round up (towards +inf)
    return std::to_string ((long long) std::floor (v + 0.5));
}

std::string formatValue (int index, double v)
{
    const ParamDef& d = kParams[index];
    const std::string f = d.fmt;
    if (d.type == PType::Choice)
    {
        const std::string c = choiceLabel (index, (int) std::lround (v));
        if (f == "bit") return c + " bit";
        return c;
    }
    if (f == "onoff" || d.type == PType::Bool) return v > 0.5 ? "On" : "Off";
    const std::string sign = v >= 0 ? "+" : "";
    if (f == "db") return sign + fixed (v, 1) + " dB";
    if (f == "dbPlain") return fixed (v, 1) + " dB";
    if (f == "db0") return fixed (v, 0) + " dB";
    if (f == "pct") return roundStr (v) + "%";
    if (f == "ms") return roundStr (v) + " ms";
    if (f == "hz") return v >= 1000 ? fixed (v / 1000, 1) + " kHz" : roundStr (v) + " Hz";
    if (f == "ratio") return fixed (v, 1) + ":1";
    if (f == "st") return sign + fixed (v, 1) + " st";
    if (f == "oct") return fixed (v, 1) + " oct";
    if (f == "rate") return fixed (v, 1) + " Hz";
    if (f == "cents") return roundStr (v) + " ct";
    if (f == "sec") return fixed (v, 1) + " s";
    if (f == "x") return roundStr (v) + "x";
    if (f == "q") return "Q " + fixed (v, 2);
    if (f == "bpm") return roundStr (v) + " BPM";
    if (d.type == PType::Mask) return std::to_string ((long) v);
    return fixed (v, 2);
}

int presetIndexById (const std::string& id)
{
    for (int i = 0; i < kNumPresets; ++i)
        if (id == kPresets[i].id) return i;
    return -1;
}

ParamSet presetValues (int pi, int variant, const ParamSet& current, const LockSet& locks)
{
    ParamSet out = current;
    const PresetDef& pr = kPresets[pi];
    const int v = std::max (0, std::min (2, variant));
    for (int i = 0; i < kNumParams; ++i)
    {
        if (locks.test ((size_t) i) || ! kParams[i].preset || kParams[i].songDependent) continue;
        out[(size_t) i] = pr.sets[i] ? pr.values[v][i] : kParams[i].def;
    }
    return out;
}
} // namespace vm
