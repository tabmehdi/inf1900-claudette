/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-28
 * Description : Parcours complet de l'épreuve : choix du départ et de l'arrivée,
 *               détection des poteaux, tronçons, transfert, stationnement et arrivée.
 *               Les tronçons sont écrits pour un départ en A ; le mode miroir de
 *               Navigator les adapte à un départ en B.
 * Matériel : voir Navigator, Signals, LineSensor et Button.
 */

#pragma once

#include <stdint.h>
#include "Button.hpp"
#include "LineSensor.hpp"
#include "Navigator.hpp"
#include "Signals.hpp"

enum class Corner : uint8_t { A, B, C, D };

class Course {
public:
    Course(Navigator& navigator, Signals& signals, LineSensor& lineSensor,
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
    void exitParking();

    Navigator& navigator;
    Signals& signals;
    LineSensor& lineSensor;
    Button& whiteButton;
    Button& interruptButton;
    Corner start;
    Corner finish;
    uint8_t poleCount;
};
