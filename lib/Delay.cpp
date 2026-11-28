// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Attentes bloquantes en millisecondes avec la minuterie 2.
// Matériel : voir Delay.hpp.

#include "Delay.hpp"

namespace {
// Diviseur 64 : 8 MHz / 64 = 125 000 tics/s -> 125 tics = 1 ms (compteur de 0 à 124).
constexpr uint8_t TICKS_PER_MS_MINUS_ONE = 124;
}


void Delay::wait(uint16_t durationMs) {
    // TCCR2A : mode CTC (WGM21), TCNT2 revient à 0 quand il atteint OCR2A.
    TCCR2A = (1 << WGM21);
    OCR2A = TICKS_PER_MS_MINUS_ONE;
    TCNT2 = 0;
    TIFR2 = (1 << OCF2A);

    // TCCR2B : démarre la minuterie avec le diviseur 64 (CS22 = 1, code 100 pour la minuterie 2).
    TCCR2B = (1 << CS22);

    for (uint16_t elapsedMs = 0; elapsedMs < durationMs; ++elapsedMs) {
        while (!(TIFR2 & (1 << OCF2A))) {
        }
        TIFR2 = (1 << OCF2A);
    }

    TCCR2B = 0;
}
