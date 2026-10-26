  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'une LED à deux couleurs (rouge et verte) sur le robot.
    */

#pragma once
#include <avr/io.h>

enum class Color { NONE, RED, GREEN, AMBER };

class LED {
private:
  static constexpr int AMBER_DELAY_MS = 5;
  volatile uint8_t *registerAddress;
  volatile uint8_t *port;
  int firstPin;
  int secondPin;
  int duration;
  Color color;

public:
  /**
   * Constructeur de la classe LED. Initialisera les registres et les pins de la LED.
   *
  * @param registerAddress Registre de la LED (ex: DDRX)
   * @param port Port de la LED (ex: PORTX)
   * @param firstPin Premier pin de la LED 
   * @param secondPin Deuxième pin de la LED.
   */
  LED(volatile uint8_t *registerAddress, volatile uint8_t *port, int firstPin, int secondPin);

  /**
  * Affiche une couleur sur la LED pendant une durée donnée.
  *
  * @param color Couleur à afficher.
  * @param duration Durée d'affichage en millisecondes. Si non spécifiée, la LED s'allume indéfiniment.
  */
  void setLEDcolor(Color color, int duration = 0);
};  