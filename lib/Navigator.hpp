/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Déplacements du robot sur la table : suivre une ligne noire
 *               (centrée ou sur un côté du capteur), rouler ou pivoter jusqu'à
 *               une ligne ou pendant une durée, et pivoter en cherchant un poteau.
 *               En mode miroir, la gauche et la droite sont inversées dans les
 *               pivots et dans les positions de ligne demandées (cible, côté
 *               suivi) ; ce que le capteur voit n'est jamais inversé.
 *               Chaque méthode qui attend un événement a un délai maximal
 *               et le signale si l'événement n'arrive pas.
 * Matériel : roues (voir Wheel), Maker Line (voir LineSensor),
 *            capteur de distance (voir DistanceSensor).
 */

#pragma once

#include <stdint.h>
#include "Wheel.hpp"
#include "LineSensor.hpp"
#include "DistanceSensor.hpp"

enum class Side : uint8_t { LEFT, RIGHT };
enum class ScanResult : uint8_t { POLE_FOUND, LINE_FOUND, TIMEOUT };

class Navigator {
public:
    Navigator(Wheel& leftWheel, Wheel& rightWheel,
              LineSensor& lineSensor, DistanceSensor& distanceSensor);

    void mirror(bool isMirrored);

    void setSpeed(uint8_t speedPercent);
    void setPivotSpeed(uint8_t pivotSpeedPercent);

    void driveFor(uint16_t durationMs);
    void turnFor(Side side, uint16_t durationMs);

    bool driveUntil(LinePosition target = LinePosition::ANY);
    bool turnUntil(Side side, LinePosition target = LinePosition::ANY);

    bool followUntil(LinePosition target, LinePosition linePlacement = LinePosition::CENTER);

    ScanResult scanForPole();
    void stop();

private:
    void drive(uint8_t leftPercent, uint8_t rightPercent);
    void pivot(Side side);
    void correct(LinePosition position, LinePosition linePlacement);

    Wheel& leftWheel;
    Wheel& rightWheel;
    LineSensor& lineSensor;
    DistanceSensor& distanceSensor;
    bool isMirrored;
    uint8_t speedPercent;
    uint8_t pivotSpeedPercent;
};