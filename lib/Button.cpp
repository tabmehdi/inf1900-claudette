/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Lecture d'un bouton-poussoir avec anti-rebond.
 * Matériel : voir Button.hpp.
 */

#include "Delay.hpp"
#include "Button.hpp"

Button::Button(volatile uint8_t* ddr, volatile uint8_t* pinRegister, uint8_t pin,
               ActiveLevel activeLevel)
    : pinRegister(pinRegister), pin(pin), activeLevel(activeLevel) {
    *ddr &= ~(1 << pin);
    const bool pinIsHigh = (*pinRegister & (1 << pin)) != 0;
    pressed = (pinIsHigh && activeLevel == HIGH) ||
              (!pinIsHigh && activeLevel == LOW);
}

bool Button::isPressed() {
    const bool pinIsHigh = (*pinRegister & (1 << pin)) != 0;
    const bool pinIsActive = (pinIsHigh && activeLevel == HIGH) ||
                             (!pinIsHigh && activeLevel == LOW);
    if (pressed || !pinIsActive) {
        return false;
    }

    Delay::wait(DEBOUNCE_DELAY_MS);
    const bool pinIsHighAfterDebounce = (*pinRegister & (1 << pin)) != 0;
    const bool pinIsActiveAfterDebounce =
        (pinIsHighAfterDebounce && activeLevel == HIGH) ||
        (!pinIsHighAfterDebounce && activeLevel == LOW);
    if (!pinIsActiveAfterDebounce) {
        return false;
    }

    pressed = true;
    return true;
}

bool Button::isReleased() {
    const bool pinIsHigh = (*pinRegister & (1 << pin)) != 0;
    const bool pinIsActive = (pinIsHigh && activeLevel == HIGH) ||
                             (!pinIsHigh && activeLevel == LOW);
    if (!pressed || pinIsActive) {
        return false;
    }

    Delay::wait(DEBOUNCE_DELAY_MS);
    const bool pinIsHighAfterDebounce = (*pinRegister & (1 << pin)) != 0;
    const bool pinIsActiveAfterDebounce =
        (pinIsHighAfterDebounce && activeLevel == HIGH) ||
        (!pinIsHighAfterDebounce && activeLevel == LOW);
    if (pinIsActiveAfterDebounce) {
        return false;
    }

    pressed = false;
    return true;
}
