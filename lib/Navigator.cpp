/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-23
 * Description : Implémentation de Navigator (voir Navigator.hpp).
 */

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 100;   // la roue droite va plus vite : calibration (TP9)
constexpr uint16_t LOOP_PERIOD_MS = 5;              // période de lecture du suiveur de ligne
constexpr uint16_t TIMEOUT_MS = 10000;              // délai maximal avant d'abandonner une action
}

Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel(leftWheel), rightWheel(rightWheel), lineSensor(lineSensor),
      distanceSensor(distanceSensor), isMirrored(false),
      speedPercent(45), pivotSpeedPercent(40)   // vitesses par défaut (à calibrer)
{
}

void Navigator::setMirrored(bool isMirrored)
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

bool Navigator::followLineUntil(LinePosition target)
{
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position == target) {
            stop();
            return true;
        }
        correct(position);
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::driveUntilLine()
{
    // Biais vers l'intérieur : la roue de ce côté va un peu moins vite, pour que
    // le robot dérive doucement vers la gauche (vers la droite en miroir).
    uint8_t innerSpeedPercent = speedPercent - 3;   // biais de 3 % (à calibrer)
    if (applyMirror(Side::LEFT) == Side::LEFT) {
        drive(innerSpeedPercent, speedPercent);
    } else {
        drive(speedPercent, innerSpeedPercent);
    }

    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position != LinePosition::LOST && position != LinePosition::UNKNOWN) {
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

bool Navigator::find(Side side)
{
    // Le capteur est devant les roues : on avance 300 ms pour que le robot
    // pivote autour du repère, et non autour d'un point derrière lui.
    driveFor(300);
    return turnUntilLine(side);
}

bool Navigator::turnUntilLine(Side side)
{
    // Le robot est souvent encore sur l'ancienne ligne : il doit d'abord
    // la perdre (LOST), puis s'arrête dès qu'un capteur voit du noir.
    bool hasLeftLine = false;
    pivot(applyMirror(side));
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position == LinePosition::LOST) {
            hasLeftLine = true;
        } else if (hasLeftLine) {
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
    pivot(applyMirror(side));
    Delay::wait(durationMs);
    stop();
}

ScanResult Navigator::scanForPole(Side side)
{
    // Le robot part sur la ligne. Il pivote, quitte d'abord la ligne, puis
    // s'arrête sur le poteau, ou sur la prochaine ligne vue. La ligne est lue
    // toutes les 5 ms pour ne pas la manquer ; la distance, une fois sur 10
    // (toutes les 50 ms), car le capteur ne fait une nouvelle mesure que
    // toutes les ~40 ms.
    distanceSensor.reset();
    bool hasLeftLine = false;
    uint8_t loopCount = 0;
    pivot(applyMirror(side));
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
            if (hasLeftLine && distanceSensor.isObjectDetected()) {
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

Side Navigator::applyMirror(Side side)
{
    if (!isMirrored) {
        return side;
    }
    return side == Side::LEFT ? Side::RIGHT : Side::LEFT;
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
    leftWheel.setDirection(side == Side::LEFT ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel.setDirection(side == Side::LEFT ? Direction::FORWARD : Direction::BACKWARD);
    leftWheel.setSpeed(pivotSpeedPercent);
    rightWheel.setSpeed(pivotSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
}

void Navigator::correct(LinePosition position)
{
    // Ligne d'un côté : la roue de ce côté passe à mi-vitesse pour tourner vers elle.
    // Ligne perdue : on se fie au dernier côté où elle a été vue.
    // Aucun miroir ici : la correction dépend de ce que le capteur voit physiquement.
    if (position == LinePosition::LOST) {
        position = lineSensor.getLastKnownPosition();
    }
    switch (position) {
        case LinePosition::SLIGHT_LEFT:
        case LinePosition::FAR_LEFT:
            drive(speedPercent / 2, speedPercent);
            break;
        case LinePosition::SLIGHT_RIGHT:
        case LinePosition::FAR_RIGHT:
            drive(speedPercent, speedPercent / 2);
            break;
        default:   // CENTER, coins, croisement, bruit : tout droit
            drive(speedPercent, speedPercent);
            break;
    }
}