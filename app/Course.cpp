// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-28
// Description : Implémentation de Course (voir Course.hpp).
// Matériel : voir Course.hpp.

#include "Course.hpp"

Course::Course(Navigator& navigator, Signals& signals,
               Button& whiteButton, Button& interruptButton)
    : navigator_(navigator), signals_(signals),
      whiteButton_(whiteButton), interruptButton_(interruptButton),
      start_(Corner::A), finish_(Corner::C), nPoles_(0) {
}

constexpr uint16_t DIAGSAFETYTIME = 1800;
constexpr uint16_t CROSSSAFETYTIME = 1800;
constexpr uint16_t EXITSAFETYTIME = 2500;

void Course::run() {
    start_ = chooseCorner(Corner::A, Corner::B);
    finish_ = chooseCorner(Corner::C, Corner::D);
    signals_.ready(interruptButton_);
    navigator_.mirror(start_ == Corner::B);   // Moitié gauche écrite pour un départ en A.

    // Poteau 1.
    approachScanPosition();

    detectPole();

    // Vers le milieu.
    runFirstLeg();

    // Traverser vers l'autre côté de la table.
    transfer();

    // Vers le coin.
    runSecondLeg();

    // Inverser le miroir pour que le retour soit opposé à l'aller.
    navigator_.mirror(!navigator_.getMirrored());

    // Poteau 2.
    detectPole();

    // Vers le milieu.
    runFirstLeg();

    // Stationnement : entrer entre les marqueurs, puis signaler.
    enterParking();

    signals_.parking(interruptButton_);

    // Annuler l'inversion du miroir faite avant le poteau 2.
    navigator_.mirror(!navigator_.getMirrored());

    // Sortir du stationnement vers le coin opposé au coin d'arrivée choisi.
    exitParking();

    // Le miroir dépend maintenant du coin d'arrivée (tronçons écrits pour une arrivée en C).
    navigator_.mirror(finish_ == Corner::D);

    // Vers le coin du poteau 3.
    runSecondLeg();

    // Inverser le miroir pour que le retour soit opposé à l'aller.
    navigator_.mirror(!navigator_.getMirrored());

    // Poteau 3.
    detectPole();

    // Vers le milieu.
    runFirstLeg();

    // Traverser vers l'autre côté de la table.
    transfer();

    // Vers le coin.
    runSecondLeg();

    // Annuler l'inversion du miroir faite avant le poteau 3.
    navigator_.mirror(!navigator_.getMirrored());

    // Poteau 4.
    detectPole();

    // Stationnement final.
    finalParking();

    // Arrivée.
    navigator_.stop();
    signals_.arrival(nPoles_);   // Ne rend jamais la main.
}


// Attend un appui complet (appui puis relâchement) sur l'un des deux boutons,
// confirme le choix (vert pour le bouton blanc, rouge pour Interrupt)
// et retourne le coin choisi.
// La méthode isReleased() réarme le bouton : sans elle, isPressed() ne détecterait plus d'appui.
Corner Course::chooseCorner(Corner whiteChoice, Corner interruptChoice) {
    while (true) {
        if (whiteButton_.isPressed()) {
            while (!whiteButton_.isReleased()) {}
            signals_.confirmChoice(Color::GREEN);
            return whiteChoice;
        }
        if (interruptButton_.isPressed()) {
            while (!interruptButton_.isReleased()) {}
            signals_.confirmChoice(Color::RED);
            return interruptChoice;
        }
    }
}


// Ajustement : amène le robot à sa position de balayage, depuis la ligne où il se trouve.
void Course::approachScanPosition() {
    navigator_.driveUntil(LinePosition::LOST);   // Quitter la ligne actuelle.
    if (!navigator_.driveUntil(LinePosition::ANY, CROSSSAFETYTIME))                      // Jusqu'à la ligne suivante.
    {
        navigator_.turnUntil(Side::LEFT);
    } else {
        navigator_.driveFor(800);                     // Avancer jusqu'à la position de balayage (à calibrer).
        navigator_.turnFor(Side::RIGHT, 500);         // Commencer le balayage plus près du point vert.
    }}



// Routine de détection : balaye vers le point vert, signale le résultat,
// puis revient sur ses pas.
void Course::detectPole() {
    ScanResult result = navigator_.scanForPole();
    bool isPoleFound = (result == ScanResult::POLE_FOUND);
    if (isPoleFound) {
        nPoles_++;   // Affiché par signals_.arrival() à la fin du parcours.
    }

    if (!isPoleFound) {
        navigator_.turnFor(Side::LEFT, 900);   // Revenir face au point vert avant le signal (à calibrer).
    }
    signals_.pole(isPoleFound);

    navigator_.turnUntil(Side::LEFT, LinePosition::CENTER);   // Revenir sur ses pas.
}


