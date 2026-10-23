  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des roue sur le robot.
    */

#define F_CPU 8000000UL
#include <util/delay.h>
#include "Roue.hpp"
#include "PWM.hpp"

Roue::Roue(volatile uint8_t *registerAddress, volatile uint8_t *port, int firstPin, int secondPin): 
    registerAddress(registerAddress), 
    port(port), 
    firstPin(firstPin), 
    secondPin(secondPin)
    {
    *registerAddress |= (1 << firstPin) | (1 << secondPin);
}
void Roue::setSpeed(int speed) {
    PWM pwm(speed, speed);
}
void Roue::setDirection(Direction direction) {
    switch (direction) {
        case Direction::FORWARD:
            *port = (1 << firstPin) & ~(1 << secondPin);
            break;
        case Direction::BACKWARD:
            *port = (1 << secondPin) & ~(1 << firstPin);
            break;

        case Direction::RIGHT:
            *port = (1 << firstPin) & ~(1 << secondPin);
            break;

        case Direction::LEFT:
            *port = (1 << secondPin) & ~(1 << firstPin);
            break;

        case Direction::STOP:
            *port &= ~((1 << firstPin) | (1 << secondPin));
            break;
        default:
            break;
    }
}
