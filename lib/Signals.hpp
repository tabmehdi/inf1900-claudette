/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Signaux envoyés à l'évaluateur par la DEL et le piézo :
 *               confirmation d'un choix, état prêt, résultat d'une détection
 *               de poteau (séquences de l'énoncé) et code d'erreur des tests.
 * Matériel : DEL (voir LED), piézo (voir Sound).
 */

#pragma once

#include <stdint.h>
#include "LED.hpp"
#include "Sound.hpp"

class Signals {
public:
    Signals(LED& led, Sound& sound);
    void confirmChoice(Color color);
    void showReady();
    void pole(bool isPoleFound);
    void failedStep(uint8_t step);
    void off();

private:
    void blink(Color color, uint16_t halfPeriodMs, uint8_t count);

    LED& led;
    Sound& sound;
};