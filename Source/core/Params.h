// Parameter helpers shared by the processor, the editor, the matcher and the tests.
#pragma once
#include "../generated/ParamTable.h"
#include "../generated/PresetTable.h"
#include <array>
#include <bitset>
#include <string>

namespace vm
{
using ParamSet = std::array<float, kNumParams>;
using LockSet = std::bitset<kNumParams>;

ParamSet defaultParams();
int paramIndex (const std::string& id);              // -1 if unknown
float sanitize (int index, double value);           // clamp / round / snap like params.js sanitize
std::string formatValue (int index, double value);  // same text as the prototype's fmt helpers
std::string choiceLabel (int index, int choice);

/** Full preset values (variant 0 natural, 1 medium, 2 aggressive). Params a preset does not set keep `current`. */
ParamSet presetValues (int presetIndex, int variant, const ParamSet& current, const LockSet& locks);
int presetIndexById (const std::string& id);
} // namespace vm
