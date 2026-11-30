// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-28
// Description : Programme du robot pour l'épreuve finale : crée les objets
//               matériels, puis lance le parcours (voir Course).
// Matériel : DEL PA0 (vert) et PA1 (rouge) ; distance PA2 ; Maker Line PA3-PA7 ;
//            roue gauche PB2 (direction) et PB3 (PWM) ;
//            roue droite PB5 (direction) et PB4 (PWM) ;
//            Interrupt PD2 (cavalier IntEN, actif haut) ;
//            bouton blanc PD3 (résistance vers +5 V sur le breadboard, actif bas) ;
//            piézo PD5 (OC1A) et PD4 (masse).

#include <avr/io.h>
#include "Button.hpp"
#include "LED.hpp"
#include "Sound.hpp"
#include "Wheel.hpp"
#include "LineSensor.hpp"
#include "DistanceSensor.hpp"
#include "Navigator.hpp"
#include "Signals.hpp"
#include "Course.hpp"

int main() {
    Wheel leftWheel(Channel::A, &DDRB, &PORTB, PB2);
    Wheel rightWheel(Channel::B, &DDRB, &PORTB, PB5);
    LineSensor lineSensor(&DDRA, &PINA, PA3);
    DistanceSensor distanceSensor(PA2);

    Navigator navigator(leftWheel, rightWheel, lineSensor, distanceSensor);

    LED led(&DDRA, &PORTA, PA0, PA1);
    Sound sound(&DDRD, &PORTD, PD4);

    Signals signals(led, sound);

    Button whiteButton(&DDRD, &PIND, PD3, ActiveLevel::LOW);
    Button interruptButton(&DDRD, &PIND, PD2, ActiveLevel::HIGH);

    Course course(navigator, signals, whiteButton, interruptButton);

    course.run(); // remettre les course method a private

}
