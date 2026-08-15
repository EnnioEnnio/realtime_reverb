#include <Audio.h>
#include <Wire.h>
#include "filter_convolutionUP.h" // Uniformly Partitioned Library https://github.com/bmillier/FFT-Convolution-Filter-Uniformly-partitioned

// GUItool: begin automatically generated code
AudioInputUSB           playWav1;       // Simulated Input (Source A)
AudioInputI2S            i2s_in;         // Microphone Input (Source B)
AudioMixer4              mixer1;         // Input Selector
AudioFilterConvolutionUP convolution1;   // Partitioned Convolution Engine
AudioMixer4              mixerFinalL;    // Dry/Wet Mixer Left
AudioMixer4              mixerFinalR;    // Dry/Wet Mixer Right
AudioOutputI2S           i2s_out;        // Headphone Output

// Connections
// 1. Inputs to Mixer
AudioConnection          patchCord1(playWav1, 0, mixer1, 0); // SD Left -> Mixer Ch0 (DISABLED - using mic)
AudioConnection          patchCord2(playWav1, 1, mixer1, 1); // SD Right -> Mixer Ch1 (DISABLED - using mic)
// AudioConnection          patchCord2mic(i2s_in, 0, mixer1, 1); // Mic Left -> Mixer Ch1

// 2. Wet Path (Through Convolution)
AudioConnection          patchCord3(mixer1, 0, convolution1, 0); // Mixer Output -> Convolution Left Input
AudioConnection          patchCord3b(mixer1, 0, convolution1, 1); // Mixer Output -> Convolution Right Input

// 3. Dry/Wet Mixing
// Channel 0 = Wet (Reverb), Channel 1 = Dry (Direct)
AudioConnection          patchCordWetL(convolution1, 0, mixerFinalL, 0);
AudioConnection          patchCordDryL(mixer1, 0, mixerFinalL, 1);
AudioConnection          patchCordWetR(convolution1, 1, mixerFinalR, 0);
AudioConnection          patchCordDryR(mixer1, 0, mixerFinalR, 1);

// 4. Output
AudioConnection          patchCordOutL(mixerFinalL, 0, i2s_out, 0);
AudioConnection          patchCordOutR(mixerFinalR, 0, i2s_out, 1); 

AudioControlSGTL5000     sgtl5000_1;
// GUItool: end automatically generated code
