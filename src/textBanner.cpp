#include "textBanner.h"

#include <ArduinoIoTCloud.h>

namespace {

static const uint8_t boardColumnCount = 11;
static const uint8_t textScale = 1;
static const uint8_t characterGap = 2;
static const uint8_t characterAdvance = 5 * textScale + characterGap;
static const uint8_t scrollStepDelayMs = 50;
static const uint32_t connectionPauseMs = 5000;

CRGB* leds;
const int* ledmapping;
uint16_t pixelCount;
uint8_t boardRowCount;
CRGB bannerColors[4];

/**
 * Returns one row of the 5-by-7 glyph for a character.
 *
 * Lowercase letters are rendered as uppercase. Supported punctuation is
 * handled explicitly; other characters use a question-mark-like fallback.
 *
 * @param character Character to look up.
 * @param row Zero-based glyph row, from 0 through 6.
 * @return A five-bit row pattern, with the leftmost pixel in bit 4.
 */
uint8_t glyphRow(char character, uint8_t row) {
  static const uint8_t font5x7[36][7] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
    {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
    {0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F},
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C},
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A},
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}
  };

  if (row >= 7) {
    return 0;
  }
  if (character >= 'a' && character <= 'z') {
    character -= 'a' - 'A';
  }
  if (character >= '0' && character <= '9') {
    return font5x7[character - '0'][row];
  }
  if (character >= 'A' && character <= 'Z') {
    return font5x7[10 + character - 'A'][row];
  }

  switch (character) {
    case ' ': return 0;
    case '.': return row == 6 ? 0x04 : 0;
    case ',': return row == 5 ? 0x04 : (row == 6 ? 0x08 : 0);
    case ':': return row == 2 || row == 5 ? 0x04 : 0;
    case ';': return row == 2 || row == 5 ? 0x04 : (row == 6 ? 0x08 : 0);
    case '!': return row < 5 || row == 6 ? 0x04 : 0;
    case '?': return row == 0 ? 0x0E : (row == 1 ? 0x11 : (row == 2 ? 0x01 : (row == 3 ? 0x02 : (row == 4 ? 0x04 : (row == 6 ? 0x04 : 0)))));
    case '-': return row == 3 ? 0x1F : 0;
    case '_': return row == 6 ? 0x1F : 0;
    case '+': return row == 2 || row == 4 ? 0x04 : (row == 3 ? 0x1F : 0);
    case '/': return row == 0 ? 0x01 : (row == 1 ? 0x02 : (row == 2 ? 0x04 : (row == 3 ? 0x08 : 0x10)));
    case '(': return row == 0 || row == 6 ? 0x02 : (row == 1 || row == 5 ? 0x04 : 0x08);
    case ')': return row == 0 || row == 6 ? 0x08 : (row == 1 || row == 5 ? 0x04 : 0x02);
    case '=': return row == 2 || row == 4 ? 0x1F : 0;
    case '\'': return row < 2 ? 0x04 : 0;
    case '"': return row < 2 ? 0x0A : 0;
    case '#': return row == 1 || row == 3 || row == 5 ? 0x0A : (row == 2 || row == 4 ? 0x1F : 0);
    case '%': return row == 0 || row == 1 ? 0x19 : (row == 2 ? 0x02 : (row == 3 ? 0x04 : (row == 4 ? 0x08 : 0x13)));
    default: return row == 0 ? 0x0E : (row == 1 ? 0x11 : (row == 2 ? 0x01 : (row == 3 ? 0x02 : (row == 4 ? 0x04 : (row == 6 ? 0x04 : 0)))));
  }
}

/**
 * Clears and draws one colored frame of the scrolling message on the board.
 *
 * @param message Text to render.
 * @param textX Horizontal position of the first character in board columns.
 */
void drawFrame(const String& message, int textX) {
  const int textTop = (boardRowCount - 7 * textScale) / 2;
  fill_solid(leds, pixelCount, CRGB::Black);

  uint32_t letterIndex = 0;
  for (int characterIndex = 0; characterIndex < message.length(); characterIndex++) {
    const char character = message.charAt(characterIndex);
    const CRGB& letterColor = bannerColors[letterIndex % 4];
    const int characterLeft = textX + characterIndex * characterAdvance;

    for (uint8_t row = 0; row < 7; row++) {
      const uint8_t pattern = glyphRow(character, row);
      for (uint8_t column = 0; column < 5; column++) {
        if (!(pattern & (1U << (4 - column)))) {
          continue;
        }

        const int boardColumn = characterLeft + column;
        if (boardColumn < 0 || boardColumn >= boardColumnCount) {
          continue;
        }

        const int boardRow = textTop + row;
        const int holdRow = (boardColumn % 2 == 0)
          ? boardRowCount - 1 - boardRow
          : boardRow;
        const int holdNumber = boardColumn * boardRowCount + holdRow;
        if (holdNumber < 0 || holdNumber >= boardColumnCount * boardRowCount) {
          continue;
        }

        const int ledNumber = ledmapping[holdNumber];
        if (ledNumber >= 0 && ledNumber < pixelCount) {
          leds[ledNumber] = letterColor;
        }
      }
    }

    if (character != ' ') {
      letterIndex++;
    }
  }

  FastLED.show();
}

