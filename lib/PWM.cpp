/*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'un PWM matériel sur le robot.
    */

#define F_CPU 8000000UL
#include "PWM.hpp"

PWM::PWM(char canal, volatile uint8_t *registerAddress, uint8_t speedPin):
    canal(canal),
    registerAddress(registerAddress),
    speedPin(speedPin),
    pourcentage(0)
    {
    *registerAddress |= (1 << speedPin);
    setPourcentage(pourcentage);
}

void PWM::setPourcentage(int nouveauPourcentage)
{
    if (nouveauPourcentage < 0) {
        pourcentage = 0;
    } else if (nouveauPourcentage > 100) {
        pourcentage = 100;
    } else {
        pourcentage = nouveauPourcentage;
    }

    const uint16_t rapportCyclique =
        static_cast<uint16_t>(pourcentage) * 255 / 100;

    if (canal == 'A') {
        OCR1A = static_cast<uint8_t>(rapportCyclique);
    } else if (canal == 'B') {
        OCR1B = static_cast<uint8_t>(rapportCyclique);
    }

    TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM10);
    TCCR1B = (1 << CS11);
    TCCR1C = 0;
}
