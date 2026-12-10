#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SD.h>
#include <FS.h>

// =========================================================================
//  ESP32-S3 Handheld Gamepad Console (2.8" TFT + SD + 12 Buttons)
// =========================================================================

// --- Display & SD SPI Pinout ---
#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST   -1   // Display RESET tied to 3.3V or EN (frees GPIO 8 for Button A)
#define SD_CS     15

#define SPI_MOSI  11
#define SPI_SCLK  12
#define SPI_MISO  13

// --- Gamepad Button Pinout (Active LOW with INPUT_PULLUP) ---
#define BTN_UP      6
#define BTN_DOWN    7
#define BTN_LEFT   38
#define BTN_RIGHT  14

#define BTN_A       8
#define BTN_B       5
#define BTN_X      16
#define BTN_Y      17

#define BTN_SELECT 18
#define BTN_START  21

#define BTN_L1     47
#define BTN_R1     42

#define NUM_BUTTONS 12

struct GameButton {
  const char* name;
  uint8_t pin;
  bool pressed;
  bool lastState;
  int x;
  int y;
  int w;
  int h;
  uint16_t color;
};

GameButton buttons[NUM_BUTTONS] = {
  // D-Pad (Left side)
  { "UP",     BTN_UP,     false, false,  48,  80, 26, 26, ILI9341_CYAN },
  { "DOWN",   BTN_DOWN,   false, false,  48, 140, 26, 26, ILI9341_CYAN },
  { "LEFT",   BTN_LEFT,   false, false,  18, 110, 26, 26, ILI9341_CYAN },
  { "RIGHT",  BTN_RIGHT,  false, false,  78, 110, 26, 26, ILI9341_CYAN },

  // Action Buttons (Right side - Diamond layout)
  { "X",      BTN_X,      false, false, 245,  80, 26, 26, ILI9341_BLUE },
  { "Y",      BTN_Y,      false, false, 215, 110, 26, 26, ILI9341_GREEN },
  { "B",      BTN_B,      false, false, 245, 140, 26, 26, ILI9341_YELLOW },
  { "A",      BTN_A,      false, false, 275, 110, 26, 26, ILI9341_RED },

  // Center / Menu Buttons
  { "SELECT", BTN_SELECT, false, false, 115, 125, 38, 18, ILI9341_WHITE },
  { "START",  BTN_START,  false, false, 165, 125, 38, 18, ILI9341_WHITE },

  // Shoulder Buttons (Top corners)
  { "L1",     BTN_L1,     false, false,  15,  44, 60, 22, ILI9341_MAGENTA },
  { "R1",     BTN_R1,     false, false, 245,  44, 60, 22, ILI9341_MAGENTA }
};

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
bool sdAvailable = false;

void drawButtonGraphic(const GameButton& b) {
  uint16_t fillCol = b.pressed ? b.color : 0x18E3; // Glow active color or Dark Grey
  uint16_t borderCol = b.pressed ? ILI9341_WHITE : b.color;
  uint16_t textCol = b.pressed ? ILI9341_BLACK : ILI9341_WHITE;

  // D-pad & Action buttons are rounded squares / circles
  if (strcmp(b.name, "SELECT") == 0 || strcmp(b.name, "START") == 0 || 
      strcmp(b.name, "L1") == 0 || strcmp(b.name, "R1") == 0) {
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 4, fillCol);
    tft.drawRoundRect(b.x, b.y, b.w, b.h, 4, borderCol);

    tft.setTextColor(textCol);
    tft.setTextSize(1);
    int textOffset = (b.w - (strlen(b.name) * 6)) / 2;
    tft.setCursor(b.x + textOffset, b.y + 5);
    tft.print(b.name);
  } else {
    // Circle buttons for D-Pad and ABXY
    int radius = b.w / 2;
    int centerX = b.x + radius;
    int centerY = b.y + radius;
    tft.fillCircle(centerX, centerY, radius, fillCol);
    tft.drawCircle(centerX, centerY, radius, borderCol);

    tft.setTextColor(textCol);
    tft.setTextSize(1);
    tft.setCursor(centerX - 3, centerY - 4);
    tft.print(b.name[0]);
  }
}

