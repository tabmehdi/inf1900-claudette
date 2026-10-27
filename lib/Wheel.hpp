/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Contrôle d'une roue du robot (direction et vitesse) par le pont en H. */

#pragma once
#include <avr/io.h>
#include "PWM.hpp"

enum class Direction { FORWARD, BACKWARD };

class Wheel {
public:
  Wheel(Channel channel, volatile uint8_t *ddr, volatile uint8_t *port, uint8_t directionPin);

  void setDirection(Direction direction);
  void setSpeed(uint8_t percent);
  void stop();

private:
  PWM pwm;
  volatile uint8_t *port;
  uint8_t directionPin;
};
