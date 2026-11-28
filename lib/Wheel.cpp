// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Contrôle d'une roue du robot (direction et vitesse) par le pont en H.
// Matériel : voir Wheel.hpp.

#include "Wheel.hpp"

Wheel::Wheel(Channel channel, volatile uint8_t* ddr, volatile uint8_t* port, uint8_t directionPin)
    : pwm_(channel), port_(port), directionPin_(directionPin) {
    *ddr |= (1 << directionPin);
    setDirection(Direction::FORWARD);
}


void Wheel::setDirection(Direction direction) {
    if (direction == Direction::FORWARD) {
        *port_ &= ~(1 << directionPin_);
    } else {
        *port_ |= (1 << directionPin_);
    }
}


void Wheel::setSpeed(uint8_t percent) {
    pwm_.setDutyCycle(percent);
}


void Wheel::stop() {
    pwm_.setDutyCycle(0);
}
