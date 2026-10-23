  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des roue sur le robot.
    */

#pragma once
#include <avr/io.h>

enum class Direction { FORWARD, RIGHT, BACKWARD, LEFT, NONE };

class Roue {
private:
    const int speed;
    volatile uint8_t *registerAddress;
    volatile uint8_t *port;
    int firstPin;
    int secondPin;
    Direction direction;
public:
    Roue(volatile uint8_t *registerAddress, volatile uint8_t *port, int firstPin, int secondPin, int speed);
    void setDirection(Direction direction);
    void setSpeed(int speed);
};
