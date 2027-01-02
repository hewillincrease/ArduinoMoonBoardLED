#pragma once

#include <HardwareBLESerial.h>
#include <FastLED.h>

namespace TextBanner {

void begin(CRGB* pixelBuffer, const int* ledMapping, uint16_t ledCount, uint8_t boardRows,
           const CRGB& green, const CRGB& cyan, const CRGB& red, const CRGB& yellow);
void waitForConnection(const String& message, HardwareBLESerial& bleSerial);

}
