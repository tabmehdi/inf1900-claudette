  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des roue sur le robot.
    */

#pragma once
#include <avr/io.h>
#include "PWM.hpp"

enum class Direction { FORWARD, BACKWARD, STOP };

class Roue : public PWM {
private:
    volatile uint8_t *port;
    uint8_t directionPin;
    Direction direction;
public:
    Roue(char canal, volatile uint8_t *registerAddress, volatile uint8_t *port, uint8_t directionPin, uint8_t speedPin);
    void setSpeed(Direction direction, int vitesse = -1);
};
