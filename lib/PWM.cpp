/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Génération d'un signal PWM matériel avec la minuterie 0.
 * Matériel : voir PWM.hpp.
 */

#include "PWM.hpp"

namespace {
// Broches imposées par le matériel : sorties OC0A (PB3) et OC0B (PB4) de la minuterie 0.
volatile uint8_t* const DDR_CHANNEL_A = &OC0A_DDR;
volatile uint8_t* const DDR_CHANNEL_B = &OC0B_DDR;
constexpr uint8_t PIN_CHANNEL_A = OC0A_BIT;
constexpr uint8_t PIN_CHANNEL_B = OC0B_BIT;

constexpr uint8_t MAX_PERCENT = 100;
constexpr uint8_t TIMER_TOP = 255;
}

PWM::PWM(Channel channel) : channel(channel) {
    // TCCR0A : PWM phase correcte 8 bits (WGM00), TOP = 0xFF.
    // COM0x1 : sortie non inversée, activée seulement pour le canal utilisé.
    if (channel == Channel::A) {
        *DDR_CHANNEL_A |= (1 << PIN_CHANNEL_A);
        TCCR0A |= (1 << COM0A1) | (1 << WGM00);
    } else {
        *DDR_CHANNEL_B |= (1 << PIN_CHANNEL_B);
        TCCR0A |= (1 << COM0B1) | (1 << WGM00);
    }

    // TCCR0B : diviseur 8 -> f = 8 MHz / (8 * 510) ~ 1,96 kHz.
    TCCR0B = (1 << CS01);

    setDutyCycle(0);
}

void PWM::setDutyCycle(uint8_t percent) {
    if (percent > MAX_PERCENT) {
        percent = MAX_PERCENT;
    }

    const uint8_t compareValue = static_cast<uint16_t>(percent) * TIMER_TOP / MAX_PERCENT;

    if (channel == Channel::A) {
        OCR0A = compareValue;
    } else {
        OCR0B = compareValue;
    }
}
