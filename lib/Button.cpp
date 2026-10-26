  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des delais sur le robot.
    */

#define F_CPU 8000000UL
#include <util/delay.h>
#include "Button.hpp"

Button::Button(volatile uint8_t &directionReg, volatile uint8_t &inputReg, uint8_t mask):
    directionRegister(&directionReg),
    inputRegister(&inputReg),
    mask(mask),
    pressed(false)
{
    *directionRegister &= ~mask;
    pressed = (*inputRegister & mask) != 0;
}

bool Button::isPressed()
{
    const bool currentState = (*inputRegister & mask) != 0;
    if (!currentState || pressed) {
        return false;
    }
    _delay_ms(DEBOUNCE_DELAY_MS);
    if ((*inputRegister & mask) == 0) {
        return false;
    }

    pressed = true;
    return true;
}

bool Button::isReleased()
{
    const bool currentState = (*inputRegister & mask) != 0;
    if (currentState || !pressed) {
        return false;
    }

    _delay_ms(DEBOUNCE_DELAY_MS);
    if ((*inputRegister & mask) != 0) {
        return false;
    }

    pressed = false;
    return true;
}