void renderStaticUI() {
  tft.fillScreen(ILI9341_BLACK);

  // Top Banner
  tft.fillRect(0, 0, 320, 36, ILI9341_NAVY);
  tft.drawFastHLine(0, 36, 320, ILI9341_CYAN);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(12, 10);
  tft.print("ESP32-S3 CONTROLLER");

  // Center D-Pad hub decoration
  tft.fillRect(48, 110, 26, 26, 0x10A2);

  // Draw initial state of all 12 buttons
  for (int i = 0; i < NUM_BUTTONS; i++) {
    drawButtonGraphic(buttons[i]);
  }

  // Bottom Status Area
  tft.drawRoundRect(10, 185, 300, 48, 4, ILI9341_DARKGREY);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_YELLOW);
  tft.setCursor(20, 193);
  tft.print("LAST PRESSED: ");
  tft.setTextColor(ILI9341_WHITE);
  tft.print("None");

  tft.setTextColor(ILI9341_LIGHTGREY);
  tft.setCursor(20, 210);
  tft.printf("SD Card: %s | Active Buttons: 12", sdAvailable ? "Mounted" : "Not Mounted");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=================================================");
  Serial.println("  ESP32-S3 12-Button Gamepad Controller Setup    ");
  Serial.println("=================================================");

  // 1. Initialize all 12 buttons with internal pull-ups (active LOW)
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttons[i].pin, INPUT_PULLUP);
    buttons[i].lastState = HIGH;
    buttons[i].pressed = false;
    Serial.printf("Button [%-6s] initialized on GPIO %d\n", buttons[i].name, buttons[i].pin);
  }

  // 2. Chip Selects
  pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

  // 3. Hardware SPI
  SPI.begin(SPI_SCLK, SPI_MISO, SPI_MOSI);

  // 4. Initialize Display
  tft.begin(10000000); // 10MHz clock
  tft.setRotation(1);   // Landscape

  // 5. Try mounting SD Card
  if (SD.begin(SD_CS)) {
    sdAvailable = true;
    Serial.println("[OK] SD Card mounted successfully.");
  } else {
    sdAvailable = false;
    Serial.println("[INFO] SD Card slot not inserted or skipped.");
  }

  // 6. Render Controller UI
  renderStaticUI();
  Serial.println("[READY] Gamepad UI active! Press any button to test.");
}

void loop() {
  bool stateChanged = false;
  const char* activeName = nullptr;

  for (int i = 0; i < NUM_BUTTONS; i++) {
    // Read button (LOW = pressed because of INPUT_PULLUP)
    bool isDown = (digitalRead(buttons[i].pin) == LOW);

    if (isDown != buttons[i].pressed) {
      buttons[i].pressed = isDown;
      drawButtonGraphic(buttons[i]); // Instant selective re-draw

      if (isDown) {
        activeName = buttons[i].name;
        stateChanged = true;
        Serial.printf("[INPUT] Button '%s' PRESSED (GPIO %d)\n", buttons[i].name, buttons[i].pin);
      } else {
        Serial.printf("[INPUT] Button '%s' RELEASED\n", buttons[i].name);
      }
    }
  }

  // Update bottom text when a button is pressed
  if (stateChanged && activeName != nullptr) {
    tft.fillRect(100, 193, 190, 12, ILI9341_BLACK);
    tft.setTextColor(ILI9341_GREEN);
    tft.setTextSize(1);
    tft.setCursor(100, 193);
    tft.printf("%s (GPIO %d)", activeName, buttons[0].pin);
    for (int i = 0; i < NUM_BUTTONS; i++) {
      if (strcmp(buttons[i].name, activeName) == 0) {
        tft.setCursor(100, 193);
        tft.printf("%s (GPIO %d)", buttons[i].name, buttons[i].pin);
        break;
      }
    }
  }

  delay(10); // 10ms debounce loop (~100Hz polling rate)
}
