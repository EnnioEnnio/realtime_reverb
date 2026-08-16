#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include "common_utility.h"
#include "audio_connections.h"
// #include "midi_handler.h"


DMAMEM float32_t fftout[MAX_PARTITIONS][512];
DMAMEM float32_t maskgen[512];  // Scratchpad for mask generation

#define knob A11

void loadImpulseFromSD(const char *filename) {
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
  for (int i = 0; i < max_samples; i += 128) {
    int bytes_read = file.read(read_buf, 128 * sizeof(int16_t));
    int samples_read = bytes_read / 2;

    // Convert to float
    arm_q15_to_float(read_buf, &impulse_floats[i], samples_read);  // Standard CMSIS DSP

    total_samples_loaded += samples_read;
    if (samples_read < 128) break;  // End of file
  }

  Serial.print("Loaded ");
  Serial.print(total_samples_loaded);
  Serial.println(" samples.");
  file.close();

  // Load into Engine
  // maskgen is our scratchpad buffer required by the library
  convolution1.impulse(impulse_floats, maskgen, total_samples_loaded);

  free(impulse_floats);
  Serial.println("IR processed and loaded into convolution engine.");
}

void callbackAudioGain(int value) {
  float32_t newValue = (value * (3.0 / 1024.0));
  Serial.print("Inside callbackAudioGain: ");
  Serial.print(value);
  Serial.print(" | newValue: ");
  Serial.println(newValue);
  // AudioNoInterrupts();
  convolution1.audioGain(newValue);
  // AudioInterrupts() ;
}

void setup() {
  Serial.begin(9600);
  AudioMemory(150);  // High memory for partitions TODO: lower value

  sgtl5000_1.enable();
  sgtl5000_1.volume(0.8);  // Master Volume (0.0 - 1.0) - Output level (input is controlled)

  // Configure Microphone Input
  sgtl5000_1.inputSelect(AUDIO_INPUT_MIC);  // Microphone connected to MIC pin
  sgtl5000_1.micGain(10);                   // Gain in dB (MINIMUM: 20) - Mic may be hot
  sgtl5000_1.autoVolumeDisable();           // Disable AGC (auto gain control)

  // Initialize SD Card
  if (!(SD.begin(BUILTIN_SDCARD))) {
    Serial.println("Unable to access SD card");
    return;
  }
  Serial.println("SD card initialized.");

  // Init Convolution Engine
  // begin(status, gain, fftout_ptr, num_partitions)
  // convolution1.begin(1, 0.05, (float32_t *)fftout, MAX_PARTITIONS);
  convolution1.begin(1, 0.1, (float32_t *)fftout, MAX_PARTITIONS);
  Serial.println("Uniformly Partitioned Convolution Initialized.");

  // Mixer Configuration (Input Select)
  // Channel 0 = SD Playback, Channel 1 = Microphone
  mixer1.gain(0, 0.0);   // SD Playback (MUTED)
  mixer1.gain(1, 0.05);  // Microphone Input (ACTIVE) - Very low to prevent clipping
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

  // midiSetup();

  // addCallbackControlFunction("TestCallbackAudioGain", 1, &callbackAudioGain);
}

unsigned long last_ram_print = 0;

void loop() {
int val = analogRead(knob);
// Serial.print("Knob Value:");
// Serial.println(val);
// delay(10);
callbackAudioGain(val);
// #ifdef USE_USB_MIDI
//   usbMIDI.read();
// #else
//   MIDI.read();
// #endif

  if (millis() - last_ram_print > 2000) {
    last_ram_print = millis();
    Serial.print("Audio Memory: ");
    Serial.print(AudioMemoryUsage());
    Serial.print("/");
    Serial.print(AudioMemoryUsageMax());
    Serial.println(" blocks");
  }
}
