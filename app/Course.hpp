// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-28
// Description : Parcours complet de l'épreuve : choix du départ et de l'arrivée,
//               détection des poteaux, tronçons, transfert, stationnement,
//               placement au point d'arrivée et signal d'arrivée.
//               Les tronçons sont écrits pour un départ en A ; le mode miroir de
//               Navigator les adapte à un départ en B.
// Matériel : voir Navigator, Signals et Button.

#pragma once

#include <stdint.h>
#include "Button.hpp"
#include "Navigator.hpp"
#include "Signals.hpp"

enum class Corner : uint8_t { A, B, C, D };

class Course {
public:
    Course(Navigator& navigator, Signals& signals,
           Button& whiteButton, Button& interruptButton);

    void run();

private:
    Corner chooseCorner(Corner whiteChoice, Corner interruptChoice);
    void approachScanPosition();
    void detectPole();
    void runFirstLeg();
    void runSecondLeg();
    void transfer();
    void enterParking();
    void finalParking();
    void exitParking();

    Navigator& navigator_;
    Signals& signals_;
    Button& whiteButton_;
    Button& interruptButton_;
    Corner start_;
    Corner finish_;
    uint8_t nPoles_;
};
