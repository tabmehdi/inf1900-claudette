// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Contrôle de la DEL bicolore (rouge/verte) de la carte mère.
// Matériel : voir LED.hpp.

#include "LED.hpp"
#include "Delay.hpp"

LED::LED(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t greenPin, uint8_t redPin)
    : port_(port), greenPin_(greenPin), redPin_(redPin) {
    *ddr |= (1 << greenPin) | (1 << redPin);
    *port &= ~((1 << greenPin) | (1 << redPin));
}


void LED::setColor(Color color, uint16_t durationMs) {
    switch (color) {
        case Color::NONE:
            *port_ &= ~(1 << greenPin_);
            *port_ &= ~(1 << redPin_);
            return;

        case Color::GREEN:
            *port_ |= (1 << greenPin_);
            *port_ &= ~(1 << redPin_);
            break;

        case Color::RED:
            *port_ |= (1 << redPin_);
            *port_ &= ~(1 << greenPin_);
            break;

        case Color::AMBER:
            *port_ |= (1 << greenPin_);
            *port_ &= ~(1 << redPin_);
            Delay::wait(AMBER_DELAY_MS);
            *port_ |= (1 << redPin_);
            *port_ &= ~(1 << greenPin_);
            Delay::wait(AMBER_DELAY_MS);
            return;
    }

    if (durationMs > 0) {
        Delay::wait(durationMs);
        *port_ &= ~(1 << greenPin_);
        *port_ &= ~(1 << redPin_);
    }
}
