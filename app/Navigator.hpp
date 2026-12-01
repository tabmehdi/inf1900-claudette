// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-25
// Description : Déplacements du robot sur la table : suivre une ligne noire
//               (centrée ou sur un côté du capteur), rouler (vers l'avant ou
//               vers l'arrière) ou pivoter jusqu'à une ligne ou pendant une durée,
//               rattraper une ligne du côté où elle a été vue, se mettre d'équerre
//               sur une ligne perpendiculaire, se décaler de côté sans changer de cap,
//               et pivoter en cherchant un poteau.
//               Chaque pivot démarre par une courte impulsion à pleine puissance,
//               et chaque arrêt freine activement le robot (impulsion inverse).
//               En mode miroir, la gauche et la droite sont inversées dans les
//               pivots et dans les positions de ligne demandées (cible, côté
//               suivi) ; ce que le capteur voit n'est jamais inversé.
//               Chaque méthode qui attend un événement a un délai maximal
//               et le signale si l'événement n'arrive pas.
// Matériel : roues (voir Wheel), Maker Line (voir LineSensor),
//            capteur de distance (voir DistanceSensor).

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

    void mirror(bool isEnabled);
    bool getMirrored() const;

    bool followUntil(LinePosition target, LinePosition linePlacement = LinePosition::CENTER);
    bool alignTo(LinePosition target = LinePosition::CROSSING, Direction direction = Direction::BACKWARD);
    bool driveUntil(LinePosition target = LinePosition::ANY, uint16_t maxTimeMs = TIMEOUT_MS,
                    Direction direction = Direction::FORWARD);
    void driveFor(uint16_t durationMs, Direction direction = Direction::FORWARD);
    bool turnUntil(Side side, LinePosition target = LinePosition::ANY);
    bool catchLine(LinePosition savedPosition, Side defaultSide = Side::LEFT);
    void turnFor(Side side, uint16_t durationMs);
    void scootOver(Side side, uint8_t nScoots = 1);
    LinePosition getLinePosition();
    ScanResult scanForPole();
    void stop();

private:
    enum class Motion : uint8_t { STOPPED, FORWARD, BACKWARD, PIVOT_LEFT, PIVOT_RIGHT };

    static constexpr uint16_t TIMEOUT_MS = 10000;   // Délai maximal avant d'abandonner une action.

    void drive(uint8_t leftPercent, uint8_t rightPercent, Direction direction = Direction::FORWARD);
    void pivot(Side side);
    void driveOneWheel(Side wheel, Direction direction, uint16_t durationMs);
    void correct(LinePosition position, LinePosition linePlacement);

    Wheel& leftWheel_;
    Wheel& rightWheel_;
    LineSensor& lineSensor_;
    DistanceSensor& distanceSensor_;
    bool isMirrored_;
    uint8_t speedPercent_;
    uint8_t pivotSpeedPercent_;
    Motion lastMotion_;
};
