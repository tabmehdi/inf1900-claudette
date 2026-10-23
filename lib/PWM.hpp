  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'un PWM matériel sur le robot.
    */

#pragma once
#include <avr/io.h>

class PWM {
private:
    const int pourcentageA;
    const int pourcentageB;
public:
  /**
   * Constructeur de la classe PWM.
   *
   * @param pourcentageA Rapport du PWM en pourcentage
   * @param pourcentageB Rapport du PWM en pourcentage
   */
    PWM(int pourcentageA, int pourcentageB);
  /**
   * Modifie les paramètres d'entree du PWM.
   *
   * @param pourcentageA Rapport du PWM en pourcentage, -1 pour ne pas modifier
   * @param pourcentageB Rapport du PWM en pourcentage, -1 pour ne pas modifier
   */
    void ajusterPWM(int8_t pourcentageA = -1, int8_t pourcentageB = -1);
};