/**
 * Draws the next one-pixel step of the message's scrolling animation.
 *
 * @param message Text to scroll.
 * @return True when the final step has been drawn; otherwise false.
 */
bool scroll(const String& message) {
  static int textX = boardColumnCount;
  const int textWidth = message.length() > 0
    ? (static_cast<int>(message.length()) - 1) * characterAdvance + 5
    : 0;

  drawFrame(message, textX);
  if (textX <= -textWidth) {
    textX = boardColumnCount;
    return true;
  }

  textX--;
  return false;
}

}

namespace TextBanner {

/**
 * Sets the LED buffer, board geometry, mapping, and banner color sequence.
 *
 * The pixel buffer and LED mapping are retained by pointer and must remain
 * valid while the banner is in use. Colors are copied in green, cyan, red,
 * yellow order.
 *
 * @param pixelBuffer FastLED buffer used by the rest of the application.
 * @param ledMapping Maps each board hold position to a physical LED index.
 * @param ledCount Number of LEDs in the pixel buffer.
 * @param boardRows Number of hold rows on this board.
 * @param green First banner color.
 * @param cyan Second banner color.
 * @param red Third banner color.
 * @param yellow Fourth banner color.
 */
void begin(CRGB* pixelBuffer, const int* ledMapping, uint16_t ledCount, uint8_t boardRows,
           const CRGB& green, const CRGB& cyan, const CRGB& red, const CRGB& yellow) {
  leds = pixelBuffer;
  ledmapping = ledMapping;
  pixelCount = ledCount;
  boardRowCount = boardRows;
  bannerColors[0] = green;
  bannerColors[1] = cyan;
  bannerColors[2] = red;
  bannerColors[3] = yellow;
}

/**
 * Displays the banner repeatedly until the MoonBoard app connects over BLE.
 *
 * The cloud client and BLE connection are serviced during scrolling and
 * between repetitions. An empty message leaves the board blank while waiting.
 * The function returns once the BLE connection is detected.
 *
 * @param message Banner text, typically the cloud-synchronized intro banner.
 * @param bleSerial BLE serial connection to monitor for the app.
 */
void scrollBanner(const String& message, HardwareBLESerial& bleSerial) {
  // Keep the text fixed during a scroll; take a new copy after the cycle ends.
  String currentMessage = message;
  // The empty-message and repeat-pause paths service the cloud at this interval.
  uint32_t lastCloudUpdate = millis();

  // This method owns BLE polling so a connection can stop the banner promptly.
  while (!bleSerial) {
    if (currentMessage.length() == 0) {
      // With no banner text, keep the board blank and check for a connection.
      bleSerial.poll();
      if (bleSerial) {
        break;
      }

      // Cloud updates may provide the first banner message while we wait.
      if (millis() - lastCloudUpdate >= 100) {
        ArduinoCloud.update();
        lastCloudUpdate = millis();
      }
      currentMessage = message;
      delay(10);
      continue;
    }

    // scroll() draws exactly one horizontal pixel-step and reports cycle end.
    const bool messageComplete = scroll(currentMessage);
    // Check BLE after every step rather than waiting for the whole message.
    bleSerial.poll();
    if (bleSerial) {
      break;
    }

    // Keep cloud properties current while the message is moving.
    ArduinoCloud.update();
    lastCloudUpdate = millis();
    // Pace the next pixel-step, then check BLE again before drawing it.
    delay(scrollStepDelayMs);
    bleSerial.poll();
    if (bleSerial) {
      break;
    }

    // Continue stepping until the message has moved completely off the board.
    if (!messageComplete) {
      continue;
    }

    // Leave a blank board during the pause between complete scrolls.
    fill_solid(leds, pixelCount, CRGB::Black);
    FastLED.show();

    // Keep BLE responsive and service cloud changes during the repeat pause.
    const uint32_t pauseStartTime = millis();
    while (millis() - pauseStartTime < connectionPauseMs) {
      bleSerial.poll();
      if (bleSerial) {
        break;
      }

      if (millis() - lastCloudUpdate >= 100) {
        ArduinoCloud.update();
        lastCloudUpdate = millis();
      }
      delay(10);
    }
    if (bleSerial) {
      break;
    }

    // Use any updated cloud message for the next full scroll.
    currentMessage = message;
  }

  // Return to setup after BLE connects; setup handles the post-wait LED display.
}

}
