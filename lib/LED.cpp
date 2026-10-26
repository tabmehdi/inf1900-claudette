  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'une LED à deux couleurs (rouge et verte) sur le robot.
    */

#define F_CPU 8000000UL
#include "LED.hpp"
#include "Delay.hpp"


LED::LED(volatile uint8_t *registerAddress, volatile uint8_t *port, int firstPin, int secondPin): 
    registerAddress(registerAddress), 
    port(port), 
    firstPin(firstPin), 
    secondPin(secondPin)
    {
    *registerAddress |= (1 << firstPin) | (1 << secondPin);
}

void LED::setLEDcolor(Color color, int duration) {
  Delay delay;

  switch (color) {
    case Color::NONE:
      *port &= ~((1 << firstPin) | (1 << secondPin));
      break;

    case Color::GREEN:
      *port = (1 << firstPin) & ~(1 << secondPin);
      break;

    case Color::RED:
      *port = (1 << secondPin) & ~(1 << firstPin);
      break;

    case Color::AMBER: // Fix pour ajouter duration
      *port = (1 << firstPin) & ~(1 << secondPin);
      delay.delay_ms(AMBER_DELAY_MS);
      *port = (1 << secondPin) & ~(1 << firstPin);
      delay.delay_ms(AMBER_DELAY_MS);
      *port &= ~((1 << firstPin) | (1 << secondPin));
      break;
  }

  if (duration > 0) {
    delay.delay_ms(duration);
    *port &= ~((1 << firstPin) | (1 << secondPin));
  }
}
