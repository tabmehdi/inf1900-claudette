/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Lecture d'un bouton-poussoir avec anti-rebond. */

#include "Delay.hpp"
#include "Button.hpp"

Button::Button(volatile uint8_t *ddr, volatile uint8_t *pinRegister, uint8_t pin)
    : pinRegister(pinRegister), pin(pin)
{
  *ddr &= ~(1 << pin);
  pressed = (*pinRegister & (1 << pin)) != 0;
}

bool Button::isPressed()
{
  if (pressed || (*pinRegister & (1 << pin)) == 0) {
    return false;
  }

  Delay::wait(DEBOUNCE_DELAY_MS);
  if ((*pinRegister & (1 << pin)) == 0) {
    return false;
  }

  pressed = true;
  return true;
}

bool Button::isReleased()
{
  if (!pressed || (*pinRegister & (1 << pin)) != 0) {
    return false;
  }

  Delay::wait(DEBOUNCE_DELAY_MS);
  if ((*pinRegister & (1 << pin)) != 0) {
    return false;
  }

  pressed = false;
  return true;
}