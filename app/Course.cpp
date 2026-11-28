/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-28
 * Description : Implémentation de Course (voir Course.hpp).
 */

#include "Course.hpp"
#include "Delay.hpp"

Course::Course(Navigator& navigator, Signals& signals, LineSensor& lineSensor,
               Button& whiteButton, Button& interruptButton)
    : navigator(navigator), signals(signals), lineSensor(lineSensor),
      whiteButton(whiteButton), interruptButton(interruptButton),
      start(Corner::A), finish(Corner::C), poleCount(0)
{
}

void Course::run()
{
    start = chooseCorner(Corner::A, Corner::B);
    finish = chooseCorner(Corner::C, Corner::D);
    signals.ready(interruptButton);
    navigator.mirror(start == Corner::B);   // moitié gauche écrite pour un départ en A

    // Poteau 1
    approachScanPosition();
    Delay::wait(500);

    detectPole();
    Delay::wait(500);

    // Vers le milieu
    runFirstLeg();
    Delay::wait(500);

    // Traverser vers l'autre côté de la table
    transfer();
    Delay::wait(500);

    // Vers le coin
    runSecondLeg();
    Delay::wait(500);

    // Inverser le miroir pour que le retour soit opposé à l'aller
    navigator.mirror(!navigator.getMirrored());

    // Poteau 2
    detectPole();
    Delay::wait(500);

    // Vers le milieu
    runFirstLeg();
    Delay::wait(500);

    // Stationnement : entrer entre les marqueurs, puis signaler
    enterParking();
    Delay::wait(500);

    signals.parking(interruptButton);

    // Annuler l'inversion du miroir faite avant le poteau 2
    navigator.mirror(!navigator.getMirrored());

    // Sortir du stationnement vers le coin opposé au coin d'arrivée choisi
    exitParking();
    Delay::wait(500);

    // Le miroir dépend maintenant du coin d'arrivée (tronçons écrits pour une arrivée en C)
    navigator.mirror(finish == Corner::D);

    // Vers le coin du poteau 3
    runSecondLeg();
    Delay::wait(500);

    // Inverser le miroir pour que le retour soit opposé à l'aller
    navigator.mirror(!navigator.getMirrored());

    // Poteau 3
    detectPole();
    Delay::wait(500);

    // Vers le milieu
    runFirstLeg();
    Delay::wait(500);

    // Traverser vers l'autre côté de la table
    transfer();
    Delay::wait(500);

    // Vers le coin
    runSecondLeg();
    Delay::wait(500);

    // Annuler l'inversion du miroir faite avant le poteau 3
    navigator.mirror(!navigator.getMirrored());

    // Poteau 4
    detectPole();
    Delay::wait(500);

    // Arrivée
    navigator.stop();
    signals.arrival(poleCount);   // ne rend jamais la main
}

// Attend un appui complet (appui puis relâchement) sur l'un des deux boutons,
// confirme le choix (vert pour le bouton blanc, rouge pour Interrupt)
// et retourne le coin choisi.
// isReleased() réarme le bouton : sans lui, isPressed() ne détecterait plus d'appui.
Corner Course::chooseCorner(Corner whiteChoice, Corner interruptChoice)
{
    while (true) {
        if (whiteButton.isPressed()) {
            while (!whiteButton.isReleased()) {}
            signals.confirmChoice(Color::GREEN);
            return whiteChoice;
        }
        if (interruptButton.isPressed()) {
            while (!interruptButton.isReleased()) {}
            signals.confirmChoice(Color::RED);
            return interruptChoice;
        }
    }
}

// Ajustement : amène le robot à sa position de balayage, depuis la ligne où il se trouve.
void Course::approachScanPosition()
{
    navigator.followUntil(LinePosition::LOST);   // quitter la ligne actuelle
    Delay::wait(500);
    navigator.driveUntil();                      // jusqu'à la ligne suivante
    Delay::wait(500);
    navigator.driveFor(800);                     // avancer jusqu'à la position de balayage (à calibrer)
    Delay::wait(500);
    navigator.turnFor(Side::RIGHT, 500);         // commencer le balayage plus près du point vert
}

