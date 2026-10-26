
/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Minuterie Timer1 en mode CTC avec un prediviseur de 1024.
 */

#pragma once

#include <stdint.h>

class Timer {
public:
    static bool startTimer(uint16_t duration);
    static bool isDone();
    static void stopTimer();

private:
    static bool hasReachedTarget();
};
