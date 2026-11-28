// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Lecture d'un bouton-poussoir avec anti-rebond.
// Matériel : voir Button.hpp.

#include "Delay.hpp"
#include "Button.hpp"

Button::Button(volatile uint8_t* ddr, volatile uint8_t* pinRegister, uint8_t pin,
               ActiveLevel activeLevel)
    : pinRegister_(pinRegister), pin_(pin), activeLevel_(activeLevel) {
    *ddr &= ~(1 << pin);
    isPressed_ = isPinActive();
}


bool Button::isPressed() {
    if (isPressed_ || !isPinActive()) {
        return false;
    }

    // Anti-rebond : l'appui n'est accepté que s'il dure encore après le délai.
    Delay::wait(DEBOUNCE_DELAY_MS);
    if (!isPinActive()) {
        return false;
    }

    isPressed_ = true;
    return true;
}


bool Button::isReleased() {
    if (!isPressed_ || isPinActive()) {
        return false;
    }

    // Anti-rebond : le relâchement n'est accepté que s'il dure encore après le délai.
    Delay::wait(DEBOUNCE_DELAY_MS);
    if (isPinActive()) {
        return false;
    }

    isPressed_ = false;
    return true;
}


bool Button::isPinActive() const {
    // Vrai si la broche est au niveau qui signifie « appuyé » :
    // haut pour un bouton actif haut, bas pour un bouton actif bas.
    bool isPinHigh = (*pinRegister_ & (1 << pin_)) != 0;
    return isPinHigh == (activeLevel_ == ActiveLevel::HIGH);
}