// Routine de détection : balaye vers le point vert, signale le résultat,
// puis revient sur ses pas.
void Course::detectPole()
{
    ScanResult result = navigator.scanForPole();
    bool isPoleFound = (result == ScanResult::POLE_FOUND);
    if (isPoleFound) {
        poleCount++;   // affiché par signals.arrival() à la fin du parcours
    }

    if (!isPoleFound) {
        navigator.turnFor(Side::LEFT, 900);      // revenir face au point vert avant le signal (à calibrer)
    }
    signals.pole(isPoleFound);

    navigator.turnUntil(Side::LEFT, LinePosition::SLIGHT_RIGHT);             // revenir sur ses pas
}

void Course::runFirstLeg()
{
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT); // suivre en gardant la ligne à droite (marge d'un capteur), jusqu'au bout
    Delay::wait(500); 
    navigator.turnFor(Side::LEFT, 450); 
    Delay::wait(500); 
    navigator.driveUntil();                                                 // sauter jusqu'au L suivant
    Delay::wait(500);                                                      
    navigator.followUntil(LinePosition::SLIGHT_LEFT);                       // se réajuster au cas où le saut a raté la ligne
    Delay::wait(500);      
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);   // suivre, ligne gardée à gauche, jusqu'à perdre la ligne
    Delay::wait(500); 
}

void Course::runSecondLeg()
{
    navigator.turnFor(Side::RIGHT, 450); 
    Delay::wait(500); 
    navigator.driveUntil();                                                  // sauter jusqu'au L suivant
    Delay::wait(500);
    navigator.followUntil(LinePosition::SLIGHT_RIGHT);                       // se réajuster au cas où le saut a raté la ligne
    Delay::wait(500);
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);   // suivre, ligne gardée à droite, jusqu'à perdre la ligne
    Delay::wait(500); 
    navigator.driveUntil();
    Delay::wait(500);
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
    Delay::wait(500); 
    navigator.driveFor(500);
    Delay::wait(500); 
    navigator.turnFor(Side::RIGHT, 500);
}

void Course::enterParking()
{
    navigator.driveUntil(LinePosition::LOST);
    Delay::wait(500);
    navigator.driveUntil(); // avancer jusqu'à atteindre l'arête du carré
    Delay::wait(500);
    navigator.driveFor(1100); // s'éloigner de l'arête pour ne plus voir de ligne (LOST) avant de pivoter (à calibrer)
    Delay::wait(500);

    // Si un capteur touche déjà la ligne à suivre, ne pas tourner:
    // turnUntil attendrait LOST et nous sortirait de la ligne.
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(Side::RIGHT);
        Delay::wait(500);
    }

    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);
    Delay::wait(500);
    // Plus de ligne à suivre entre les marqueurs jaunes : on se place par durées.
    navigator.turnFor(Side::LEFT, 1300); // s'orienter vers l'espace entre les 4 marqueurs jaunes (à calibrer)
    Delay::wait(500);
    navigator.driveFor(1600); // avancer jusqu'au centre des 4 marqueurs jaunes (à calibrer)
}

void Course::exitParking()
{
    bool isStraightPath = (start == Corner::A && finish == Corner::D)
                       || (start == Corner::B && finish == Corner::C);

    navigator.driveUntil();
    Delay::wait(500);
    navigator.driveFor(1100);                                               // avancer dans le coin (à calibrer)
    Delay::wait(500);
    navigator.turnUntil(Side::RIGHT);

    if (isStraightPath)
    {
        uint8_t targetCorners = 2;
        for (uint8_t cornerCount = 0; cornerCount < targetCorners; cornerCount++)
        {
            navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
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
    // Le côté du pivot et le côté où la ligne est gardée dépendent du trajet :
    // à droite pour un trajet droit, à gauche après la diagonale (L symétrique).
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

void Course::transfer()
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
        navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);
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
    // Sinon, le bras est au nord : pivoter à gauche jusqu'à l'avoir à gauche.
    if (lineSensor.getPosition() == LinePosition::LOST)
    {
        navigator.turnUntil(Side::LEFT, LinePosition::SLIGHT_LEFT);
        Delay::wait(500);
    }
    navigator.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);  // suivre le L, ligne à gauche
    Delay::wait(500);
}
