/*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion d'un PWM matériel sur le robot.
    */

#define F_CPU 8000000UL
#include <util/delay.h>
#include "PWM.hpp"

PWM::PWM(int pourcentageA, int pourcentageB) : 
    pourcentageA(pourcentageA), 
    pourcentageB(pourcentageB) 
    {
    ajusterPWM(pourcentageA, pourcentageB);
}
void PWM::ajusterPWM(int8_t pourcentageA, int8_t pourcentageB) {
    if (pourcentageA != -1) {
        OCR1A = (pourcentageA * 255) / 100;
    }
    if (pourcentageB != -1) {
        OCR1B = (pourcentageB * 255) / 100;
    }

    TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM10);
    TCCR1B = (1 << CS11);
    TCCR1C = 0;
}


