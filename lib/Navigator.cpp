/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-19
 * Description : Implémentation de Navigator (voir Navigator.hpp).
 */

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
// Vitesses (à calibrer sur la table)
constexpr uint8_t CRUISE_SPEED_PERCENT = 60;
constexpr uint8_t SLOW_SPEED_PERCENT = 45;
constexpr uint8_t PIVOT_SPEED_PERCENT = 55;
constexpr uint8_t SWEEP_SPEED_PERCENT = 40;
constexpr uint8_t SLIGHT_CORRECTION_PERCENT = 15;
constexpr uint8_t FAR_CORRECTION_PERCENT = 35;
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 91;   // calibration de la ligne droite (TP9)
constexpr uint8_t PERCENT = 100;

// Délais
constexpr uint16_t LOOP_PERIOD_MS = 5;
constexpr uint16_t SENSOR_UPDATE_MS = 50;           // capteur de distance : ~40 ms par mesure
constexpr uint16_t FOLLOW_TIMEOUT_MS = 10000;
constexpr uint16_t SEARCH_TIMEOUT_MS = 4000;
constexpr uint16_t TURN_TIMEOUT_MS = 3000;
constexpr uint16_t SQUARE_UP_TIMEOUT_MS = 2000;
constexpr uint16_t SWEEP_TIMEOUT_MS = 3000;
}

Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel(leftWheel), rightWheel(rightWheel),
      lineSensor(lineSensor), distanceSensor(distanceSensor)
{
}

bool Navigator::followLineUntil(LinePosition target)
{
    for (uint16_t elapsedMs = 0; elapsedMs < FOLLOW_TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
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
    drive(SLOW_SPEED_PERCENT, SLOW_SPEED_PERCENT, Direction::FORWARD);
    for (uint16_t elapsedMs = 0; elapsedMs < SEARCH_TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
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

bool Navigator::turnUntilLine(Side side)
{
    // Le robot commence souvent sur la ligne qu'il quitte : il doit d'abord
    // la perdre (LOST), sinon il s'arrêterait tout de suite.
    bool hasLeftLine = false;
    pivot(side, PIVOT_SPEED_PERCENT);
    for (uint16_t elapsedMs = 0; elapsedMs < TURN_TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position == LinePosition::LOST) {
            hasLeftLine = true;
        } else if (hasLeftLine && position == LinePosition::CENTER) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::squareUp()
{
    // Le côté qui touche la ligne en premier s'arrête et attend l'autre :
    // le robot finit perpendiculaire à la ligne (tous les capteurs sur le noir).
    for (uint16_t elapsedMs = 0; elapsedMs < SQUARE_UP_TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        switch (lineSensor.getPosition()) {
            case LinePosition::CROSSING:
                stop();
                return true;
            case LinePosition::SLIGHT_LEFT:
            case LinePosition::FAR_LEFT:
            case LinePosition::CORNER_LEFT:
                drive(0, SLOW_SPEED_PERCENT, Direction::FORWARD);
                break;
            case LinePosition::SLIGHT_RIGHT:
            case LinePosition::FAR_RIGHT:
            case LinePosition::CORNER_RIGHT:
                drive(SLOW_SPEED_PERCENT, 0, Direction::FORWARD);
                break;
            default:
                drive(SLOW_SPEED_PERCENT, SLOW_SPEED_PERCENT, Direction::FORWARD);
                break;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::pointToPole(Side side)
{
    distanceSensor.reset();
    pivot(side, SWEEP_SPEED_PERCENT);
    for (uint16_t elapsedMs = 0; elapsedMs < SWEEP_TIMEOUT_MS; elapsedMs += SENSOR_UPDATE_MS) {
        if (distanceSensor.isObjectDetected()) {
            stop();
            return true;
        }
        Delay::wait(SENSOR_UPDATE_MS);
    }
    stop();
    return false;
}

void Navigator::driveFor(uint16_t durationMs, Direction direction)
{
    drive(CRUISE_SPEED_PERCENT, CRUISE_SPEED_PERCENT, direction);
    Delay::wait(durationMs);
    stop();
}

void Navigator::stop()
{
    leftWheel.stop();
    rightWheel.stop();
}

void Navigator::drive(uint8_t leftPercent, uint8_t rightPercent, Direction direction)
{
    leftWheel.setDirection(direction);
    rightWheel.setDirection(direction);
    leftWheel.setSpeed(leftPercent);
    rightWheel.setSpeed(rightPercent * RIGHT_WHEEL_RATIO_PERCENT / PERCENT);
}

void Navigator::pivot(Side side, uint8_t speedPercent)
{
    leftWheel.setDirection(side == Side::LEFT ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel.setDirection(side == Side::LEFT ? Direction::FORWARD : Direction::BACKWARD);
    leftWheel.setSpeed(speedPercent);
    rightWheel.setSpeed(speedPercent);
}

void Navigator::correct(LinePosition position)
{
    // La ligne est à gauche : on ralentit la roue gauche pour tourner vers elle.
    // Ligne perdue : on se fie au dernier côté où elle a été vue.
    if (position == LinePosition::LOST) {
        position = lineSensor.getLastKnownPosition();
    }
    switch (position) {
        case LinePosition::SLIGHT_LEFT:
            drive(CRUISE_SPEED_PERCENT - SLIGHT_CORRECTION_PERCENT, CRUISE_SPEED_PERCENT, Direction::FORWARD);
            break;
        case LinePosition::FAR_LEFT:
            drive(CRUISE_SPEED_PERCENT - FAR_CORRECTION_PERCENT, CRUISE_SPEED_PERCENT, Direction::FORWARD);
            break;
        case LinePosition::SLIGHT_RIGHT:
            drive(CRUISE_SPEED_PERCENT, CRUISE_SPEED_PERCENT - SLIGHT_CORRECTION_PERCENT, Direction::FORWARD);
            break;
        case LinePosition::FAR_RIGHT:
            drive(CRUISE_SPEED_PERCENT, CRUISE_SPEED_PERCENT - FAR_CORRECTION_PERCENT, Direction::FORWARD);
            break;
        default:   // CENTER, coins, croisement, bruit : tout droit
            drive(CRUISE_SPEED_PERCENT, CRUISE_SPEED_PERCENT, Direction::FORWARD);
            break;
    }
}