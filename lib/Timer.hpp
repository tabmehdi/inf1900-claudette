/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Mesure d'un intervalle de temps avec la minuterie 1 (diviseur 1024, max ~8,4 s).
 */

#pragma once
#include <avr/io.h>

class Timer {
public:
  static constexpr uint16_t OVERFLOW_MS = 0xFFFF;
  static constexpr uint16_t MAX_COUNTDOWN_MS = 8388;   // 65 535 tics × 128 µs

  static void start();
  static void stop();
  static uint16_t getElapsedMs();

  static void startCountdown(uint16_t durationMs);
};