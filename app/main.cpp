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

// Ajustement : amène le robot à sa position de balayage, depuis la ligne où il se trouve.
void approachScanPosition(Navigator& navigator)
{
    navigator.followUntil(LinePosition::LOST);   // quitter la ligne actuelle
    Delay::wait(500);
    navigator.driveUntil();                      // jusqu'à la ligne suivante
    Delay::wait(500);
    navigator.driveFor(800);                     // avancer jusqu'à la position de balayage (à calibrer)
    Delay::wait(500);                            // laisser le robot s'immobiliser avant de pivoter
    navigator.turnFor(Side::RIGHT, 500);         // commencer le balayage plus près du point vert
}

// Routine de détection : balaye vers le point vert, signale le résultat,
// puis revient sur ses pas.
void detectPole(Navigator& navigator, Signals& signals)
{
    ScanResult result = navigator.scanForPole();
    bool isPoleFound = (result == ScanResult::POLE_FOUND);

    if (!isPoleFound) {
        navigator.turnFor(Side::LEFT, 900);      // revenir face au point vert avant le signal (à calibrer)
    }
    signals.pole(isPoleFound);

    navigator.turnUntil(Side::LEFT, LinePosition::SLIGHT_RIGHT);             // revenir sur ses pas
}

void runFirstLeg(Navigator& navigator)
{
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT); // suivre en gardant la ligne à droite (marge d'un capteur), jusqu'au bout
    Delay::wait(500); 
    navigator.turnFor(Side::LEFT, 450); 
    Delay::wait(500); 
    navigator.driveUntil(); 
    Delay::wait(500);                                                      // sauter jusqu'au L suivant
    navigator.followUntil(LinePosition::SLIGHT_LEFT);
    Delay::wait(500);      
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);   // suivre en gardant la ligne à gauche, jusqu'à 5 capteurs
    Delay::wait(500); 
}

void runSecondLeg(Navigator& navigator)
{
    navigator.turnFor(Side::RIGHT, 450); 
    Delay::wait(500); 
    navigator.driveUntil();
    Delay::wait(500);     
    navigator.followUntil(LinePosition::SLIGHT_RIGHT);
    Delay::wait(500);                                                      // sauter jusqu'au L suivant
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);   // suivre en gardant la ligne à gauche, jusqu'à 5 capteurs
    Delay::wait(500); 
    navigator.driveUntil();
    Delay::wait(500);
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
    Delay::wait(500); 
    navigator.driveFor(500);
    Delay::wait(500); 
    navigator.turnFor(Side::RIGHT, 500);
}

void enterParking(Navigator& navigator, LineSensor& lineSensor)
{
    navigator.driveUntil(LinePosition::LOST);
    Delay::wait(500);
    navigator.driveUntil(); // avancer jusqu'a atteindre l'arête du carré
    Delay::wait(500);
    navigator.driveFor(1100); // se retirer de la ligne.
    Delay::wait(500);

    // Si un capteur touche déjà la ligne à suivre, ne pas tourner:
    // turnUntil attendrait LOST et nous sortirait de la ligne.
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(Side::RIGHT);
        Delay::wait(500);
    }

    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT); // suivre jusqu'a l'arête opposée
    Delay::wait(500);
    navigator.turnFor(Side::LEFT, 1300); // CALIBRER.
    Delay::wait(500);
    navigator.driveFor(1600); // CALIBRER.
}

void exitParking(Navigator& navigator, LineSensor& lineSensor, Corner startCorner, Corner finishCorner)
{
    bool isStraightPath = (startCorner == Corner::A && finishCorner == Corner::D)
                       || (startCorner == Corner::B && finishCorner == Corner::C);

    navigator.driveUntil();                                                    // avancer jusqu'à la ligne
    Delay::wait(500);
    navigator.driveFor(1100);                                               // avancer dans le coin (à calibrer)
    Delay::wait(500);
    navigator.turnUntil(Side::RIGHT);

    if (isStraightPath)
    {
        uint8_t targetCorners = 2;
        for (uint8_t cornerCount = 0; cornerCount < targetCorners; cornerCount++)
        {
            navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT); // ligne gardée à gauche
            Delay::wait(500);
            navigator.driveFor(1100);                                           // dépasser le coin (à calibrer)
            Delay::wait(500);

            // Si un capteur touche déjà la ligne, ne pas tourner :
            // turnUntil attendrait LOST et nous sortirait de la ligne.
            if (lineSensor.getPosition() == LinePosition::LOST)
            {
                navigator.turnUntil(Side::RIGHT, LinePosition::SLIGHT_LEFT);      // revenir sur la ligne, qui finit à gauche
                Delay::wait(500);
            }
        }
        navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
        Delay::wait(500);
    }
    else
    {
        navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);  // suivre, ligne gardée à gauche, jusqu'au bout
        Delay::wait(500);
        navigator.driveFor(1100);                                              // dépasser le bout de la ligne (à calibrer)
        Delay::wait(500);
        navigator.turnUntil(Side::LEFT, LinePosition::CENTER);                 // demi-tour jusqu'à retrouver la même ligne
        Delay::wait(500);
        navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT); // la suivre dans l'autre sens
        Delay::wait(500);
    }

    // Fin : traverser jusqu'au L, puis le suivre.
    // On tourne toujours à droite pour prendre la bonne branche du L ;
    // après la diagonale (L symétrique), la ligne est gardée à gauche.
    LinePosition endPlacement = isStraightPath ? LinePosition::SLIGHT_RIGHT : LinePosition::SLIGHT_LEFT;
    Side turnSide = isStraightPath ? Side::RIGHT : Side::LEFT;

    navigator.driveUntil();
    Delay::wait(500);

    navigator.driveFor(600);
    Delay::wait(500);
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(turnSide, endPlacement);
        Delay::wait(500);
    }
    navigator.followUntil(LinePosition::LOST, endPlacement);
    Delay::wait(500);

    
}

