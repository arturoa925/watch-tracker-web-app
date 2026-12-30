//
// screen.cpp — ILI9341 via hardware SPI (Wokwi stand-in for Stick ST7789).
//
// Real M5StickS3 change list:
//   - Display is 135x240 ST7789 (portrait by default on the Stick)
//   - Prefer M5GFX / M5.Lcd from the M5Unified / M5StickS3 BSP
//   - Keep function names the same; only rewrite the drawing calls inside
//   - Text will need smaller sizes / wrapping for the narrow 135px width
//
// PERFORMANCE note (why this file changed):
//   Adafruit_ILI9341(cs, dc, mosi, sck, rst) = software SPI (bit-bang).
//   In Wokwi that makes every fillScreen take a long time, so loop() cannot
//   poll buttons or the IMU. Hardware SPI + partial redraws fixes that.

#include "screen.h"
#include "config.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// Hardware SPI constructor: (&SPI, DC, CS, RST).
// Pins for SCK/MOSI come from SPI.begin(...) in screenBegin().
static Adafruit_ILI9341 g_tft = Adafruit_ILI9341(&SPI, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST);

// Layout constants (landscape 320x240 after setRotation(1)).
static const int HEADER_H = 36;
static const int REP_X = 8;
static const int REP_Y = 95;
static const int REP_W = 160;
static const int REP_H = 60;
static const int DYN_X = 8;
static const int DYN_Y = 200;
static const int DYN_W = 140;
static const int DYN_H = 14;
static const int NAME_X = 8;
static const int NAME_Y = 50;
static const int NAME_W = 304;
static const int NAME_H = 80;

static void fillHeader(uint16_t color) {
  g_tft.fillRect(0, 0, g_tft.width(), HEADER_H, color);
}

static void drawHints(const char* line1, const char* line2) {
  g_tft.fillRect(0, g_tft.height() - 30, g_tft.width(), 30, ILI9341_BLACK);
  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_LIGHTGREY);
  g_tft.setCursor(8, g_tft.height() - 28);
  g_tft.print(line1);
  g_tft.setCursor(8, g_tft.height() - 14);
  g_tft.print(line2);
}

static void drawWrappedName(const char* exerciseName, int y) {
  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_YELLOW);
  g_tft.setCursor(NAME_X, y);

  // Naive wrap: ~18 chars per line for size-2 text on 320px.
  String name(exerciseName);
  if (name.length() <= 18) {
    g_tft.print(name);
  } else {
    g_tft.println(name.substring(0, 18));
    g_tft.setCursor(NAME_X, y + 24);
    g_tft.print(name.substring(18));
  }
}

void screenBegin() {
  // Bind FSPI to the same pins as diagram.json, then hand the bus to Adafruit.
  SPI.begin(PIN_TFT_SCK, /*miso*/ -1, PIN_TFT_MOSI, PIN_TFT_CS);

  g_tft.begin();
  // Landscape: wider text area, closer vibe to holding the Stick sideways.
  g_tft.setRotation(1);  // 320 x 240
  g_tft.fillScreen(ILI9341_BLACK);
  Serial.println(F("[screen] ILI9341 ready (hardware SPI, ST7789 stand-in)"));
}

void screenShowChoosing(const char* exerciseName, int exerciseIndex, int exerciseCount) {
  g_tft.fillScreen(ILI9341_BLACK);
  fillHeader(ILI9341_NAVY);

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(8, 10);
  g_tft.print(F("Choose exercise"));

  screenUpdateChoosingExercise(exerciseName, exerciseIndex, exerciseCount);
  drawHints("A: start set 1", "B: next exercise");
}

void screenUpdateChoosingExercise(const char* exerciseName, int exerciseIndex, int exerciseCount) {
  // Only the name / index region — cycling B must stay snappy.
  g_tft.fillRect(NAME_X, NAME_Y, NAME_W, NAME_H, ILI9341_BLACK);

  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_CYAN);
  g_tft.setCursor(NAME_X, NAME_Y);
  g_tft.print(exerciseIndex + 1);
  g_tft.print('/');
  g_tft.print(exerciseCount);

  drawWrappedName(exerciseName, NAME_Y + 20);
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

  g_tft.setTextSize(2);
  g_tft.setTextColor(ILI9341_LIGHTGREY);
  g_tft.setCursor(180, 115);
  g_tft.print(F("reps"));

  screenUpdateRepCount(reps);
  drawHints("A: end set", "B: end workout");
}

void screenUpdateRepCount(int reps) {
  // Big number only — called on every counted rep.
  g_tft.fillRect(REP_X, REP_Y, REP_W, REP_H, ILI9341_BLACK);
  g_tft.setTextSize(5);
  g_tft.setTextColor(ILI9341_WHITE);
  g_tft.setCursor(REP_X, REP_Y);
  g_tft.print(reps);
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
  // Tiny strip above the hints — does NOT wipe the whole screen.
  g_tft.fillRect(DYN_X, DYN_Y, DYN_W, DYN_H, ILI9341_BLACK);
  g_tft.setTextSize(1);
  g_tft.setTextColor(ILI9341_ORANGE);
  g_tft.setCursor(DYN_X, DYN_Y);
  g_tft.print(F("dyn "));
  g_tft.print(dynamicMs2, 1);
  g_tft.print(F(" m/s2"));
}
