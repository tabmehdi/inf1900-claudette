/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Contrôle de la DEL bicolore (rouge/verte) de la carte mère.
 * Matériel : voir LED.hpp.
 */

#include "LED.hpp"
#include "Delay.hpp"

LED::LED(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t greenPin, uint8_t redPin)
    : port(port), greenPin(greenPin), redPin(redPin) {
    *ddr |= (1 << greenPin) | (1 << redPin);
    *port &= ~((1 << greenPin) | (1 << redPin));
}

void LED::setColor(Color color, uint16_t durationMs) {
    switch (color) {
        case Color::NONE:
            *port &= ~(1 << greenPin);
            *port &= ~(1 << redPin);
            return;

        case Color::GREEN:
            *port |= (1 << greenPin);
            *port &= ~(1 << redPin);
            break;

        case Color::RED:
            *port |= (1 << redPin);
            *port &= ~(1 << greenPin);
            break;

        case Color::AMBER:
            *port |= (1 << greenPin);
            *port &= ~(1 << redPin);
            Delay::wait(AMBER_DELAY_MS);
            *port |= (1 << redPin);
            *port &= ~(1 << greenPin);
            Delay::wait(AMBER_DELAY_MS);
            return;
    }

    if (durationMs > 0) {
        Delay::wait(durationMs);
        *port &= ~(1 << greenPin);
        *port &= ~(1 << redPin);
    }
}
