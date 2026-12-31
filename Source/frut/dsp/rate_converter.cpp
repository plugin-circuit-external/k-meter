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

RateConverter::RateConverter(
    const int numberOfChannels,
    const int originalFftBufferSize,
    const int upsamplingFactor) :

    // FIXME: improve efficiency of rate conversion
    frut::dsp::FIRFilterBox(
        numberOfChannels, upsamplingFactor * originalFftBufferSize),
    upsamplingFactor_(upsamplingFactor),
    originalFftBufferSize_(originalFftBufferSize),
    sampleBufferOriginal_(numberOfChannels_, originalFftBufferSize_),
    phaseFftSize_(originalFftBufferSize_ * 2),
    phaseHalfFftSizePlusOne_(originalFftBufferSize_ + 1)

{
    phaseSamples_TD_ = fftwf_alloc_real(phaseFftSize_);
    phaseSamples_FD_ = fftwf_alloc_complex(phaseHalfFftSizePlusOne_);
    originalSamples_FD_ = fftwf_alloc_complex(phaseHalfFftSizePlusOne_);
    phaseKernels_FD_ = fftwf_alloc_complex(
                           phaseHalfFftSizePlusOne_ * upsamplingFactor_);

    phasePlan_DFT_ = fftwf_plan_dft_r2c_1d(
                         phaseFftSize_, phaseSamples_TD_, originalSamples_FD_,
                         FFTW_MEASURE);
    phasePlan_IDFT_ = fftwf_plan_dft_c2r_1d(
                          phaseFftSize_, phaseSamples_FD_, phaseSamples_TD_,
                          FFTW_MEASURE);

    calculateFilterKernel();
}


RateConverter::~RateConverter()
{
    fftwf_destroy_plan(phasePlan_DFT_);
    fftwf_destroy_plan(phasePlan_IDFT_);

    fftwf_free(phaseSamples_TD_);
    fftwf_free(phaseSamples_FD_);
    fftwf_free(originalSamples_FD_);
    fftwf_free(phaseKernels_FD_);
}


void RateConverter::reset()
{
    FIRFilterBox::reset();
    sampleBufferOriginal_.clear();
}


void RateConverter::calculateFilterKernel()
{
    sampleBufferOriginal_.clear();
    fftSampleBuffer_.clear();
    fftOverlapAddSamples_.clear();

    // FIXME: the filter's cutoff frequency might be a little too high
    //
    // interpolation filter; removes all frequencies above *original*
    // Nyquist frequency from resampled audio; the approximated filter
    // transition is 22 Hz for a final buffer size of 8192 samples
    // (8 * 1024) and an initial sampling rate of 44100 Hz
    double relativeCutoffFrequency = 0.5 / upsamplingFactor_;

    calculateKernelWindowedSincLPF(relativeCutoffFrequency);

    // Only every "upsamplingFactor_" sample of the upsampled audio
    // data differs from zero, so every phase of the output depends on
    // its own part of the kernel only.  Filtering the phases one by
    // one needs much shorter transforms and gives the same result.
    for (int phase = 0; phase < upsamplingFactor_; ++phase)
    {
        for (int sample = 0; sample < phaseFftSize_; ++sample)
        {
            phaseSamples_TD_[sample] =
                filterKernel_TD_[sample * upsamplingFactor_ + phase];
        }

        fftwf_execute(phasePlan_DFT_);

        memcpy(phaseKernels_FD_ + phase * phaseHalfFftSizePlusOne_,
               originalSamples_FD_,
               phaseHalfFftSizePlusOne_ * sizeof(fftwf_complex));
    }
}


void RateConverter::upsample()
{
    for (int channel = 0; channel < numberOfChannels_; ++channel)
    {
        convolveChannel(channel);
    }
}


void RateConverter::convolveChannel(
    const int channel)
{
    // copy audio data and pad it with zeros
    memcpy(phaseSamples_TD_,
           sampleBufferOriginal_.getReadPointer(channel),
           originalFftBufferSize_ * sizeof(float));

    for (int sample = originalFftBufferSize_; sample < phaseFftSize_; ++sample)
    {
        phaseSamples_TD_[sample] = 0.0f;
    }

    // calculate DFT of audio data
    fftwf_execute(phasePlan_DFT_);

    float *output = fftSampleBuffer_.getWritePointer(channel);
    float *overlap = fftOverlapAddSamples_.getWritePointer(channel);

    // compensates the unscaled DFT and the energy lost by upsampling
    const float gain = float(upsamplingFactor_) / float(phaseFftSize_);

    for (int phase = 0; phase < upsamplingFactor_; ++phase)
    {
        const fftwf_complex *kernel =
            phaseKernels_FD_ + phase * phaseHalfFftSizePlusOne_;

        // convolve audio data with this phase of the filter kernel
        for (int i = 0; i < phaseHalfFftSizePlusOne_; ++i)
        {
            phaseSamples_FD_[i][0] =
                originalSamples_FD_[i][0] * kernel[i][0] -
                originalSamples_FD_[i][1] * kernel[i][1];
            phaseSamples_FD_[i][1] =
                originalSamples_FD_[i][1] * kernel[i][0] +
                originalSamples_FD_[i][0] * kernel[i][1];
        }

        // synthesise audio data (destroys "phaseSamples_FD_")
        fftwf_execute(phasePlan_IDFT_);

        // add old overlapping samples and store the new ones
        for (int sample = 0; sample < originalFftBufferSize_; ++sample)
        {
            const int n = sample * upsamplingFactor_ + phase;

            output[n] = phaseSamples_TD_[sample] * gain + overlap[n];
            overlap[n] = phaseSamples_TD_[sample + originalFftBufferSize_] *
                         gain;
        }
    }
}

}
}

#endif  // FRUT_DSP_USE_FFTW
