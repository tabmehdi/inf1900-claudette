  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des roue sur le robot.
    */

#pragma once
#include <avr/io.h>

enum class Direction { FORWARD, RIGHT, BACKWARD, LEFT, STOP };

class Roue {
private:
    volatile uint8_t *registerAddress;
    volatile uint8_t *port;
    int firstPin;
    int secondPin;
public:
    Roue(volatile uint8_t *registerAddress, volatile uint8_t *port, int firstPin, int secondPin);
    void setDirection(Direction direction);
    void setSpeed(int speed);
};
