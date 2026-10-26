/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Attentes bloquantes en millisecondes et microsecondes. */

#pragma once

class Delay {
public:
    void delay_ms(int duration);
    void delay_us(int duration);
};