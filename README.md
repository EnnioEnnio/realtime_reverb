# VVES Audio (RARE)

Realtime Audio Reverb Effects - a standalone convolution reverb unit for live vocal processing.

## Platform

- **Hardware:** Teensy 4.1 + Audio Shield (Rev D)
- **Target Latency:** <10ms
- **Main Sketch:** [convolution_reverb/convolution_reverb.ino](convolution_reverb/convolution_reverb.ino)

## Current Status

Live microphone integration with dynamic impulse response loading from SD card. The system applies real-time convolution reverb using partitioned FFT processing.

## Documentation

- [PROJECT.md](PROJECT.md) - Project overview, technical specifications, and architecture
- [project_state.md](project_state.md) - Current implementation details, signal flow, and recent updates

## SD Card Requirements

Place the following files in the SD card root directory:

- `IR.WAV` - Impulse response (currently max 0.52s used due to RAM constraints - can be extended with external RAM)
- `SDTEST.WAV` - Test audio file (optional, for fallback mode)