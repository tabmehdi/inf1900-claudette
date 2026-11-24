/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-23
 * Description : Signaux envoyés à l'évaluateur par la DEL et le piézo :
 *               résultat d'une détection de poteau (séquence de l'énoncé)
 *               et code d'erreur pendant les tests.
 * Matériel : DEL (voir LED), piézo (voir Sound).
 */

#pragma once

#include <stdint.h>
#include "LED.hpp"
#include "Sound.hpp"

class Signals {
public:
    Signals(LED& led, Sound& sound);
    void pole(bool isPoleFound);
    void failedStep(uint8_t step);
    void ready();
    void off();

private:
    void blink(Color color, uint16_t halfPeriodMs, uint8_t count);
    void playBeeps(Note note);

    LED& led;
    Sound& sound;
};