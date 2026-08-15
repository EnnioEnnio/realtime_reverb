#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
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

// MEMORY ALLOCATION FOR PARTITIONED CONVOLUTION
// Partitions = 180 (Max safety limit for RAM1/RAM2)
// 180 * 128 samples = 23040 samples = ~0.52 seconds @ 44.1kHz.
// This uses nearly all available RAM.
#define MAX_PARTITIONS 180
DMAMEM float32_t fftout[MAX_PARTITIONS][512]; 
DMAMEM float32_t maskgen[512]; // Scratchpad for mask generation

void loadImpulseFromSD(const char* filename) {
  File file = SD.open(filename);
  if (!file) {
    Serial.print("Error: Could not open file ");
    Serial.println(filename);
    return;
  }

  // Skip WAV Header (44 bytes standard)
  file.seek(44);

  // Calculate matching samples
  // We can load up to MAX_PARTITIONS * 128 samples
  int max_samples = MAX_PARTITIONS * 128;
  
  // Allocate a temporary buffer for reading INT16 chunks
  // We read 1 partition (128 samples) at a time to save stack memory
  int16_t read_buf[128];
  // We need valid contiguous floats for the impulse() call.
  // 23,040 floats = 92KB. 
  
  float32_t *impulse_floats = (float32_t *)malloc(max_samples * sizeof(float32_t));
  if (!impulse_floats) {
      Serial.println("Memory allocation failed for IR loading!");
      file.close();
      return;
  }

  int total_samples_loaded = 0;
  
  // Read loop
  for (int i=0; i < max_samples; i += 128) {
     int bytes_read = file.read(read_buf, 128 * sizeof(int16_t));
     int samples_read = bytes_read / 2;
     
     // Convert to float
     arm_q15_to_float(read_buf, &impulse_floats[i], samples_read); // Standard CMSIS DSP
     
     total_samples_loaded += samples_read;
     if (samples_read < 128) break; // End of file
  }
  
  Serial.print("Loaded "); Serial.print(total_samples_loaded); Serial.println(" samples.");
  file.close();

  // Load into Engine
  // maskgen is our scratchpad buffer required by the library
  convolution1.impulse(impulse_floats, maskgen, total_samples_loaded);
  
  free(impulse_floats);
  Serial.println("IR processed and loaded into convolution engine.");
}

void setup() {
  Serial.begin(9600);
  AudioMemory(150); // High memory for partitions TODO: lower value

  sgtl5000_1.enable();
  sgtl5000_1.volume(0.8); // Master Volume (0.0 - 1.0) - Output level (input is controlled)

  // Configure Microphone Input
  sgtl5000_1.inputSelect(AUDIO_INPUT_MIC); // Microphone connected to MIC pin
  sgtl5000_1.micGain(10);                  // Gain in dB (MINIMUM: 20) - Mic may be hot
  sgtl5000_1.autoVolumeDisable();          // Disable AGC (auto gain control)

  // Initialize SD Card
  if (!(SD.begin(BUILTIN_SDCARD))) {
    Serial.println("Unable to access SD card");
    return;
  }
  Serial.println("SD card initialized.");

  // Init Convolution Engine
  // begin(status, gain, fftout_ptr, num_partitions)
  // convolution1.begin(1, 0.05, (float32_t *)fftout, MAX_PARTITIONS);
  convolution1.begin(1, 0.2, (float32_t *)fftout, MAX_PARTITIONS);
  Serial.println("Uniformly Partitioned Convolution Initialized.");

  // Mixer Configuration (Input Select)
  // Channel 0 = SD Playback, Channel 1 = Microphone
  mixer1.gain(0, 0.0);  // SD Playback (MUTED)
  mixer1.gain(1, 0.05); // Microphone Input (ACTIVE) - Very low to prevent clipping
  mixer1.gain(2, 0.0);
  mixer1.gain(3, 0.0);

  // Final Mixer Configuration (Dry/Wet)
  // Ch0 = Wet (Reverb), Ch1 = Dry (Direct)
  mixerFinalL.gain(0, 0.3);
  mixerFinalL.gain(1, 0.7);
  mixerFinalR.gain(0, 0.3);
  mixerFinalR.gain(1, 0.7);

  // Load IR from SD
  Serial.println("Loading IR.WAV...");
  loadImpulseFromSD("IR.WAV");
}

unsigned long last_ram_print = 0;

void loop() {
  // Loop the test file (Commented out - using live mic input)
  // if (playWav1.isPlaying() == false) {
  //   playWav1.play("SDTEST1.WAV");
  //   delay(10);
  // }

  // RAM Usage Monitor (Every 2 seconds)
  if (millis() - last_ram_print > 2000) {
    last_ram_print = millis();
    Serial.print("Audio Memory: ");
    Serial.print(AudioMemoryUsage());
    Serial.print("/");
    Serial.print(AudioMemoryUsageMax());
    Serial.println(" blocks");
  }
}
