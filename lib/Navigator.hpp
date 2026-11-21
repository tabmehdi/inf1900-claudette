/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-19
 * Description : Déplacements du robot sur la table : suivre un segment noir,
 *               rouler ou pivoter jusqu'à trouver une ligne, se redresser
 *               sur une ligne perpendiculaire et pointer vers un poteau.
 *               Chaque méthode qui attend un événement a un délai maximal
 *               et retourne false si l'événement n'arrive pas.
 * Matériel : roues (voir Wheel), Maker Line (voir LineSensor),
 *            capteur de distance (voir DistanceSensor).
 */

#pragma once

#include <stdint.h>
#include "Wheel.hpp"
#include "LineSensor.hpp"
#include "DistanceSensor.hpp"

enum class Side : uint8_t { LEFT, RIGHT };

class Navigator {
public:
    Navigator(Wheel& leftWheel, Wheel& rightWheel,
              LineSensor& lineSensor, DistanceSensor& distanceSensor);

    bool followLineUntil(LinePosition target);
    bool driveUntilLine();
    bool turnUntilLine(Side side);
    bool squareUp();
    bool pointToPole(Side side);
    void driveFor(uint16_t durationMs, Direction direction);
    void stop();

private:
    void drive(uint8_t leftPercent, uint8_t rightPercent, Direction direction);
    void pivot(Side side, uint8_t speedPercent);
    void correct(LinePosition position);

    Wheel& leftWheel;
    Wheel& rightWheel;
    LineSensor& lineSensor;
    DistanceSensor& distanceSensor;
};