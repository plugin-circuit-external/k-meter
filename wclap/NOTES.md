# K-Meter

A WCLAP port of [K-Meter](https://github.com/mzuther/K-Meter) by Martin Zuther (GPL-3.0-or-later, version 2.8.2, the latest release). It is
not an official build.

Two bundles, as the author ships a stereo and a 5.1 surround plugin: `k-meter` and `k-meter-surround`. The sound passes through 1024 samples
late, which the host is told, so that it fits the meters.

Build: `scripts/build-port.sh ../k-meter k-meter` (or `k-meter-surround`) in `circuit-forge`. The original has a Projucer file and premake,
`wclap/CMakeLists.txt` stands for them here. No submodules are needed, and nothing of the folder `libraries`.

## What works

`check-port.sh` passes. Tried by script in the kit's test page, in Chromium, WebKit and Firefox: every button, the meters, holding and
resetting them, the windows for skins and about, both skins, saving and loading a session with the editor open, reopening, everything also
while the host has paused the audio.

The numbers were compared with those of the unchanged original with its FFTW 3.3.5 (built with JUCE 6.0.8, the oldest with CMake; the
original has 5.4.7), after each 1024 samples in 350 runs of each variant: noise, a sweep, bursts over full scale, a sine between the samples
and low noise, 44.1 to 192 kHz, blocks from 1 to 2048 samples, both averaging algorithms and every setting that matters, also changed while it
plays. The dither's random numbers were switched off in both. Sound, peaks, overflows, phase and stereo balance are the same; averages differ
by up to 0.0004 dB, true peaks by up to 0.00001 dB, or 0.3 dB in silence at -110 dB. With the random numbers very quiet averages, below about
-40 dB, vary by up to 4.4 dB, because both draw them in another order.

## What was changed

- JUCE's Fourier transform does the work of FFTW, see `wclap/shim/fftw/api/fftw3.h`. "About" still names FFTW, as it does in the original.
- The filter that finds the true peaks works on its eight phases one by one, with short transforms. The result is the same, and it takes less
  than half the time: the original does this work for 1024 samples of all channels in one go, too much for one short block with six channels.
- The filters for the average and the true peak work in small steps, spread over the blocks until the next 1024 samples are there. The original
  filters all channels in the one block that completes 1024 samples; with six channels and blocks of 128 that took longer than the block
  lasts. The readings are the same, but come later: by 1024 samples less one block, 19 ms at 48 kHz with blocks of 128. With blocks of 1024 or
  more they come at once. The sound isn't later than before.
- The parameters are objects of their own, as JUCE 8 asks for. Their order, names, values and the state are the original's. The ten that the
  original shows to its host are here too.
- The original allocated memory on the audio thread, for messages to its editor, for each piece of 1024 samples and when the algorithm
  changed. It doesn't now, and the editor asks for changes and levels 30 times a second. A new algorithm is taken over by the audio thread.
- "Hold", "Dim" and "Mute" work when the host changes them, too, and without an open editor. In the original only its buttons applied them.
- Input that is no number or infinite counts as 0, and other input is limited to +40 dBFS. In the original one such sample stayed in the filters.
- The list of skins is read without a thread, and the window "About" is made to fit into the page.

## What doesn't work

- "Validate" is grey. It played a sound file from the disk through the meters and wrote their readings into a log, to test the plugin itself.
- The skins lie in the page. Skins of your own can't be added, and "Default" in their window (the skin of new
  instances) is forgotten with the page. A session keeps its skin.

## As in the original

- Below 44.1 kHz and above 192 kHz it stays silent on purpose.
- The random part of the dithering at the end never reaches the sound, only its noise shaping does.
- The counter of overflows has room for five digits.

Not tested: the page in a native host, a host that plays more than two channels, long sessions, touch.
