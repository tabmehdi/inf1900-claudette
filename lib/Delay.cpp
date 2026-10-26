/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Attentes bloquantes en millisecondes et microsecondes. */

#include <util/delay.h>
#include "Delay.hpp"

void Delay::delay_ms(int duration) {
  if (duration <= 0) {
    return;
  }

  for (int elapsed = 0; elapsed < duration; ++elapsed) {
    _delay_ms(1);
  }
}

void Delay::delay_us(int duration) {
  if (duration <= 0) {
    return;
  }

  for (int elapsed = 0; elapsed < duration; ++elapsed) {
    _delay_us(1);
  }
}



