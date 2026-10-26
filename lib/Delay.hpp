/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Attentes bloquantes en millisecondes avec la minuterie 2. */

#pragma once
#include <avr/io.h>

class Delay {
public:
  void delay_ms(uint16_t durationMs);
};