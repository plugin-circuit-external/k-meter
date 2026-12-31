/* ----------------------------------------------------------------------------

   FrutJUCE
   ========
   Common classes for use with the JUCE library

   Copyright (c) 2010-2020 Martin Zuther (http://www.mzuther.de/)

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.

   Thank you for using free software!

---------------------------------------------------------------------------- */

#if FRUT_DSP_USE_FFTW

namespace frut
{
namespace dsp
{

TruePeakMeter::TruePeakMeter(
    const int numberOfChannels,
    const int originalFftBufferSize,
    const int upsamplingFactor) :

    frut::dsp::RateConverter(numberOfChannels,
                             originalFftBufferSize,
                             upsamplingFactor)
{
    truePeakLevels_.insertMultiple(0, 0.0f, numberOfChannels);
}


TruePeakMeter::~TruePeakMeter()
{
}


void TruePeakMeter::reset()
{
    RateConverter::reset();

    truePeakLevels_.fill(0.0f);
}


float TruePeakMeter::getLevel(
    const int channel)
{
    jassert(isPositiveAndBelow(channel, numberOfChannels_));

    return truePeakLevels_[channel];
}


void TruePeakMeter::copyFrom(
    const AudioBuffer<float> &source,
    const int numberOfSamples)
{
    jassert(source.getNumChannels() ==
            numberOfChannels_);
    jassert(source.getNumSamples() >=
            numberOfSamples);
    jassert(originalFftBufferSize_ ==
            numberOfSamples);

    // copy data from external buffer
    for (int channel = 0; channel < numberOfChannels_; ++channel)
    {
        sampleBufferOriginal_.copyFrom(channel, 0,
                                       source,
                                       channel, 0,
                                       numberOfSamples);
    }
}


int TruePeakMeter::getStepsPerChannel() const
{
    return upsamplingFactor_ + 1;
}


// process the copied data in steps of similar length; the steps of a
// channel have to follow each other
void TruePeakMeter::processStep(
    const int channel,
    const int step)
{
    if (step == 0)
    {
        transformChannel(channel);
        return;
    }

    // upsample buffer (overwrites contents of sample buffer)
    convolvePhase(channel, step - 1);

    // evaluate true peak level
    if (step == upsamplingFactor_)
    {
        float truePeakLevel = fftSampleBuffer_.getMagnitude(
                                  channel, 0, fftBufferSize_);

        truePeakLevels_.set(channel, truePeakLevel);
    }
}

}
}

#endif  // FRUT_DSP_USE_FFTW