void transfer(Navigator& navigator, LineSensor& lineSensor)
{
    // Entrer dans le carré du milieu (y = 17, vers l'est).
    navigator.driveUntil(LinePosition::LOST);                                  // quitter la ligne actuelle
    Delay::wait(500);
    navigator.driveUntil();                                                    // toucher le carré
    Delay::wait(500);
    navigator.driveFor(600);                                                   // entrer dans le carré (à calibrer)
    Delay::wait(500);

    // Si un capteur touche déjà le côté du bas, ne pas tourner :
    // turnUntil attendrait LOST et nous sortirait de la ligne.
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(Side::RIGHT, LinePosition::SLIGHT_RIGHT);          // rattraper le côté du bas, ligne à droite
        Delay::wait(500);
    }

    // Suivre l'intérieur du carré (ligne à droite) et tourner à gauche à 2 coins :
    // est -> nord -> ouest.
    uint8_t targetCorners = 2;
    for (uint8_t cornerCount = 0; cornerCount < targetCorners; cornerCount++)
    {
        navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT); // ligne gardée à droite
        Delay::wait(500);
        navigator.driveFor(1100);                                               // avancer dans le coin (à calibrer)
        Delay::wait(500);

        if (lineSensor.getPosition() == LinePosition::LOST)
        {
            navigator.turnUntil(Side::LEFT, LinePosition::SLIGHT_RIGHT);       // tourner vers le côté suivant, ligne à droite
            Delay::wait(500);
        }
    }

    // Côté du haut (vers l'ouest), puis tout droit jusqu'au L (y = 31).
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);
    Delay::wait(500);
    navigator.driveUntil();                                                    // jusqu'au L
    Delay::wait(500);
    navigator.driveFor(600);                                                   // avancer sur le L (à calibrer)
    Delay::wait(500);

    // Si un capteur touche déjà le L, ne pas tourner.
    // Sinon, le bras est au nord (à droite) : pivoter à droite jusqu'à l'avoir à gauche.
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(Side::LEFT, LinePosition::SLIGHT_LEFT);
        Delay::wait(500);
    }
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);  // suivre le L, ligne à gauche
    Delay::wait(500);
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

    navigator.setSpeed(60);
    navigator.setPivotSpeed(50);

    approachScanPosition(navigator);
    Delay::wait(500);

    detectPole(navigator, signals);
    Delay::wait(500);

    runFirstLeg(navigator);
    Delay::wait(500);

    transfer(navigator, lineSensor);
    Delay::wait(500);

    runSecondLeg(navigator);
    Delay::wait(500);

    navigator.mirror(!navigator.getMirrored());
    
    detectPole(navigator, signals);
    Delay::wait(500);

    runFirstLeg(navigator);
    Delay::wait(500);

    enterParking(navigator, lineSensor);
    Delay::wait(500);

    signals.parking(interruptButton);

    navigator.mirror(!navigator.getMirrored());

    exitParking(navigator, lineSensor, start, finish);
    Delay::wait(500);

    navigator.mirror(finish == Corner::D);

    runSecondLeg(navigator);
    Delay::wait(500);

    navigator.mirror(!navigator.getMirrored());

    detectPole(navigator, signals);
    Delay::wait(500);

    runFirstLeg(navigator);
    Delay::wait(500);

    transfer(navigator, lineSensor);
    Delay::wait(500);

    runSecondLeg(navigator);
    Delay::wait(500);

    navigator.mirror(!navigator.getMirrored());

    detectPole(navigator, signals);
    Delay::wait(500);

    navigator.stop();
    while (true) {}
}