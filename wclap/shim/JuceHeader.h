// In place of the header that the Projucer writes.
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#if ! KMETER_HEADLESS
 #include <juce_audio_utils/juce_audio_utils.h>
#endif

#define forEachXmlChildElementWithTagName(parentXmlElement, childElementVariableName, requiredTagName) \
    for (childElementVariableName = (parentXmlElement).getChildByName (requiredTagName); childElementVariableName != nullptr; \
         childElementVariableName = childElementVariableName->getNextElementWithTagName (requiredTagName))

namespace ProjectInfo
{
const char* const projectName = "K-Meter";
const char* const companyName = "Martin Zuther";
const char* const versionString = JucePlugin_VersionString;
}

using namespace juce;
