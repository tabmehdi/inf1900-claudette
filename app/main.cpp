/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-23
 * Description : Test de la détection de poteau suivie du premier tronçon.
 * Matériel : DEL PA0-PA1 ; distance PA2 ; Maker Line PA3-PA7 ;
 *   roue gauche PB2 (direction) et PB3 (PWM) ; roue droite PB5 (direction) et PB4 (PWM) ;
 *   Interrupt PD2 (cavalier IntEN) ; piézo PD5 (OC1A) et PD4 (masse).
 */

#include <avr/io.h>
#include "Button.hpp"
#include "LED.hpp"
#include "Sound.hpp"
#include "Wheel.hpp"
#include "Delay.hpp"
#include "LineSensor.hpp"
#include "DistanceSensor.hpp"
#include "Navigator.hpp"
#include "Signals.hpp"

void detectPole(Navigator& navigator, Signals& signals)
{
    navigator.followLineUntil(LinePosition::LOST);
    navigator.driveUntilLine();
    navigator.driveFor(200);
    Delay::wait(500);

    ScanResult result = navigator.scanForPole(Side::RIGHT);
    signals.pole(result == ScanResult::POLE_FOUND);

    navigator.turnUntilLine(Side::LEFT);
}

void runFirstLeg(Navigator& navigator)
{
    navigator.followLineUntil(LinePosition::LOST);
    navigator.driveUntilLine();
    Delay::wait(500);
    navigator.turnFor(Side::LEFT, 1500);            //CALIBRATION
    Delay::wait(500);
    navigator.driveFor(500);
    navigator.driveUntilLine();
}

int main()
{
    Button interruptButton(&DDRD, &PIND, PD2, ActiveLevel::HIGH);
    LED led(&DDRA, &PORTA, PA0, PA1);
    Sound sound(&DDRD, &PORTD, PD4);
    Wheel leftWheel(Channel::A, &DDRB, &PORTB, PB2);
    Wheel rightWheel(Channel::B, &DDRB, &PORTB, PB5);
    LineSensor lineSensor(&DDRA, &PINA, PA3);
    DistanceSensor distanceSensor(PA2);
    Navigator navigator(leftWheel, rightWheel, lineSensor, distanceSensor);
    Signals signals(led, sound);

    while (true) {
        signals.ready();
        while (!interruptButton.isPressed()) {}
        while (interruptButton.isPressed()) {}
        signals.off();
        Delay::wait(500);

        detectPole(navigator, signals);

        Delay::wait(500);
        runFirstLeg(navigator);
    }
}