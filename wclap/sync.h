/*
    What the engine (module.wasm) and the editor (ui.wasm) tell each other beside parameters and states. Both hold a complete
    KmeterAudioProcessor, but the editor's never plays.

        levels  module -> UI   Levels for the meters, when they have changed
        reset   UI -> module   No payload: the button "Reset", or an editor that opens, sets the meters back
*/

#pragma once

#include "plugin_processor.h"

#include <wclap_juce/protocol.h>

namespace kmeter_sync
{
constexpr uint8_t kLevels = juce::webclap::protocol::firstPluginType;
constexpr uint8_t kReset  = juce::webclap::protocol::firstPluginType + 1;

struct Levels
{
#ifdef KMETER_SURROUND
    static constexpr int numChannels = 6;
#else
    static constexpr int numChannels = 2;
#endif

    MeterBallistics::Readings channels[numChannels];
    float stereo, phase;
    bool operator== (const Levels&) const = default;
};
} // namespace kmeter_sync
