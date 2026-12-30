#include <HardwareBLESerial.h>
#include <FastLED.h>
#include <config.h>
#include <ArduinoGraphics.h>
#include <Arduino_LED_Matrix.h>
#include <thingProperties.h>

HardwareBLESerial &bleSerial = HardwareBLESerial::getInstance();

CRGB leds[PixelCount];

CRGB red(BRIGHTNESS, 0, 0);
CRGB green(0, BRIGHTNESS, 0);
CRGB blue(0, 0, BRIGHTNESS);
CRGB yellow(ADDITIONAL_LED_BRIGHTNESS, ADDITIONAL_LED_BRIGHTNESS, 0);
CRGB cyan(0, BRIGHTNESS, BRIGHTNESS);
CRGB pink(BRIGHTNESS, 0, BRIGHTNESS/2);
CRGB violet(BRIGHTNESS/2, 0, BRIGHTNESS);
CRGB black(0);

int state = 0; // Variable to store the current state of the problem string parser
String problemstring = ""; // Variable to store the current problem string
bool useadditionalled = false; // Variable to store the additional LED setting
int problem_loaded_time = 0; // Variable to store the time when a problem was loaded

void animateStartupColor(const CRGB& color) {
  fill_solid(leds, PixelCount, CRGB::Black);
  leds[0] = color;
  for (int i = 0; i < PixelCount; i++) {
    if (i + 1 < PixelCount) {
      leds[i + 1] = color;
    }
    leds[i] = CRGB::Black;
    FastLED.show();
    bleSerial.poll();
    delay(10);
  }
}

void animateStartupColumns() {
  const CRGB startupColors[] = {green, blue, yellow, cyan, pink, violet, red};
  const uint8_t startupColorCount = 7;
  const uint8_t boardColumnCount = 11;
#ifdef MOONBOARD_MINI
  const uint8_t holdsPerColumn = 12;
#else
  const uint8_t holdsPerColumn = 18;
#endif

  fill_solid(leds, PixelCount, CRGB::Black);

  for (int leadingColumn = 0;
       leadingColumn < boardColumnCount + startupColorCount - 1;
       leadingColumn++) {
    fill_solid(leds, PixelCount, CRGB::Black);

    for (int colorIndex = 0; colorIndex < startupColorCount; colorIndex++) {
      const int boardColumn = leadingColumn - colorIndex;
      if (boardColumn < 0 || boardColumn >= boardColumnCount) {
        continue;
      }

      for (int row = 0; row < holdsPerColumn; row++) {
        const int holdNumber = boardColumn * holdsPerColumn + row;
        if (holdNumber >= PixelCount) {
          continue;
        }

        const int ledNumber = ledmapping[holdNumber];
        if (ledNumber >= 0 && ledNumber < PixelCount) {
          leds[ledNumber] = startupColors[colorIndex];
        }
      }
    }

    FastLED.show();
    bleSerial.poll();
    delay(150);
  }
}

void animateStartupRows() {
  const CRGB startupColors[] = {green, blue, yellow, cyan, pink, violet, red};
  const uint8_t startupColorCount = 7;
  const uint8_t boardColumnCount = 11;
#ifdef MOONBOARD_MINI
  const uint8_t boardRowCount = 12;
#else
  const uint8_t boardRowCount = 18;
#endif

  fill_solid(leds, PixelCount, CRGB::Black);

  for (int leadingRow = 0;
       leadingRow < boardRowCount + startupColorCount - 1;
       leadingRow++) {
    fill_solid(leds, PixelCount, CRGB::Black);

    for (int colorIndex = 0; colorIndex < startupColorCount; colorIndex++) {
      const int boardRow = leadingRow - colorIndex;
      if (boardRow < 0 || boardRow >= boardRowCount) {
        continue;
      }

      for (int column = 0; column < boardColumnCount; column++) {
        const int holdRow = (column % 2 == 0)
          ? boardRowCount - 1 - boardRow
          : boardRow;
        const int holdNumber = column * boardRowCount + holdRow;
        if (holdNumber >= PixelCount) {
          continue;
        }

        const int ledNumber = ledmapping[holdNumber];
        if (ledNumber >= 0 && ledNumber < PixelCount) {
          leds[ledNumber] = startupColors[colorIndex];
        }
      }
    }

    FastLED.show();
    bleSerial.poll();
    delay(150);
  }
}

