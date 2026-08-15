#include <MIDI.h>

#ifndef midi_handler_h_
#define midi_handler_h_



using VocoderControlChangeCallback = void (*)(byte);
using VocoderControlPitchCallback = void (*)(int);

VocoderControlChangeCallback controlsCallback[128];
VocoderControlPitchCallback pitchCallback;
VocoderControlChangeCallback functionPointer;

const float DIV127 = (1.0 / 127.0);

MIDI_CREATE_INSTANCE(HardwareSerial, Serial1, MIDI);

void addCallbackControlFunction(String name, int control, VocoderControlChangeCallback callback) {
  Serial.print("Adding callback for: ");
  Serial.print(name);
  Serial.print(" CC: ");
  Serial.println(control);
  controlsCallback[control] = callback;
}

void addCallbackPitch(VocoderControlPitchCallback callback) {
  Serial.println("Adding callback for pitch");
  pitchCallback = callback;
}

void vocoderControlChange(byte channel, byte control, byte value) {

#ifdef DEBUG_MIDI_CONTROL_CHANGE
  Serial.print("Control: ");
  Serial.print(control);
  Serial.print(" | Val: ");
  Serial.println(value);
#endif
  functionPointer = controlsCallback[control];
  if (functionPointer) {
    functionPointer(value);
  } else {
#ifdef DEBUG_MIDI_CONTROL_CHANGE
    Serial.print("No callback for CC: ");
    Serial.println(control);
#endif
  }
}

void vocoderPitchBend(byte channel, int bend) {
  int testP = bend;
  pitchCallback(testP);
#ifdef DEBUG_MIDI
  Serial.print("PitchBend: ");
  Serial.print(bend);
    Serial.print(" testP: ");
  Serial.println(testP);
#endif
}

void midiSetup() {
  Serial.println("Starting MIDI setup...");

#ifdef USE_USB_MIDI
  usbMIDI.begin();
  usbMIDI.setHandlePitchChange(vocoderPitchBend);
  usbMIDI.setHandleControlChange(vocoderControlChange);
#else
  MIDI.begin();
  MIDI.setHandlePitchBend(vocoderPitchBend);
  MIDI.setHandleControlChange(vocoderControlChange);
#endif

  Serial.println("MIDI setup ended.");
}




#endif