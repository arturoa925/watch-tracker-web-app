//
// screen.cpp — ILI9341 implementation (Wokwi stand-in for M5StickS3 ST7789).
//
// Real M5StickS3 change list:
//   - Display is 135x240 ST7789 (portrait by default on the Stick)
//   - Prefer M5GFX / M5.Lcd from the M5Unified / M5StickS3 BSP
//   - Keep function names the same; only rewrite the drawing calls inside
//   - Text will need smaller sizes / wrapping for the narrow 135px width

#include "screen.h"
#include "config.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// Software-SPI constructor so our pins match diagram.json exactly
// (hardware SPI defaults can differ across ESP32 Arduino core versions).
static Adafruit_ILI9341 g_tft =
    Adafruit_ILI9341(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK, PIN_TFT_RST);

static void fillHeader(uint16_t color) {
  g_tft.fillRect(0, 0, g_tft.width(), 36, color);
}

static void drawHints(const char* line1, const char* line2) {
  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_LIGHTGREY);
  g_tft.setCursor(8, g_tft.height() - 28);
  g_tft.print(line1);
  g_tft.setCursor(8, g_tft.height() - 14);
  g_tft.print(line2);
}

void screenBegin() {
  g_tft.begin();
  // Landscape: wider text area, closer vibe to holding the Stick sideways.
  // Real Stick UI can stay portrait — that's a layout choice, not a schema one.
  g_tft.setRotation(1);  // 320 x 240
  g_tft.fillScreen(ILI9341_BLACK);
  Serial.println(F("[screen] ILI9341 ready (ST7789 stand-in)"));
}

void screenShowChoosing(const char* exerciseName, int exerciseIndex, int exerciseCount) {
  g_tft.fillScreen(ILI9341_BLACK);
  fillHeader(ILI9341_NAVY);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 10);
  g_tft.print(F("Choose exercise"));

  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_CYAN);
  g_tft.setCursor(8, 50);
  g_tft.print(exerciseIndex + 1);
  g_tft.print('/');
  g_tft.print(exerciseCount);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_YELLOW);
  g_tft.setCursor(8, 80);

  // Naive wrap: print up to ~18 chars per line for size-2 text on 320px.
  String name(exerciseName);
  if (name.length() <= 18) {
    g_tft.print(name);
  } else {
    g_tft.println(name.substring(0, 18));
    g_tft.setCursor(8, 104);
    g_tft.print(name.substring(18));
  }

  drawHints("A: start set 1", "B: next exercise");
}

void screenShowCounting(const char* exerciseName, int setNumber, int reps) {
  g_tft.fillScreen(ILI9341_BLACK);
  fillHeader(ILI9341_DARKGREEN);

  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 12);
  g_tft.print(exerciseName);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_CYAN);
  g_tft.setCursor(8, 55);
  g_tft.print(F("Set "));
  g_tft.print(setNumber);

  g_tft.setTextSize(5);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 100);
  g_tft.print(reps);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_LIGHTGREY);
  g_tft.setCursor(100, 120);
  g_tft.print(F("reps"));

  drawHints("A: end set", "B: end workout");
}

void screenShowSetDone(const char* exerciseName, int setNumber, int reps) {
  g_tft.fillScreen(ILI9341_BLACK);
  fillHeader(ILI9341_OLIVE);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 10);
  g_tft.print(F("Set saved"));

  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_CYAN);
  g_tft.setCursor(8, 55);
  g_tft.print(exerciseName);

  g_tft.setTextSize(3);
  g_tft.setTextColor(ILI9341_YELLOW);
  g_tft.setCursor(8, 90);
  g_tft.print(F("S"));
  g_tft.print(setNumber);
  g_tft.print(F(": "));
  g_tft.print(reps);
  g_tft.print(F(" reps"));

  drawHints("A: next set (same exercise)", "B: change exercise");
}

void screenShowWorkoutDone() {
  g_tft.fillScreen(ILI9341_BLACK);
  fillHeader(ILI9341_PURPLE);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 10);
  g_tft.print(F("Workout done"));

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_GREEN);
  g_tft.setCursor(8, 80);
  g_tft.println(F("JSON printed"));
  g_tft.setCursor(8, 110);
  g_tft.println(F("to Serial."));

  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_LIGHTGREY);
  g_tft.setCursor(8, 160);
  g_tft.println(F("Open the Serial Monitor in Wokwi"));
  g_tft.setCursor(8, 174);
  g_tft.println(F("to copy the workouts payload."));

  drawHints("Reset the sim to start again", "");
}

void screenShowDebugMag(float dynamicMs2) {
  // Small non-destructive update at the bottom (overwrites the hint area).
  g_tft.fillRect(0, g_tft.height() - 40, g_tft.width(), 16, ILI9341_BLACK);
  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_ORANGE);
  g_tft.setCursor(8, g_tft.height() - 36);
  g_tft.print(F("dyn "));
  g_tft.print(dynamicMs2, 1);
  g_tft.print(F(" m/s2"));
}