bool scrollMessage(String message) {
  static ArduinoLEDMatrix matrix;
  static bool initialized = false;

  if (!initialized) {
    if (!matrix.begin()) {
      return false;
    }
    initialized = true;
  }

  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(100);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println(message);
  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();
  return true;
}

static const uint8_t introBoardColumnCount = 11;
#ifdef MOONBOARD_MINI
static const uint8_t introBoardRowCount = 12;
#else
static const uint8_t introBoardRowCount = 18;
#endif
static const uint8_t introTextScale = 1;
static const uint8_t introCharacterGap = 2;
static const uint8_t introCharacterAdvance = 5 * introTextScale + introCharacterGap;

uint8_t introGlyphRow(char character, uint8_t row) {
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

const CRGB& introBannerColor(uint32_t letterIndex) {
  switch (letterIndex % 4) {
    case 0: return green;
    case 1: return cyan;
    case 2: return red;
    default: return yellow;
  }
}

void drawIntroBannerFrame(const String& message, int textX) {
  const int scale = introTextScale;
  const int textTop = (introBoardRowCount - 7 * scale) / 2;

  fill_solid(leds, PixelCount, CRGB::Black);

  uint32_t letterIndex = 0;
  for (int characterIndex = 0; characterIndex < message.length(); characterIndex++) {
    const char character = message.charAt(characterIndex);
    const CRGB& letterColor = introBannerColor(letterIndex);
    const int characterLeft = textX + characterIndex * introCharacterAdvance;
    for (uint8_t glyphRow = 0; glyphRow < 7; glyphRow++) {
      const uint8_t rowPattern = introGlyphRow(character, glyphRow);
      for (uint8_t glyphColumn = 0; glyphColumn < 5; glyphColumn++) {
        if (!(rowPattern & (1U << (4 - glyphColumn)))) {
          continue;
        }

        for (int x = 0; x < scale; x++) {
          const int boardColumn = characterLeft + glyphColumn * scale + x;
          if (boardColumn < 0 || boardColumn >= introBoardColumnCount) {
            continue;
          }

          for (int y = 0; y < scale; y++) {
            const int boardRow = textTop + glyphRow * scale + y;
            const int holdRow = (boardColumn % 2 == 0)
              ? introBoardRowCount - 1 - boardRow
              : boardRow;
            const int holdNumber = boardColumn * introBoardRowCount + holdRow;
            if (holdNumber < 0 || holdNumber >= PixelCount) {
              continue;
            }

            const int ledNumber = ledmapping[holdNumber];
            if (ledNumber >= 0 && ledNumber < PixelCount) {
              leds[ledNumber] = letterColor;
            }
          }
        }
      }
    }
    if (character != ' ') {
      letterIndex++;
    }
  }

  FastLED.show();
}

bool waitForBluetooth(uint32_t durationMs) {
  const uint32_t startTime = millis();
  uint32_t lastCloudUpdate = startTime;

  do {
    bleSerial.poll();
    if (bleSerial) {
      return true;
    }

    if (millis() - lastCloudUpdate >= 100) {
      ArduinoCloud.update();
      lastCloudUpdate = millis();
    }
    delay(10);
  } while (millis() - startTime < durationMs);

  return false;
}

bool scrollIntroBanner(const String& message) {
  const int scale = introTextScale;
  const int characterCount = static_cast<int>(message.length());
  const int characterAdvance = introCharacterAdvance;
  const int textWidth = characterCount > 0
    ? (characterCount - 1) * characterAdvance + 5 * scale
    : 0;

  for (int textX = introBoardColumnCount; textX >= -textWidth; textX--) {
    ArduinoCloud.update();
    bleSerial.poll();
    if (bleSerial) {
      return true;
    }

    drawIntroBannerFrame(message, textX);
    if (waitForBluetooth(50)) {
      return true;
    }
  }

  fill_solid(leds, PixelCount, CRGB::Black);
  FastLED.show();
  return false;
}

void onIntroBannerChange()  {
  // Add your code here to act upon IntroBanner change
  Serial.println("IntroBanner changed to: " + introBanner);
}

void onModeSelectChange()  {
  // Add your code here to act upon ModeSelect change
}

void configCloudAndNetwork() {
    // Defined in thingProperties.h
  initProperties();

  // Connect to Arduino IoT Cloud
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  
  /*
     The following function allows you to obtain more information
     related to the state of network and IoT Cloud connection and errors
     the higher number the more granular information you’ll get.
     The default is 0 (only errors).
     Maximum is 4
 */
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
}

void setup(){
  Serial.begin(9600);

  // This delay gives the chance to wait for a Serial Monitor without blocking if none is found
  delay(1500);

  Serial.println("Configuring Network");
  configCloudAndNetwork();

  // Get the latest cloud data
  ArduinoCloud.update();

  Serial.println("Setting up BLE");
  if (!bleSerial.beginAndSetupBLE(BLUETOOTH_NAME)) { // Initialize BLE UART and check if it is successful
    // This should never happen as it means that the BLE setup failed and the program cannot run!
    while (true) {
      Serial.println("BLE setup failed!");
      delay(1000);
    }
  }

  #ifdef GRB
  FastLED.addLeds<WS2811, PixelPin, GRB>(leds, PixelCount);
  #else
  FastLED.addLeds<WS2811, PixelPin, RGB>(leds, PixelCount);
  #endif

  Serial.println("Displaying LED startup animation");
  // Test LEDs by moving the color sequence across the board by column
  animateStartupColumns();
  animateStartupRows();

  fill_solid(leds, PixelCount, black);
  FastLED.show();

  Serial.println("Waiting for MoonBoard App!");
  // Wait for the MoonBoard App to connect
  while (!bleSerial) {
    if (introBanner.length() == 0) {
      (void) waitForBluetooth(250);
      continue;
    }

    const String banner = introBanner;
    if (scrollIntroBanner(banner)) {
      break;
    }
    if (waitForBluetooth(5000)) {
      break;
    }
  }

  fill_solid(leds, PixelCount, CRGB::Black);
  FastLED.show();

  (void) scrollMessage("Connected");
  Serial.println("Connected");
}

void loop() {
  // Get the latest cloud data
  ArduinoCloud.update();

  // Read messages from the BLE UART
  bleSerial.poll();
  
  // Check if message parts are available on the BLE UART
  while (bleSerial.available() > 0) {
    char c = bleSerial.read();
    Serial.print(c); // Print the received character to the Serial Monitor for debugging

    // State 0: wait for configuration instructions (sent only if V2 option is enabled in app) or beginning of problem string
    if (state == 0) {
      if (c == '~') {
        state = 1; // Switch to state 1 (read configuration)
        continue;
      }
      if (c == 'l') {
        state = 2; // Switch to state 2 (read problem string)
        continue;
      }
    }

    // State 1: read configuration option (sent only if V2 option is enabled in app)
    if (state == 1) { 
      if (c == 'D') {
        useadditionalled = true;
        state = 2; // Switch to state 2 (read problem string)
        continue;
      }
      if (c == 'l') {
        state = 2; // Switch to state 2 (read problem string)
        continue;        
      }
    }

    // State 2: wait for the second part of the beginning of a new problem string (# after the lower-case L)
    if (state == 2) {
      if (c == '#') {
        state = 3; // Switch to state 3
        continue;
      }
    }

    // State 3: store hold descriptions in problem string
    if (state == 3) { 
      if (c == '#') { // problem string ends with #
        state = 4; // Switch to state 4 (start parsing and show LEDs)
        continue;
      }
      problemstring.concat(c); // add current character to problem string
    }
  }

  // State 4: complete problem string received, start parsing
  if (state == 4) {
    fill_solid(leds, PixelCount, black); // Turn off all LEDs in LED string
    Serial.println("\n---------");
    Serial.print("Problem string: ");
    Serial.println(problemstring);
    Serial.println("");

    String problemstringstore = problemstring; // store copy of problem string

    if (useadditionalled) { // only render additional LEDs in first loop
      Serial.println("Additional LEDs:");
      while(true){
        int pos = problemstring.indexOf(','); // Hold descriptions are separated by a comma (,)
        
        String hold;
        if (pos > 0) { // Still holds left in the problem string
          hold = problemstring.substring(0, pos); // Extract one hold description
        }
        else { // Last hold in the problem string
          hold = problemstring; 
        }

        char holdtype = hold.charAt(0); // Hold descriptions consist of a hold type (S, P, E) ...
        int holdnumber = hold.substring(1).toInt(); // ... and a hold number
        int lednumber = ledmapping[holdnumber];
        int additionallednumber = lednumber + additionalledmapping[holdnumber];
        if (additionalledmapping[holdnumber] != 0) {
          Serial.print(holdtype);
          Serial.print(holdnumber);
          Serial.print(" --> ");
          Serial.print(additionallednumber);
          if (holdtype == 'S') { // Start hold
            leds[additionallednumber] = yellow;
            Serial.println(" (yellow)");
          }
          // Right, left, match, or foot hold
          if (holdtype == 'R' || holdtype == 'L' || holdtype == 'M' || holdtype =='F' || holdtype =='P') {
            leds[additionallednumber] = yellow;
            Serial.println(" (yellow)");
          }
          // Finish holds don't get an additional LED!
        }        

        if (pos == -1) { // Last hold has been processed!
          Serial.println("");
          break;
        }

        problemstring = problemstring.substring(pos+1, problemstring.length()); // Remove processed hold from string
      }

      problemstring = problemstringstore; // Restore problem string for rendering normal hold LEDs
    }

    Serial.println("Problem LEDs:");
    while(true){ // render all normal LEDs (possibly overriding additional LEDs)
      int pos = problemstring.indexOf(','); // Hold descriptions are separated by a comma (,)
      
      String hold;
      if (pos > 0) { // Still holds left in the problem string
        hold = problemstring.substring(0, pos); // Extract one hold description
      }
      else { // Last hold in the problem string
        hold = problemstring; 
      }

      char holdtype = hold.charAt(0); // Hold descriptions consist of a hold type (S, P, E) ...
      int holdnumber = hold.substring(1).toInt(); // ... and a hold number
      int lednumber = ledmapping[holdnumber];
      Serial.print(holdtype);
      Serial.print(holdnumber);
      Serial.print(" --> ");
      Serial.print(lednumber);
      if (holdtype == 'S') { // Start hold
        leds[lednumber] = green;
        Serial.println(" (green)");
      }
      if (holdtype == 'R' || holdtype =='P') { // Right hold
        leds[lednumber] = blue;
        Serial.println(" (blue)");
      }
      if (holdtype == 'L') { // Left hold
        leds[lednumber] = violet;
        Serial.println(" (violet)");
      }
      if (holdtype == 'M') { // Match hold
        leds[lednumber] = pink;
        Serial.println(" (pink)");
      }
      if (holdtype == 'F') { // Foot hold
        leds[lednumber] = cyan;
        Serial.println(" (cyan)");
      }
      if (holdtype == 'E') { // End hold
        leds[lednumber] = red;
        Serial.println(" (red)");
      }
      
      if (pos == -1) { // Last hold has been processed!
        FastLED.show(); // Light up all hold (and additional) LEDs
        problemstring = ""; // Reset problem string
        useadditionalled = false; // Reset additional LED option
        problem_loaded_time = millis(); // Set problem loaded time
        state = 0; // Switch to state 0 (wait for new problem string or configuration)
        Serial.println("---------\n");
        break;
      }

      problemstring = problemstring.substring(pos+1, problemstring.length()); // Remove processed hold from string
    }
  }

  // When "auto turn off" enabled, clear the LEDs after x minutes of inactivity
  if (AUTO_TURN_OFF && problem_loaded_time && millis() - problem_loaded_time > AUTO_TURN_OFF_MINUTES * 60000) {
    Serial.println("---------\n");
    Serial.println("Turning off LEDs due to inactivity");

    fill_solid(leds, PixelCount, black); // Turn off all LEDs in LED string
    FastLED.show(); // Light up all hold (and additional) LEDs
    problem_loaded_time = 0; // Reset problem loaded time

    Serial.println("---------\n");
  }
}
