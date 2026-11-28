/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Minuterie 1 (diviseur 1024, max ~8,4 s), utilisée soit comme chronomètre
 *               (start/getElapsedMs), soit comme délai non bloquant (startCountdown), pas les deux à la fois.
 * Matériel : aucune broche ; minuterie 1.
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
