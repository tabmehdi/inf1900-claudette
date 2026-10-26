/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Permet de générer une minuterie (Timer 1) avec un prédviseur de 1024.
 * */


#include "Timer.hpp"

void Timer::startTimer() {
    uint8_t oldSREG = SREG;
    cli();

    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    TIMSK1 = 0;

    // Timer1 normal mode, prescaler 1024
    TCCR1B = (1 << CS12) | (1 << CS10);

    SREG = oldSREG;
}

uint16_t Timer::getTime() {
    uint8_t oldSREG = SREG;
    cli();

    uint16_t ticks = TCNT1;

    SREG = oldSREG;

    // Conversion des ticks en millisecondes
    return ((uint32_t)ticks * 128) / 1000;
}

void Timer::stopTimer() {
    TCCR1B = 0;
}
