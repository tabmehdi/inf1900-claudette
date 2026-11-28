// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-03
// Description : Joue une note sur le piézo avec la minuterie 1 en mode CTC.
// Matériel : voir Sound.hpp.

#include <avr/io.h>
#include <avr/interrupt.h>
#include "Sound.hpp"
#include "Delay.hpp"

namespace {
// Fil rouge : sortie OC1A (PD5), imposée par le matériel.
volatile uint8_t* const SOUND_DDR = &OC1A_DDR;
volatile uint8_t* const SOUND_PORT = &OC1A_PORT;
constexpr uint8_t SOUND_PIN = OC1A_BIT;

constexpr uint8_t FIRST_MIDI = static_cast<uint8_t>(Note::A2);
constexpr uint8_t LAST_MIDI = static_cast<uint8_t>(Note::A5);

// Fréquences arrondies au hertz près : f = 440 * 2^((n - 69) / 12).
constexpr uint16_t FREQUENCIES_HZ[LAST_MIDI - FIRST_MIDI + 1] = {
    110, 117, 123,                                                // A2 à B2.
    131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247,   // C3 à B3.
    262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494,   // C4 à B4.
    523, 554, 587, 622, 659, 698, 740, 784, 831, 880              // C5 à A5.
};

// En CTC avec basculement : f = F_CPU / (2 * N * (1 + OCR1A)), donc OCR1A = F_CPU / (2 * N * f) - 1.
// Avec N = 8 : de 4544 (110 Hz) à 567 (880 Hz), ce qui tient dans les 16 bits de la minuterie 1.
constexpr uint32_t PRESCALER = 8;
constexpr uint32_t TOGGLES_PER_PERIOD = 2;
}


Sound::Sound(volatile uint8_t* groundDdr, volatile uint8_t* groundPort, uint8_t groundPin) {
    *SOUND_DDR |= (1 << SOUND_PIN);
    *SOUND_PORT &= ~(1 << SOUND_PIN);

    *groundDdr |= (1 << groundPin);
    *groundPort &= ~(1 << groundPin);
}


void Sound::play(Note note, uint16_t durationMs) {
    const uint8_t midi = static_cast<uint8_t>(note);
    if (midi < FIRST_MIDI || midi > LAST_MIDI) {
        return;   // L'énoncé demande d'ignorer les notes hors du tableau.
    }

    const uint16_t frequency = FREQUENCIES_HZ[midi - FIRST_MIDI];
    const uint16_t compareValue = F_CPU / (TOGGLES_PER_PERIOD * PRESCALER * frequency) - 1;

    const uint8_t oldSREG = SREG;
    cli();

    TCCR1B = 0;   // Arrête la minuterie pendant la configuration.
    TIMSK1 = 0;   // Aucune interruption de la minuterie 1.
    OCR1A = compareValue;
    TCNT1 = 0;    // Évite de dépasser une nouvelle valeur OCR1A plus petite.

    // TCCR1A : COM1A0 = basculement de OC1A à chaque égalité, ce qui produit un signal carré.
    TCCR1A = (1 << COM1A0);

    // TCCR1B : mode CTC (WGM12, TOP = OCR1A) et diviseur 8 (CS11).
    TCCR1B = (1 << WGM12) | (1 << CS11);

    SREG = oldSREG;

    if (durationMs > 0) {
        Delay::wait(durationMs);
        stop();
    }
}


void Sound::stop() {
    TCCR1B = 0;                         // Arrête la minuterie.
    TCCR1A = 0;                         // Déconnecte OC1A : la broche reprend la valeur de PORT.
    *SOUND_PORT &= ~(1 << SOUND_PIN);   // Laisse le piézo à 0 V, donc silencieux.
}
