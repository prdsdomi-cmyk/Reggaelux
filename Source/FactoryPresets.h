#pragma once
#include "Params.h"
#include <functional>

class ReggaeluxProcessor;

namespace rx
{
struct PresetBuilder
{
    ReggaeluxProcessor& p;
    int slot = 0;
    void set (const juce::String& id, float v);
    void mod (int src, const char* dst, float amt);
};

struct FactoryPreset
{
    const char* category;
    const char* name;
    std::function<void (PresetBuilder&)> fn;
};

const std::vector<FactoryPreset>& factoryPresets();
juce::StringArray factoryCategories();   // en orden de aparición
} // namespace rx
