  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des roue sur le robot.
    */

#define F_CPU 8000000UL
#include "Roue.hpp"

Roue::Roue(char canal, volatile uint8_t *registerAddress, volatile uint8_t *port, uint8_t directionPin, uint8_t speedPin):
    PWM(canal, registerAddress, speedPin),
    port(port),
    directionPin(directionPin),
    direction(Direction::STOP)
{
    *registerAddress |= (1 << directionPin);
    *port &= ~(1 << directionPin);
}

void Roue::setSpeed(Direction direction, int vitesse) {
    this->direction = direction;

    if (vitesse >= 0 && vitesse <= 100) {
        setPourcentage(vitesse);
    }

    switch (direction) {
        case Direction::FORWARD:
            *port &= ~(1 << directionPin);
            break;
        case Direction::BACKWARD:
            *port |= (1 << directionPin);
            break;
        case Direction::STOP:
            setPourcentage(0);
            break;
    }
}