void Course::runFirstLeg() {
    navigator_.followUntil(LinePosition::LOST, LinePosition::CENTER);   // Suivre en gardant la ligne à droite (marge d'un capteur), jusqu'au bout.
    navigator_.turnFor(Side::LEFT, 550);                                      // S'orienter vers le L suivant (à calibrer).
    if (!navigator_.driveUntil(LinePosition::ANY, DIAGSAFETYTIME)) {
        navigator_.turnUntil(Side::RIGHT);
    }
    navigator_.followUntil(LinePosition::SLIGHT_LEFT);                        // Se réajuster au cas où le saut a raté la ligne.
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);    // Suivre, ligne gardée à gauche, jusqu'à perdre la ligne.
}

void Course::runSecondLeg() {
    navigator_.turnFor(Side::RIGHT, 550);                                     // S'orienter vers le L suivant (à calibrer).
    if (!navigator_.driveUntil(LinePosition::ANY, DIAGSAFETYTIME)) {
        navigator_.turnUntil(Side::LEFT);
    }                                                 // Sauter jusqu'au L suivant.
    navigator_.followUntil(LinePosition::SLIGHT_RIGHT);                       // Se réajuster au cas où le saut a raté la ligne.
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);   // Suivre, ligne gardée à droite, jusqu'à perdre la ligne.
    navigator_.driveFor(300);
    navigator_.turnFor(Side::LEFT, 200);
    // Nombre de pivots à droite avant de suivre la ligne :
    //   ligne manquée                                   -> 2
    //   ligne à gauche (FAR_LEFT, SLIGHT_LEFT, CORNER_LEFT) -> 0 (suivre directement)
    //   ligne à droite (FAR_RIGHT, SLIGHT_RIGHT)        -> avancer, puis 2 si perdu, sinon 1
    //   autre motif (CENTER, CROSSING, CORNER_RIGHT...) -> avancer, puis 1
    uint8_t nRightTurns = 2;
    if (navigator_.driveUntil(LinePosition::ANY, CROSSSAFETYTIME)) {
        LinePosition position = navigator_.getLinePosition();   // Une seule lecture du capteur.
        if (navigator_.getMirrored()) {
            position = LineSensor::mirrored(position);         // Comparer au côté tel qu'écrit pour un départ en A.
        }
        bool isLineLeft = (position == LinePosition::FAR_LEFT
                        || position == LinePosition::SLIGHT_LEFT
                        || position == LinePosition::CORNER_LEFT);
        bool isLineRight = (position == LinePosition::FAR_RIGHT
                         || position == LinePosition::SLIGHT_RIGHT);

        if (isLineLeft) {
            nRightTurns = 0;
        } else {
            navigator_.driveFor(600);
            bool isLost = (navigator_.getLinePosition() == LinePosition::LOST);
            nRightTurns = (isLineRight && isLost) ? 2 : 1;
        }
    }
    for (uint8_t turn = 0; turn < nRightTurns; turn++) {
        navigator_.turnUntil(Side::RIGHT);
    }

    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
    navigator_.driveFor(400);                                                 // Avancer pour s'éloigner de la ligne (à calibrer).
    navigator_.turnFor(Side::RIGHT, 500);                                     // S'éloigner du point vert pour être sûr de détecter le poteau.
}

void Course::enterParking() {
    if (!navigator_.driveUntil(LinePosition::ANY, EXITSAFETYTIME))       // Avancer jusqu'à atteindre l'arête du carré.
    {
        navigator_.turnUntil(Side::LEFT);
    } else {
        LinePosition savedPosition = navigator_.getLinePosition();
        navigator_.driveFor(1200);   // S'éloigner de l'arête pour ne plus voir de ligne (LOST) avant de pivoter (à calibrer).
        navigator_.catchLine(savedPosition, Side::RIGHT);   // Rattraper l'arête : sans côté, à droite (miroir actif pour un départ en A : gauche physique).
    }
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);
    // Plus de ligne à suivre entre les marqueurs jaunes : on se place par durées.
    //navigator_.turnFor(Side::LEFT, 1200);   // S'orienter vers l'espace entre les 4 marqueurs jaunes (à calibrer).
    //navigator_.driveFor(1500);              // Avancer jusqu'au centre des 4 marqueurs jaunes (à calibrer).
    navigator_.driveFor(500, Direction::BACKWARD);
    navigator_.turnFor(Side::LEFT, 1100); 
    navigator_.driveUntil();
    navigator_.alignTo(LinePosition::CROSSING);
    navigator_.driveFor(1200, Direction::BACKWARD);
}

// Stationnement final, après le dernier poteau : suivre jusqu'au L, rattraper l'arête
// du carré, la suivre, puis s'aligner en reculant sur la ligne perpendiculaire.
void Course::finalParking() {
    navigator_.turnUntil(Side::RIGHT);
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);
    navigator_.driveUntil(LinePosition::CROSSING);
    navigator_.turnUntil(Side::LEFT);
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
    navigator_.scootOver(Side::RIGHT, 2);
    navigator_.alignTo(LinePosition::CROSSING);
}

