  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des delais sur le robot.
    */

#define F_CPU 8000000UL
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



