/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Contrôle d'une roue du robot (direction et vitesse) par le pont en H.
 * Matériel : voir Wheel.hpp.
 */

#include "Wheel.hpp"

Wheel::Wheel(Channel channel, volatile uint8_t* ddr, volatile uint8_t* port, uint8_t directionPin)
    : pwm(channel), port(port), directionPin(directionPin) {
    *ddr |= (1 << directionPin);
    setDirection(Direction::FORWARD);
}

void Wheel::setDirection(Direction direction) {
    if (direction == Direction::FORWARD) {
        *port &= ~(1 << directionPin);
    } else {
        *port |= (1 << directionPin);
    }
}

void Wheel::setSpeed(uint8_t percent) {
    pwm.setDutyCycle(percent);
}

void Wheel::stop() {
    pwm.setDutyCycle(0);
}
