#pragma once
//
// screen — tiny wrapper around the TFT.
//
// WHY wrap the display?
//   UI code in main.cpp should say "show the counting screen", not poke
//   ILI9341 registers. On the real Stick you swap this file for ST7789 /
//   M5.Lcd and leave the call sites alone.

#include <Arduino.h>

// Call once from setup().
void screenBegin();

// Full-screen redraws for each app state. Keeping redraws explicit (instead
// of a retained-mode UI framework) makes the beginner flow easier to follow.
void screenShowChoosing(const char* exerciseName, int exerciseIndex, int exerciseCount);
void screenShowCounting(const char* exerciseName, int setNumber, int reps);
void screenShowSetDone(const char* exerciseName, int setNumber, int reps);
void screenShowWorkoutDone();

// Optional debug line (accel magnitude) drawn small at the bottom while counting.
void screenShowDebugMag(float dynamicMs2);
