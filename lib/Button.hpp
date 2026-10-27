/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Lecture d'un bouton-poussoir avec anti-rebond. */

#pragma once
#include <avr/io.h>

enum ActiveLevel { LOW, HIGH };

class Button {
public:
  Button(volatile uint8_t *ddr, volatile uint8_t *pinRegister, uint8_t pin,
         ActiveLevel activeLevel);

  bool isPressed();
  bool isReleased();

private:
  static constexpr uint8_t DEBOUNCE_DELAY_MS = 10;

  volatile uint8_t *pinRegister;
  uint8_t pin;
  ActiveLevel activeLevel;
  bool pressed;
};