/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Choix du départ et de l'arrivée, détection du premier poteau,
 *   puis premier tronçon.
 *   1. Départ : bouton blanc = A, Interrupt = B ; confirmation à 4 Hz pendant
 *      2 s (vert pour A, rouge pour B).
 *   2. Arrivée : bouton blanc = C, Interrupt = D ; même confirmation
 *      (vert pour C, rouge pour D).
 *   3. Prêt : DEL ambre jusqu'à un appui sur Interrupt, puis DEL éteinte et 2 s d'attente.
 *   4. Détection du poteau, puis premier tronçon (écrit pour un départ en A ;
 *      en miroir pour un départ en B).
 * Matériel : DEL PA0 (vert) et PA1 (rouge) ; distance PA2 ; Maker Line PA3-PA7 ;
 *   roue gauche PB2 (direction) et PB3 (PWM) ; roue droite PB5 (direction) et PB4 (PWM) ;
 *   Interrupt PD2 (cavalier IntEN, actif haut) ;
 *   bouton blanc PD3 (résistance vers +5 V sur le breadboard, actif bas) ;
 *   piézo PD5 (OC1A) et PD4 (masse).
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

enum class Corner : uint8_t { A, B, C, D };

// Attend un appui complet (appui puis relâchement) sur l'un des deux boutons.
// isReleased() réarme le bouton : sans lui, isPressed() ne détecterait plus d'appui.
Corner waitForChoice(Button& whiteButton, Button& interruptButton,
                     Corner whiteChoice, Corner interruptChoice)
{
    while (true) {
        if (whiteButton.isPressed()) {
            while (!whiteButton.isReleased()) {}
            return whiteChoice;
        }
        if (interruptButton.isPressed()) {
            while (!interruptButton.isReleased()) {}
            return interruptChoice;
        }
    }
}

void chooseStartAndFinish(Button& whiteButton, Button& interruptButton, Signals& signals,
                          Corner& start, Corner& finish)
{
    start = waitForChoice(whiteButton, interruptButton, Corner::A, Corner::B);
    signals.confirmChoice(start == Corner::A ? Color::GREEN : Color::RED);

    finish = waitForChoice(whiteButton, interruptButton, Corner::C, Corner::D);
    signals.confirmChoice(finish == Corner::C ? Color::GREEN : Color::RED);

    // Prêt : ambre entretenu jusqu'à un appui complet sur Interrupt.
    while (!interruptButton.isPressed()) {
        signals.showReady();
    }
    while (!interruptButton.isReleased()) {
        signals.showReady();
    }
    signals.off();
    Delay::wait(2000);
}

void detectPole(Navigator& navigator, Signals& signals)
{
    navigator.followUntil(LinePosition::LOST);   // quitter la ligne actuelle
    navigator.driveUntil();                      // jusqu'à la ligne suivante
    navigator.driveFor(200);                     // la dépasser un peu, capteur encore sur le noir
    Delay::wait(300);                            // laisser le robot s'immobiliser avant de pivoter

    ScanResult result = navigator.scanForPole();
    signals.pole(result == ScanResult::POLE_FOUND);

    navigator.turnUntil(Side::LEFT);             // revenir sur ses pas
}

void runFirstLeg(Navigator& navigator)
{
    navigator.followUntil(LinePosition::LOST);   // suivre le bras du 2e L jusqu'au bout
    navigator.driveUntil();                      // tout droit jusqu'au bras vertical du L du milieu
    navigator.driveFor(300);                     // mettre les roues sur le repère avant de pivoter
    navigator.turnUntil(Side::LEFT);             // tourner vers l'intérieur
    navigator.followUntil(LinePosition::LOST);   // suivre la ligne pour s'ajuster
    navigator.driveUntil();                      // tout droit jusqu'au L du haut
}

int main()
{
    Button whiteButton(&DDRD, &PIND, PD3, LOW);
    Button interruptButton(&DDRD, &PIND, PD2, HIGH);
    LED led(&DDRA, &PORTA, PA0, PA1);
    Sound sound(&DDRD, &PORTD, PD4);
    Wheel leftWheel(Channel::A, &DDRB, &PORTB, PB2);
    Wheel rightWheel(Channel::B, &DDRB, &PORTB, PB5);
    LineSensor lineSensor(&DDRA, &PINA, PA3);
    DistanceSensor distanceSensor(PA2);
    Navigator navigator(leftWheel, rightWheel, lineSensor, distanceSensor);
    Signals signals(led, sound);

    Corner start;
    Corner finish;
    chooseStartAndFinish(whiteButton, interruptButton, signals, start, finish);
    navigator.mirror(start == Corner::B);   // moitié gauche écrite pour un départ en A

    detectPole(navigator, signals);
    Delay::wait(500);
    runFirstLeg(navigator);

    navigator.stop();
    while (true) {}
}