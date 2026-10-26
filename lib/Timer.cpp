/*
 * Auteur : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-23
 * Description : Permet de générer une minuterie (Timer 1) avec un prédviseur de 1024.
 * */

#include "Timer.hpp"

volatile bool isTimerDone = true;
bool Timer::isTimerChecked = false;


void Timer::startTimer(uint16_t duration) {
    static float TENTH_OF_A_SECOND = 781.25;
    // Configure le Timer1 en mode CTC avec un prescaler de 1024
    TCCR1A = 0; // Fonctionnement normal
    TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10); // Mode CTC, prescaler de 1024
    OCR1A = duration*TENTH_OF_A_SECOND; // Définit la valeur de comparaison
    TCNT1 = 0; // Réinitialise le compteur du timer
    TIMSK |= (1 << OCIE1A); // Active l'interruption de comparaison du Timer1
    isTimerDone = false; // Réinitialise le drapeau de fin de minuterie
    isTimerChecked = false; // Réinitialise le drapeau de vérification de minuterie
}

bool Timer::isDone() {
    return isTimerDone;
};

bool Timer::isChecked() {
    if (isTimerDone == true)
    {
        if (isTimerChecked == false)
        {
            isTimerChecked = true;
            return false;
        }
    }
    return isTimerChecked;
};