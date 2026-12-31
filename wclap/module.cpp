/*
    K-Meter as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. KMETER_HEADLESS leaves out the editor, which is
    ui.wasm (editor.cpp). sync.h lists what the two tell each other.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace kmeter_sync;

struct Page final : wclap_juce::PageExtension
{
    void opened() override { sent.reset(); }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        const auto meters = static_cast<KmeterAudioProcessor&> (processor).getLevels();
        if (meters == nullptr)
            return;

        Levels levels;
        for (int channel = 0; channel < Levels::numChannels; ++channel)
            levels.channels[channel] = meters->getReadings (channel);
        levels.stereo = Levels::numChannels == 2 ? meters->getStereoMeterValue() : 0.0f;
        levels.phase = Levels::numChannels == 2 ? meters->getPhaseCorrelation() : 1.0f;

        if (sent == levels)
            return;

        sent = levels;
        send (kLevels, &levels, sizeof (levels));
    }

    void receive (juce::AudioProcessor& processor, uint8_t type, const void*, size_t) override
    {
        if (type == kReset)
            static_cast<KmeterAudioProcessor&> (processor).resetMeters();
    }

private:
    std::optional<Levels> sent;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
#ifdef KMETER_SURROUND
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_ANALYZER, CLAP_PLUGIN_FEATURE_SURROUND, nullptr };
#else
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_ANALYZER, CLAP_PLUGIN_FEATURE_STEREO, nullptr };
#endif

    static const PluginInfo info {
#ifdef KMETER_SURROUND
        "de.mzuther.k-meter-surround", // the original has no CLAP, its bundle identifier is de.mzuther.KMeter
#else
        "de.mzuther.k-meter", // the original has no CLAP, its bundle identifier is de.mzuther.KMeter
#endif
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/mzuther/K-Meter",
        JucePlugin_VersionString,
        JucePlugin_Desc,
        features,
        "/ui/index.html",
        174,
        649
    };

    return info;
}
