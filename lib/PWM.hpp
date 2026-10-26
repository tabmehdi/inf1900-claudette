  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'un PWM matériel sur le robot.
    */

#pragma once
#include <avr/io.h>

class PWM {
private:
    const char canal;
    volatile uint8_t *registerAddress;
    uint8_t speedPin;
    int pourcentage;
public:
    PWM(char canal, volatile uint8_t *registerAddress, uint8_t speedPin);
    
    void setPourcentage(int pourcentage);
};
