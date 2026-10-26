  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des delais sur le robot.
    */

#pragma once
#include <avr/io.h>

class Button {
private:
  static constexpr uint8_t DEBOUNCE_DELAY_MS = 10;
  volatile uint8_t *directionRegister;
  volatile uint8_t *inputRegister;
  uint8_t mask;
  bool pressed;

public:
    Button(volatile uint8_t &directionReg, volatile uint8_t &inputReg, uint8_t mask);

    bool isPressed();
    bool isReleased();
};