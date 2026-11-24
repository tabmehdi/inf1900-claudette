/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-23
 * Description : Déplacements du robot sur la table : suivre une ligne noire,
 *               rouler tout droit jusqu'à une ligne (avec un léger biais vers
 *               l'intérieur), pivoter jusqu'à une ligne ou pendant une durée,
 *               et pivoter en cherchant un poteau. En mode miroir
 *               (setMirrored), le côté des pivots et du biais est inversé ;
 *               le suivi de ligne ne l'est pas.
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

    void setMirrored(bool isMirrored);
    void setSpeed(uint8_t speedPercent);
    void setPivotSpeed(uint8_t pivotSpeedPercent);

    bool followLineUntil(LinePosition target);
    bool driveUntilLine();
    void driveFor(uint16_t durationMs);
    bool find(Side side);
    bool turnUntilLine(Side side);
    void turnFor(Side side, uint16_t durationMs);
    ScanResult scanForPole(Side side);
    void stop();

private:
    Side applyMirror(Side side);
    void drive(uint8_t leftPercent, uint8_t rightPercent);
    void pivot(Side side);
    void correct(LinePosition position);

    Wheel& leftWheel;
    Wheel& rightWheel;
    LineSensor& lineSensor;
    DistanceSensor& distanceSensor;
    bool isMirrored;
    uint8_t speedPercent;
    uint8_t pivotSpeedPercent;
};