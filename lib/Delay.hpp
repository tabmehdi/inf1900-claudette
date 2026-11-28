/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Attentes bloquantes en millisecondes avec la minuterie 2.
 * Matériel : aucune broche ; minuterie 2.
 */

#pragma once
#include <avr/io.h>

class Delay {
public:
    static void wait(uint16_t durationMs);
};
