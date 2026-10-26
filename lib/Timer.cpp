
/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Minuterie Timer1 en mode CTC avec un prediviseur de 1024.
 */

#include "Timer.hpp"
#include <avr/io.h>

namespace {
    bool timerRunning = false;
}

//duration en ticks et non en secondes. Pour un prediviseur de 1024, 1 tick = 128us. Donc pour 1 seconde, duration = 7812 ticks.
bool Timer::startTimer(uint16_t duration) {
    if (duration == 0)
        return false;

    TCCR1B = 0;
    TCCR1A = 0;
    TCCR1C = 0;

    TCNT1 = 0;
    OCR1A = duration - 1;

    TIMSK1 &= ~(1 << OCIE1A);
    TIFR1 = (1 << OCF1A);

    timerRunning = true;

    TCCR1B = (1 << WGM12)
           | (1 << CS12)
           | (1 << CS10);

    return true;
}

bool Timer::hasReachedTarget() {
    return (TIFR1 & (1 << OCF1A)) != 0;
}

bool Timer::isDone() {
    if (!timerRunning)
        return false;

    if (hasReachedTarget()) {
        stopTimer();
        return true;
    }

    return false;
}

void Timer::stopTimer() {
    TCCR1B = 0;
    timerRunning = false;
}
