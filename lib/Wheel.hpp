/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Contrôle d'une roue du robot (direction et vitesse) par le pont en H.
 * Matériel : pont en H : direction sur une broche de sortie au choix (ex. PB2, PB5),
 *            vitesse sur OC0A (PB3) ou OC0B (PB4).
 */

#pragma once
#include <avr/io.h>
#include "PWM.hpp"

enum class Direction : uint8_t { FORWARD, BACKWARD };

class Wheel {
public:
    Wheel(Channel channel, volatile uint8_t* ddr, volatile uint8_t* port, uint8_t directionPin);

    void setDirection(Direction direction);
    void setSpeed(uint8_t percent);
    void stop();

private:
    PWM pwm;
    volatile uint8_t* port;
    uint8_t directionPin;
};
