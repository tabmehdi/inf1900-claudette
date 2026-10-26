/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Contrôle d'une roue du robot (direction et vitesse) par le pont en H. */

#include "Roue.hpp"

Roue::Roue(Channel channel, volatile uint8_t *ddr, volatile uint8_t *port, uint8_t directionPin)
    : pwm(channel), port(port), directionPin(directionPin)
{
  *ddr |= (1 << directionPin);
  setDirection(Direction::FORWARD);
}

void Roue::setDirection(Direction direction)
{
  if (direction == Direction::FORWARD) {
    *port &= ~(1 << directionPin);
  } else {
    *port |= (1 << directionPin);
  }
}

void Roue::setSpeed(uint8_t percent)
{
  pwm.setDutyCycle(percent);
}

void Roue::stop()
{
  pwm.setDutyCycle(0);
}
