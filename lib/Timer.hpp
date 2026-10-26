/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Permet de générer une minuterie (Timer 1) avec un prredviseur de 1024.
 * */


#pragma once

#include <avr/io.h>
#include <avr/interrupt.h>

class Timer {
public:
    static void startTimer();
    static uint16_t getTime();
    static void stopTimer();
};
