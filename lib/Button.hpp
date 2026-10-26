  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des delais sur le robot.
    */

#pragma once
#include <avr/io.h>

class Button {
public:
  Button(volatile uint8_t *ddr, volatile uint8_t *pinRegister, uint8_t pin);

  bool isPressed();
  bool isReleased();

private:
  static constexpr uint8_t DEBOUNCE_DELAY_MS = 10;

  volatile uint8_t *pinRegister;
  uint8_t pin;
  bool pressed;
};