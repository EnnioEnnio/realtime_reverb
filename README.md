# Bring your own reverb wherever you go
Like your virtual background for video conferences – but for your voice!

# Project Overview
**RARE (Realtime Audio Reverb Effects)** is a standalone embedded audio processing unit that applies professional-quality reverb effects to live audio with unnoticable latency (<10ms).

See [Elevator](Elevator.pdf) and [Kickoff](https://docs.google.com/presentation/d/1B8zCr-X-2obVW301OUJAAcltonl48H1Wa8QvYcz-D4E) presentations.

## Use Cases
- **Singers & Musicians:** Prepare custom reverb effects and plug them in within seconds at any recording session
- **Content Creators:** Add studio-quality voice effects for podcasts and video conferences
- **Audio Engineers:** Portable, reliable reverb unit without expensive studio equipment

## System Specification & Requirements
| Metric   | Target | Justification |
|----------|--------|---------------|
| Latency  | <10 ms | Human perception threshold for voice feedback considered [imperceptible](https://focusrite.com/articles/system-science-part-2-drivers-latency/) |
| [Total Harmonic Distortion](https://en.wikipedia.org/wiki/Total_harmonic_distortion) | THD+N < 5 % | Recommended by [audio professionals](https://www.audiophileon.com/news/what-is-total-harmonic-distortion-thd) (including noise), but only [moderately correlated](https://www.rtings.com/headphones/tests/sound-quality/harmonic-distortion) with perceived audio fidelity |
| Sampling rate       | 44.1 kHz | [Audio CD](https://en.wikipedia.org/wiki/Compact_Disc_Digital_Audio) |
| Sampling resolution | 16 bit   | [Audio CD](https://en.wikipedia.org/wiki/Compact_Disc_Digital_Audio) |
| Codec | [SGTL5000](https://www.nxp.com/products/audio/audio-converters/ultra-low-power-audio-codec:SGTL5000) | low power & hardware-accelerated |
| Flash | 8 MB | For storing large impulse response arrays |
| RAM   | 1 MB | For complex effects and loading arrays |

## What is Convolution Reverb?
**Convolution Reverb** recreates the acoustic characteristics of real spaces by mathematically [combining](https://en.wikipedia.org/wiki/Convolution#Applications) your voice with an **Impulse Response (IR)** – a recording of how a specific room reacts to a short burst of sound.

## Technical Process
We apply reverb as an input filter by convolving the signal with a recorded impulse response[3].
This relates to the field of Digital Signal Processing (DSP).
1. **Input Signal:** Live voice captured via microphone
2. **Convolution:** Input is mathematically convolved with the IR (sample-by-sample multiplication)
3. **Output:** Voice now carries the room's acoustic characteristics (delay, decay, frequency response)

## Computational Challenge
- **Direct Convolution:** O(N²) – [computationally prohibitive](https://en.wikipedia.org/wiki/Convolution#Fast_convolution_algorithms) for realtime processing
- **Our Solution:** **Partitioned Convolution** using FFT (Fast Fourier Transform)
  - Transform audio to frequency domain → Multiply → Transform back
  - Complexity: O(N log N) – achievable in real-time on Teensy 4.1
  - Standard Arduinos lack the processing power (16MHz) and RAM (2KB) for this task

## System Architecture

### Signal Flow
**ADC → DSP (Convolution) → DAC**

```
Microphone → Audio Adapter (ADC) → Teensy 4.1 (Convolution) → Audio Adapter (DAC) → Headphones/Speakers
```

### Hardware Platform
- **MCU:** Teensy 4.1 (ARM Cortex-M7, 600MHz, 8MB Flash, 1MB RAM)
- **Audio Codec:** SGTL5000 (via Teensy Audio Adapter Board)
- **Input:** Electret Microphone with MAX9814 Amplifier
- **Output:** Headphone jack (3.5mm)
- **Storage:** microSD card for impulse response files

**Budget:** ~150 €
**Total Cost:** 2 * 60 €

### Software Stack
- **Platform:** Arduino IDE with Teensyduino
- **DSP Libraries:** Teensy Audio Library + FFT-based Convolution Filter
- **Audio Format:** 16-bit, 44.1 kHz PCM via I2S protocol
- **Language:** Modern C++20

## Project Scope
| Milestone | Description |
|-----------|-------------|
| **MVP** | Audio playback without perceptible delay (< 10ms latency) |
| **Lagom** | Fixed reverb effect applied (hard-coded IR) |
|**Stretch** | User can switch between multiple IRs or load custom reverbs from SD card |

## Course Relevance: Verlässliche Verteilte Eingebettete Systeme

### Why This System Must Be *Reliable*
1. **Power is intermittent:** Instead of relying on a host to power our system, we bring our own rechargable battery.
2. **Studio Time is Expensive:** Debugging flaky hardware wastes costly recording time
3. **Professional Standards:** Audio hiccups in videoconferences are unprofessional

**Our Approach:**
- Robust, tested hardware (Teensy platform with proven audio codec)
- Minimal external dependencies
- Predictable, deterministic signal processing

### Why This System is *Embedded*
**Soft Real-Time Constraint:**  
Voice requires <10ms latency[1]. Beyond this threshold:
- Singers and speakers alter their performance unconsciously
- The natural feedback loop of hearing your own voice is disrupted
- While the human brain can compensate for small delays and jitter, delays >10ms are perceptible and disruptive
- Embedded MCU provides dedicated, deterministic audio processing
- Direct hardware access to ADC/DAC without OS overhead

**Critical for Reverb Quality:**  
- Reverb pre-delay is crucial for room size perception. 
- If processing latency is too high, the spatial illusion breaks down – even untrained ears will perceive the room as "wrong" or artificial. 
- Maintaining tight timing ensures the early reflections and reverb tail arrive at perceptually correct intervals.

### Why This System is *Not Distributed*
Radio communication is susceptible to interference; retries add unacceptable delay.

## Sources
1. [System Science - Part 2: Drivers & Latency](https://focusrite.com/articles/system-science-part-2-drivers-latency/), Sam Pryor
2. [DIY USB Microphones](https://www.youtube.com/watch?v=2MDWO5CrE0g), atomic14
3. [DSP: Time and space domains](https://en.wikipedia.org/wiki/Digital_signal_processing#Time_and_space_domains)
