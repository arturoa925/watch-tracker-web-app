#pragma once
//
// screen — tiny wrapper around the TFT.
//
// WHY wrap the display?
//   UI code in main.cpp should say "show the counting screen", not poke
//   ILI9341 registers. On the real Stick you swap this file for ST7789 /
//   M5.Lcd and leave the call sites alone.
//
// WHY partial updates?
//   Full fillScreen() over bit-banged (software) SPI is extremely slow in
//   Wokwi and can stall loop() for seconds — buttons look dead, IMU lags.
//   We use hardware SPI and only redraw the rectangles that changed.

#include <Arduino.h>

// Call once from setup().
void screenBegin();

// Full layout for a state transition (OK to be slower — happens rarely).
void screenShowChoosing(const char* exerciseName, int exerciseIndex, int exerciseCount);
void screenShowCounting(const char* exerciseName, int setNumber, int reps);
void screenShowSetDone(const char* exerciseName, int setNumber, int reps);
void screenShowWorkoutDone(const char* workoutId, int exerciseCount, int finishedWorkouts);

// Fast partial updates used while a state is active.
void screenUpdateChoosingExercise(const char* exerciseName, int exerciseIndex, int exerciseCount);
void screenUpdateRepCount(int reps);
void screenShowDebugMag(float dynamicMs2);