void Course::exitParking() {
    bool isStraightPath = (start_ == Corner::A && finish_ == Corner::D)
                       || (start_ == Corner::B && finish_ == Corner::C);

    navigator_.driveUntil();
    navigator_.driveFor(700);   // Avancer dans le coin (à calibrer).
    navigator_.turnUntil(Side::RIGHT);

    if (isStraightPath) {
        uint8_t nCorners = 2;            // Les 2 coins à suivre avant de quitter le parking.
        for (uint8_t cornerCount = 0; cornerCount < nCorners; cornerCount++) {
            navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
            navigator_.driveFor(1100);   // Dépasser le coin (à calibrer).

            navigator_.turnUntil(Side::RIGHT, LinePosition::CENTER);         // Revenir sur la ligne, qui finit à gauche.
        }
        navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);
    } else {
        navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_LEFT);    // Suivre, ligne gardée à gauche, jusqu'au bout.
        navigator_.driveFor(1100);                                                // Dépasser le bout de la ligne (à calibrer).
        navigator_.turnUntil(Side::LEFT, LinePosition::CENTER);                   // Demi-tour jusqu'à retrouver la même ligne.
        navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);   // La suivre dans l'autre sens.
    }

    // Fin : traverser jusqu'au L, puis le suivre.
    // Le côté du pivot et le côté où la ligne est gardée dépendent du trajet :
    // à droite pour un trajet droit, à gauche après la diagonale (L symétrique).
    LinePosition endPlacement = isStraightPath ? LinePosition::SLIGHT_RIGHT : LinePosition::SLIGHT_LEFT;

    if (!navigator_.driveUntil(LinePosition::ANY, EXITSAFETYTIME))       // Avancer jusqu'à atteindre l'arête du carré.
    {
        navigator_.turnUntil(Side::RIGHT);
    } else {
        LinePosition savedPosition = navigator_.getLinePosition();
        navigator_.driveFor(600);                                                     // S'éloigner de la ligne pour bien s'aligner.
        // Sans côté (CROSSING, CENTER...) : selon l'arrivée (C : gauche, D : droite).
        // Le miroir vaut ici (départ == B) : on le met selon l'arrivée pour ce pivot, puis on le rétablit.
        bool isMirrored = navigator_.getMirrored();
        navigator_.mirror(finish_ == Corner::D);
        navigator_.catchLine(savedPosition, Side::LEFT);
        navigator_.mirror(isMirrored);
    }
    navigator_.followUntil(LinePosition::LOST, endPlacement);
}


void Course::transfer() {
    // Entrer dans le carré du milieu (y = 17, vers l'est).
    navigator_.driveUntil(LinePosition::LOST);   // Quitter la ligne actuelle.
    if (!navigator_.driveUntil(LinePosition::ANY, EXITSAFETYTIME))       // Avancer jusqu'à atteindre l'arête du carré.
    {
        navigator_.turnUntil(Side::LEFT);
    }                  // Toucher le carré.


    LinePosition savedPosition = navigator_.getLinePosition();
    navigator_.driveFor(1100);                    // Entrer dans le carré (à calibrer).

    navigator_.catchLine(savedPosition, Side::RIGHT);   // Rattraper le côté du bas : ligne vue à gauche -> gauche, sinon droite.

    // Suivre l'intérieur du carré (ligne à droite) et tourner à gauche à 2 coins :
    // est -> nord -> ouest.
    uint8_t nCorners = 2;
    for (uint8_t cornerCount = 0; cornerCount < nCorners; cornerCount++) {
        navigator_.followUntil(LinePosition::LOST, LinePosition::CENTER);
        navigator_.driveFor(1100);   // Avancer dans le coin (à calibrer).

        navigator_.turnUntil(Side::LEFT, LinePosition::CENTER);      // Tourner vers le côté suivant, ligne à droite.
    }

    // Côté du haut (vers l'ouest), puis tout droit jusqu'au L (y = 31).
    navigator_.followUntil(LinePosition::LOST, LinePosition::SLIGHT_RIGHT);

    if (!navigator_.driveUntil(LinePosition::ANY, EXITSAFETYTIME))       // Avancer jusqu'à atteindre l'arête du carré.
    {
        navigator_.turnUntil(Side::RIGHT);
    } else {
        LinePosition savedPosition = navigator_.getLinePosition();
        navigator_.driveFor(600);                                                     // S'éloigner de la ligne pour bien s'aligner.
        navigator_.catchLine(savedPosition);   // Rattraper le L, du côté où la ligne a été vue.
    }
    navigator_.followUntil(LinePosition::LOST, LinePosition::CENTER);   // Suivre le L, ligne à gauche.
}
