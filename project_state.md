# Project State: VVES Audio (RARE)
**Date:** 2026-01-28
**Platform:** Teensy 4.1 + Audio Shield (Rev D)
**Status:** Live Microphone Integration (Testing Phase)

## 🎯 Goal
Build a standalone **Convolution Reverb** unit suitable for live vocals (<10ms latency).
Key feature is the ability to load Impulse Responses (IRs) from an SD card.

## 🛠 Current Implementation
The current working sketch is **[convolution_reverb/convolution_reverb.ino](file:///Users/enniostr/Desktop/Coding/VVES/vves-audio/convolution_reverb/convolution_reverb.ino)**.

### DSP Engine
*   **Library:** [AudioFilterConvolutionUP](file:///Users/enniostr/Desktop/Coding/VVES/vves-audio/convolution_reverb/filter_convolutionUP.h#26-76) (Uniformly Partitioned).
    *   *Note:* Uses a local copy (vendored) in the sketch folder.
*   **Performance:** ~0.4s max reverb tail (180 partitions @ 128 samples = 23,040 samples).
    *   *Constraint:* Limited by internal RAM (DTCM/DMAMEM). Requires PSRAM upgrade for longer tails.
*   **Latency:** Fixed 6.8ms (Partitioning overhead).

### Signal Flow with Gain Stages
```mermaid
graph LR
    Mic[Microphone] -->|micGain=10dB| Codec[SGTL5000 ADC]
    Codec -->|I2S| Teensy
    Teensy -->|mixer1.gain=0.05| Split[Signal Split]

    subgraph "Parallel Processing"
    Split -->|Dry 0.7| MixerFinal[Final Mixer]
    Split -->|Wet Path| Conv[Convolution 180p]
    Conv -->|Stereo 0.3| MixerFinal
    end

    MixerFinal -->|volume=0.8| Headphones
```

**Gain Structure:**
- **[1] Hardware Preamp:** `micGain(10)` dB - Codec input stage
- **[2] Digital Input:** `mixer1.gain(1, 0.05)` - Software mixer
- **[3] Dry/Wet Blend:** 70% dry / 30% wet - Reverb mix
- **[4] Master Output:** `volume(0.8)` - Hardware DAC

### Features Implemented
*   ✅ **Live Microphone Input:** Real-time audio processing via MIC input (mixer1 channel 1).
    *   *Hardware:* Microphone connected to MIC pin with 3.3V power
    *   *Gain Chain:* 10dB preamp → 0.05 digital gain → 0.8 output volume
    *   *AGC:* Disabled (`autoVolumeDisable()`) for transparent processing
*   ✅ **Dynamic IR Loading:** Loads `IR.WAV` from SD card at startup.
    *   *Process:* Skips WAV header → Reads Int16 → Converts to Float32 → Feeds Engine.
    *   *Capacity:* 23,040 samples (~0.52s @ 44.1kHz)
*   ✅ **Dry/Wet Mix:** 70% dry / 30% wet via `mixerFinalL/R`.
*   ✅ **RAM Monitoring:** Prints usage to Serial every 2s (typically 4/7 blocks).
*   🔧 **Fallback Mode:** SD playback connections disabled (can be re-enabled for testing).

## 🎚️ Gain Staging Reference

The audio signal passes through 4 gain stages. Adjust these to control clipping vs. volume:

| Stage | Parameter | Current Value | Range | Purpose |
|-------|-----------|---------------|-------|---------|
| **[1] Hardware Preamp** | `micGain(X)` | 10 dB | 0-63 dB | Amplify mic to line level |
| **[2] Digital Input** | `mixer1.gain(1, X)` | 0.05 | 0.0-1.0+ | Blend input sources |
| **[3] Dry/Wet Mix** | `mixerFinal.gain(0/1, X)` | 0.3 / 0.7 | 0.0-1.0+ | Reverb blend |
| **[4] Master Output** | `volume(X)` | 0.8 | 0.0-1.0 | Headphone volume |

**Optimization Strategy:**
- **Control clipping at the INPUT** → Keep stages [1] and [2] LOW
- **Control volume at the OUTPUT** → Increase stage [4]
- **Avoid AGC** → Disabled for transparent processing

## ⚠️ Known Limitations
1.  **Reverb Length:** Hardware limited to ~23,040 samples (~0.52s @ 44.1kHz). IRs larger than this are truncated.
2.  **Signal Path:** Mono microphone input → Stereo convolution reverb output.
3.  **Microphone Quality:** Current mic exhibits noise and compressed dynamic range.
4.  **Hot Input Signal:** Mic produces very high output level requiring aggressive input attenuation.

## 📋 Next Steps (Backlog)
1.  ✅ **Mic Activation:** Complete - live input functional with gain staging optimized.
2.  🔄 **Microphone Upgrade:** Test with different mic modules (lower output, better SNR).
3.  **Hardware Controls:** Add potentiometers for Dry/Wet Mix and Volume control.
4.  **Memory Upgrade:** Solder PSRAM chip to Teensy 4.1 to enable >10s reverb tails.
5.  **UI/Display:** Add OLED display for IR file selection from SD card.
6.  **Enclosure:** Design and build housing for live performance use.
7.  **Latency Measurement:** Verify actual end-to-end latency with oscilloscope.

## 🔄 Recent Updates (2026-01-28)

**Microphone Hardware Integration:**
1. **Physical Connection:** Microphone wired to Audio Shield (GND→GND, VCC→3.3V, OUT→MIC)
2. **Audio Routing:** Added connection `i2s_in → mixer1` ([line 21](convolution_reverb/convolution_reverb.ino#L21))
3. **Codec Configuration:** `AUDIO_INPUT_MIC` with gain staging ([lines 109-111](convolution_reverb/convolution_reverb.ino#L109-L111))
4. **SD Playback:** Disabled connections to prevent mixer conflicts ([lines 19-20](convolution_reverb/convolution_reverb.ino#L19-L20))
5. **Loop Playback:** Commented out `SDTEST.WAV` loop ([lines 143-146](convolution_reverb/convolution_reverb.ino#L143-L146))

**Gain Staging Optimization:**
- **Issue Encountered:** Initial configuration caused severe clipping and distortion
- **Root Cause:** Multiple audio sources connected to same mixer input + hot mic signal
- **Solution:** Aggressive gain reduction at input stages, increased output volume
- **Final Configuration:**
  - `sgtl5000_1.micGain(10)` - 10dB hardware preamp ([line 110](convolution_reverb/convolution_reverb.ino#L110))
  - `mixer1.gain(1, 0.05)` - 5% digital input gain ([line 128](convolution_reverb/convolution_reverb.ino#L128))
  - `sgtl5000_1.volume(0.8)` - 80% output volume ([line 106](convolution_reverb/convolution_reverb.ino#L106))
  - `autoVolumeDisable()` - AGC disabled for transparency ([line 111](convolution_reverb/convolution_reverb.ino#L111))

**System Status:**
- ✅ Audio processing active (4/7 memory blocks in use)
- ✅ Convolution reverb functional with 180 partitions
- ⚠️ Some noise present (likely microphone quality limitation)
- ⚠️ Compressed sound character (investigating mic type)

## 🔧 Troubleshooting Notes

**Issue: Audio Memory shows 0/0 blocks**
- **Cause:** Multiple audio sources connected to same mixer input (conflict)
- **Solution:** Disable unused AudioConnection objects (SD playback in this case)
- **Indicator:** When working, memory usage shows ~4/7 blocks

**Issue: Severe clipping and distortion**
- **Cause:** Hot mic signal + multiple gain stages at high levels
- **Solution:** Reduce input gain stages ([1] and [2]), increase output stage ([4])
- **Key Learning:** Control clipping at INPUT, control volume at OUTPUT

**Issue: Input type mismatch**
- **Symptom:** No sound despite proper connections
- **Cause:** `inputSelect(AUDIO_INPUT_LINEIN)` when mic connected to MIC pin
- **Solution:** Use `inputSelect(AUDIO_INPUT_MIC)` to match hardware connection

**Issue: Compressed/limited sound**
- **Cause:** Auto Gain Control (AGC) enabled by default on SGTL5000
- **Solution:** Add `sgtl5000_1.autoVolumeDisable()` for transparent processing

## 📂 Key Files
*   [convolution_reverb.ino](file:///Users/enniostr/Desktop/Coding/VVES/vves-audio/convolution_reverb/convolution_reverb.ino): Main sketch with audio graph and DSP setup.
*   `filter_convolutionUP.cpp/h`: Uniformly Partitioned convolution engine (vendored).
*   [CLAUDE.md](file:///Users/enniostr/Desktop/Coding/VVES/vves-audio/CLAUDE.md): AI assistant notes and Arduino IDE development constraints.
*   [ACTIONPLAN.md](file:///Users/enniostr/Desktop/Coding/VVES/vves-audio/ACTIONPLAN.md): Microphone activation implementation guide.
*   [workflow_ir_import.md](file:///Users/enniostr/.gemini/antigravity/brain/fddebac1-5664-45fd-8504-67afedaeb24e/workflow_ir_import.md): Guide for creating IRs in DAW.

---
**Last Updated:** 2026-01-28 (Microphone integration complete)
**Next Milestone:** Hardware controls (potentiometers) for live adjustment
