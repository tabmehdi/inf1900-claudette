/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Séquences de signaux (DEL et son) demandées par l'énoncé de l'épreuve :
 *               confirmation d'un choix, état prêt, détection de poteau,
 *               stationnement et arrivée.
 * Matériel : DEL (voir LED), piézo (voir Sound).
 */

#pragma once

#include <stdint.h>
#include "LED.hpp"
#include "Sound.hpp"
#include "Button.hpp"

class Signals {
public:
    Signals(LED& led, Sound& sound);

    void confirmChoice(Color color);
    void ready(Button& interruptButton);
    void pole(bool isPoleFound);
    void parking(Button& interrupt);
    void arrival(uint8_t poleCount);
    void failedStep(uint8_t step);
    void off();

private:
    void blink(Color color, uint16_t halfPeriodMs, uint8_t count);

    LED& led;
    Sound& sound;
};
