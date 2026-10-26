/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Permet de générer une minuterie (Timer 1) avec un prredviseur de 1024.
 * */

#pragma once
#define F_CPU 8000000UL
#include <avr/io.h>
#include <avr/interrupt.h>

class Timer {
private:
    static volatile bool isTimerChecked;

public:
    static void startTimer(uint16_t duration);
    static bool isDone();
    static bool isChecked();
};