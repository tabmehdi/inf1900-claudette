/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Lecture d'un bouton-poussoir avec anti-rebond.
 * Matériel : bouton-poussoir sur une broche d'entrée au choix, actif haut ou actif bas
 *            (ex. Interrupt PD2, bouton blanc PD3).
 */

#pragma once
#include <avr/io.h>

enum class ActiveLevel : uint8_t { LOW, HIGH };

class Button {
public:
    Button(volatile uint8_t* ddr, volatile uint8_t* pinRegister, uint8_t pin,
           ActiveLevel activeLevel);

    bool isPressed();
    bool isReleased();

private:
    bool isPinActive() const;

    static constexpr uint8_t DEBOUNCE_DELAY_MS = 10;

    volatile uint8_t* pinRegister;
    uint8_t pin;
    ActiveLevel activeLevel;
    bool pressed;
};
