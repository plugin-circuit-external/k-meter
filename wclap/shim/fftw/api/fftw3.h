/*
    The part of FFTW that K-Meter uses, on JUCE's transform. FFTW would be a library of its own in the module, and plans that it chooses
    by measuring differ from one start to the next. As in FFTW neither direction is scaled.
*/

#pragma once

#include <juce_dsp/juce_dsp.h>

#include <complex>
#include <vector>

using fftwf_complex = float[2];

struct fftwf_plan_s
{
    fftwf_plan_s (int size, float* t, fftwf_complex* f, bool toTime)
        : real (t), spectrum (f), inverse (toTime), half (size / 2), fft (juce::roundToInt (std::log2 (half))),
          a ((size_t) half), b ((size_t) half), turns ((size_t) half + 1)
    {
        for (int k = 0; k <= half; ++k)
            turns[(size_t) k] = std::complex<float> (std::polar (1.0, -juce::MathConstants<double>::twoPi * k / size));
    }

    // A real signal of 2 * half samples as a complex one of half the length
    void execute()
    {
        using C = std::complex<float>;

        if (! inverse)
        {
            for (int i = 0; i < half; ++i)
                a[(size_t) i] = { real[2 * i], real[2 * i + 1] };

            fft.perform (a.data(), b.data(), false);

            for (int k = 0; k <= half; ++k)
            {
                const C x = b[(size_t) (k % half)], y = std::conj (b[(size_t) ((half - k) % half)]);
                const C even = 0.5f * (x + y), odd = multiply (multiply ({ 0.0f, -0.5f }, x - y), turns[(size_t) k]);
                spectrum[k][0] = even.real() + odd.real();
                spectrum[k][1] = even.imag() + odd.imag();
            }
        }
        else
        {
            for (int k = 0; k < half; ++k)
            {
                const C x { spectrum[k][0], spectrum[k][1] }, y { spectrum[half - k][0], -spectrum[half - k][1] };
                const C z = x + y + multiply (multiply ({ 0.0f, 1.0f }, x - y), std::conj (turns[(size_t) k]));
                a[(size_t) k] = std::conj (z); // backwards is forwards between two conjugations
            }

            fft.perform (a.data(), b.data(), false);

            for (int i = 0; i < half; ++i)
            {
                real[2 * i] = b[(size_t) i].real();
                real[2 * i + 1] = -b[(size_t) i].imag();
            }
        }
    }

private:
    static std::complex<float> multiply (std::complex<float> x, std::complex<float> y) noexcept
    {
        return { x.real() * y.real() - x.imag() * y.imag(), x.real() * y.imag() + x.imag() * y.real() };
    }

    float* real;
    fftwf_complex* spectrum;
    bool inverse;
    int half;
    juce::dsp::FFT fft;
    std::vector<std::complex<float>> a, b, turns;
};

using fftwf_plan = fftwf_plan_s*;

constexpr unsigned FFTW_MEASURE = 0;

inline float* fftwf_alloc_real (size_t n) { return new float[n] {}; }
inline fftwf_complex* fftwf_alloc_complex (size_t n) { return reinterpret_cast<fftwf_complex*> (new float[2 * n] {}); }
inline void fftwf_free (void* p) { delete[] static_cast<float*> (p); }

inline fftwf_plan fftwf_plan_dft_r2c_1d (int n, float* in, fftwf_complex* out, unsigned) { return new fftwf_plan_s (n, in, out, false); }
inline fftwf_plan fftwf_plan_dft_c2r_1d (int n, fftwf_complex* in, float* out, unsigned) { return new fftwf_plan_s (n, out, in, true); }
inline void fftwf_execute (const fftwf_plan plan) { plan->execute(); }
inline void fftwf_destroy_plan (fftwf_plan plan) { delete plan; }
