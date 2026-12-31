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

#ifndef FRUT_DSP_RATE_CONVERTER_H
#define FRUT_DSP_RATE_CONVERTER_H

namespace frut
{
namespace dsp
{

class RateConverter :
    public frut::dsp::FIRFilterBox
{
public:
    RateConverter(
        const int numberOfChannels,
        const int originalFftBufferSize,
        const int upsamplingFactor);

    virtual ~RateConverter();
    virtual void reset();

protected:
    void calculateFilterKernel();
    void transformChannel(const int channel);
    void convolvePhase(const int channel, const int phase);

    int upsamplingFactor_;
    int originalFftBufferSize_;

    AudioBuffer<float> sampleBufferOriginal_;

    int phaseFftSize_;
    int phaseHalfFftSizePlusOne_;

    float *phaseSamples_TD_;
    fftwf_complex *phaseSamples_FD_;
    fftwf_complex *originalSamples_FD_;
    fftwf_complex *phaseKernels_FD_;

    fftwf_plan phasePlan_DFT_;
    fftwf_plan phasePlan_IDFT_;

private:
    JUCE_LEAK_DETECTOR(RateConverter);
};

}
}

#endif  // FRUT_DSP_RATE_CONVERTER_H

#endif  // FRUT_DSP_USE_FFTW
