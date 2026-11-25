/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Implémentation de Navigator (voir Navigator.hpp).
 */

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 100;  // vitesse de la roue droite par rapport à la gauche (à calibrer au besoin)
constexpr uint16_t LOOP_PERIOD_MS = 5;              // période de lecture du suiveur de ligne
constexpr uint16_t TIMEOUT_MS = 10000;              // délai maximal avant d'abandonner une action

// Vrai si la position lue correspond à la cible. ANY : n'importe quelle ligne.
bool isTargetReached(LinePosition position, LinePosition target)
{
    if (target == LinePosition::ANY) {
        return position != LinePosition::LOST && position != LinePosition::UNKNOWN;
    }
    return position == target;
}

// Position de la ligne sous le capteur, de la gauche (-2) à la droite (+2).
int8_t toOffset(LinePosition position)
{
    switch (position) {
        case LinePosition::FAR_LEFT:     return -2;
        case LinePosition::SLIGHT_LEFT:  return -1;
        case LinePosition::SLIGHT_RIGHT: return 1;
        case LinePosition::FAR_RIGHT:    return 2;
        default:                         return 0;   // CENTER, coins, croisement, bruit
    }
}

// En miroir, la gauche et la droite du capteur s'échangent.
LinePosition mirrored(LinePosition position)
{
    switch (position) {
        case LinePosition::SLIGHT_LEFT:  return LinePosition::SLIGHT_RIGHT;
        case LinePosition::SLIGHT_RIGHT: return LinePosition::SLIGHT_LEFT;
        case LinePosition::FAR_LEFT:     return LinePosition::FAR_RIGHT;
        case LinePosition::FAR_RIGHT:    return LinePosition::FAR_LEFT;
        case LinePosition::CORNER_LEFT:  return LinePosition::CORNER_RIGHT;
        case LinePosition::CORNER_RIGHT: return LinePosition::CORNER_LEFT;
        default:                         return position;   // CENTER, LOST, CROSSING, ANY…
    }
}
}

Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel(leftWheel), rightWheel(rightWheel), lineSensor(lineSensor),
      distanceSensor(distanceSensor), isMirrored(false),
      speedPercent(30), pivotSpeedPercent(30)   // vitesses par défaut (à calibrer)
{
}

void Navigator::mirror(bool isMirrored)
{
    this->isMirrored = isMirrored;
}

void Navigator::setSpeed(uint8_t speedPercent)
{
    this->speedPercent = speedPercent;
}

void Navigator::setPivotSpeed(uint8_t pivotSpeedPercent)
{
    this->pivotSpeedPercent = pivotSpeedPercent;
}

bool Navigator::followUntil(LinePosition target, LinePosition linePlacement)
{
    if (isMirrored) {
        target = mirrored(target);
        linePlacement = mirrored(linePlacement);
    }

    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (isTargetReached(position, target)) {
            stop();
            return true;
        }
        correct(position, linePlacement);
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::driveUntil(LinePosition target)
{
    if (isMirrored) {
        target = mirrored(target);
    }

    drive(speedPercent, speedPercent);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        if (isTargetReached(lineSensor.getPosition(), target)) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

void Navigator::driveFor(uint16_t durationMs)
{
    drive(speedPercent, speedPercent);
    Delay::wait(durationMs);
    stop();
}

bool Navigator::turnUntil(Side side, LinePosition target)
{
    // Le robot est souvent encore sur l'ancienne ligne : il doit d'abord la
    // perdre (LOST) avant d'accepter la cible, sinon il s'arrêterait tout de suite.
    if (isMirrored) {
        target = mirrored(target);
    }

    bool hasLeftLine = false;
    pivot(side);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position == LinePosition::LOST) {
            hasLeftLine = true;
        } else if (hasLeftLine && isTargetReached(position, target)) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

void Navigator::turnFor(Side side, uint16_t durationMs)
{
    pivot(side);
    Delay::wait(durationMs);
    stop();
}

ScanResult Navigator::scanForPole()
{
    // Pivote vers la droite (vers la gauche en miroir) et s'arrête sur le poteau,
    // ou sur la prochaine ligne vue après avoir quitté la ligne de départ.
    // La ligne est lue toutes les 5 ms pour ne pas la manquer ; la distance,
    // une fois sur 10 (toutes les 50 ms), car le capteur ne fait une nouvelle
    // mesure que toutes les ~40 ms.
    distanceSensor.reset();
    bool hasLeftLine = false;
    uint8_t loopCount = 0;
    pivot(Side::RIGHT);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        bool isOnLine = (lineSensor.getPosition() != LinePosition::LOST);
        if (!isOnLine) {
            hasLeftLine = true;
        } else if (hasLeftLine) {
            stop();
            return ScanResult::LINE_FOUND;
        }

        loopCount++;
        if (loopCount == 10) {
            loopCount = 0;
            if (distanceSensor.isObjectDetected()) {
                stop();
                return ScanResult::POLE_FOUND;
            }
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return ScanResult::TIMEOUT;
}

void Navigator::stop()
{
    leftWheel.stop();
    rightWheel.stop();
}

void Navigator::drive(uint8_t leftPercent, uint8_t rightPercent)
{
    leftWheel.setDirection(Direction::FORWARD);
    rightWheel.setDirection(Direction::FORWARD);
    leftWheel.setSpeed(leftPercent);
    rightWheel.setSpeed(rightPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
}

void Navigator::pivot(Side side)
{
    // En miroir, gauche et droite s'échangent.
    bool isTurningLeft = (side == Side::LEFT) != isMirrored;
    leftWheel.setDirection(isTurningLeft ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel.setDirection(isTurningLeft ? Direction::FORWARD : Direction::BACKWARD);
    leftWheel.setSpeed(pivotSpeedPercent);
    rightWheel.setSpeed(pivotSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
}

void Navigator::correct(LinePosition position, LinePosition linePlacement)
{
    // Compare la position de la ligne à la position voulue (le centre par défaut,
    // ou un côté pour longer la ligne). Ligne trop à gauche : la roue gauche passe
    // à mi-vitesse pour tourner vers elle ; trop à droite : l'inverse.
    // Ligne perdue : elle est sortie du côté où on l'a vue en dernier.
    // position vient du capteur : jamais inversée. linePlacement est déjà
    // inversée par followUntil si le robot est en miroir.
    int8_t offset = toOffset(position);
    if (position == LinePosition::LOST) {
        int8_t lastOffset = toOffset(lineSensor.getLastKnownPosition());
        offset = (lastOffset < 0) ? -3 : (lastOffset > 0) ? 3 : 0;
    }
    int8_t error = offset - toOffset(linePlacement);

    if (error < 0) {
        drive(speedPercent / 2, speedPercent);   // ligne trop à gauche : tourner à gauche
    } else if (error > 0) {
        drive(speedPercent, speedPercent / 2);   // ligne trop à droite : tourner à droite
    } else {
        drive(speedPercent, speedPercent);       // ligne à la position voulue : tout droit
    }
}