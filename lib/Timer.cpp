// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Minuterie 1 (diviseur 1024, max ~8,4 s), utilisée soit comme chronomètre
//               (start/getElapsedMs), soit comme délai non bloquant (startCountdown), pas les deux à la fois.
// Matériel : voir Timer.hpp.

#include <avr/interrupt.h>
#include "Timer.hpp"

namespace {
// Diviseur 1024 : 8 MHz / 1024 = 7812,5 tics/s -> 1 tic = 128 µs.
constexpr uint32_t MICROSECONDS_PER_TICK = 128;
constexpr uint32_t MICROSECONDS_PER_MS = 1000;
}


void Timer::start() {
    const uint8_t oldSREG = SREG;
    cli();

    TCCR1B = 0;                           // Arrête la minuterie pendant la configuration.
    TCCR1A = 0;                           // Mode normal : TCNT1 compte de 0 à 0xFFFF.
    TIMSK1 &= ~(1 << OCIE1A);             // Annule un compte à rebours en cours.
    TCNT1 = 0;
    TIFR1 = (1 << TOV1) | (1 << OCF1A);   // Efface les drapeaux (on écrit des 1).
    TCCR1B = (1 << CS12) | (1 << CS10);   // Démarre avec le diviseur 1024.

    SREG = oldSREG;
}


void Timer::stop() {
    TCCR1B = 0;
    TIMSK1 &= ~(1 << OCIE1A);
}


uint16_t Timer::getElapsedMs() {
    const uint8_t oldSREG = SREG;
    cli();
    const uint16_t ticks = TCNT1;
    const bool hasOverflowed = (TIFR1 & (1 << TOV1)) != 0;
    SREG = oldSREG;

    if (hasOverflowed) {
        return OVERFLOW_MS;
    }

    return static_cast<uint32_t>(ticks) * MICROSECONDS_PER_TICK / MICROSECONDS_PER_MS;
}


void Timer::startCountdown(uint16_t durationMs) {
    if (durationMs == 0) {
        return;
    }
    if (durationMs > MAX_COUNTDOWN_MS) {
        durationMs = MAX_COUNTDOWN_MS;
    }

    const uint16_t ticks = static_cast<uint32_t>(durationMs) * MICROSECONDS_PER_MS / MICROSECONDS_PER_TICK;

    const uint8_t oldSREG = SREG;
    cli();

    TCCR1B = 0;                // Arrête la minuterie pendant la configuration.
    TCCR1A = 0;
    TCNT1 = 0;
    OCR1A = ticks - 1;         // Le compteur va de 0 à OCR1A inclus, soit « ticks » valeurs.
    TIFR1 = (1 << OCF1A);      // Efface un drapeau resté levé (on écrit un 1).
    TIMSK1 |= (1 << OCIE1A);   // TIMSK1 : interruption quand TCNT1 atteint OCR1A.

    // TCCR1B : mode CTC (WGM12, TOP = OCR1A) et diviseur 1024 (CS12 | CS10).
    TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10);

    SREG = oldSREG;
}
