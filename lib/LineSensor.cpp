/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Implémentation de LineSensor (voir LineSensor.hpp).
 */

#include "LineSensor.hpp"

LineSensor::LineSensor(volatile uint8_t* ddr, volatile uint8_t* pinRegister, uint8_t firstPin)
    : pinRegister(pinRegister), firstPin(firstPin), lastKnownPosition(LinePosition::CENTER)
{
    *ddr &= ~(SENSOR_MASK << firstPin);
}

LinePosition LineSensor::getPosition()
{
    LinePosition position = toPosition(getLineBits());
    if (position != LinePosition::LOST && position != LinePosition::UNKNOWN) {
        lastKnownPosition = position;
    }
    return position;
}

LinePosition LineSensor::getLastKnownPosition()
{
    return lastKnownPosition;
}

bool LineSensor::isTargetReached(LinePosition position, LinePosition target)
{
    // ANY : n'importe quelle ligne, c'est-à-dire tout sauf rien (LOST) ou du bruit (UNKNOWN).
    if (target == LinePosition::ANY) {
        return position != LinePosition::LOST && position != LinePosition::UNKNOWN;
    }
    return position == target;
}

int8_t LineSensor::toOffset(LinePosition position)
{
    // Position de la ligne sous le capteur, de la gauche (-2) à la droite (+2).
    switch (position) {
        case LinePosition::FAR_LEFT:     return -2;
        case LinePosition::SLIGHT_LEFT:  return -1;
        case LinePosition::SLIGHT_RIGHT: return 1;
        case LinePosition::FAR_RIGHT:    return 2;
        default:                         return 0;   // CENTER, coins, croisement, bruit
    }
}

LinePosition LineSensor::mirrored(LinePosition position)
{
    // En miroir, la gauche et la droite du capteur s'échangent.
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

uint8_t LineSensor::getLineBits()
{
    return (*pinRegister >> firstPin) & SENSOR_MASK;
}

LinePosition LineSensor::toPosition(uint8_t sensorBits)
{
    // Bits écrits de D5 à D1 : D1 (capteur de gauche) est le bit 0.
    // Chaque commentaire nomme les capteurs qui voient du noir.
    switch (sensorBits) {
        case 0b00000:                  // aucun capteur
            return LinePosition::LOST;

        case 0b00100:                  // D3
        case 0b01110:                  // D2, D3, D4
            return LinePosition::CENTER;

        case 0b00110:                  // D2, D3
        case 0b00010:                  // D2
            return LinePosition::SLIGHT_LEFT;

        case 0b00011:                  // D1, D2
        case 0b00001:                  // D1
            return LinePosition::FAR_LEFT;

        case 0b01100:                  // D3, D4
        case 0b01000:                  // D4
            return LinePosition::SLIGHT_RIGHT;

        case 0b11000:                  // D4, D5
        case 0b10000:                  // D5
            return LinePosition::FAR_RIGHT;

        case 0b00111:                  // D1, D2, D3
        case 0b01111:                  // D1 à D4
            return LinePosition::CORNER_LEFT;

        case 0b11100:                  // D3, D4, D5
        case 0b11110:                  // D2 à D5
            return LinePosition::CORNER_RIGHT;

        case 0b11111:                  // D1 à D5
            return LinePosition::CROSSING;

        default:                       // autre motif, ex. D1 et D5 seuls (bruit)
            return LinePosition::UNKNOWN;
    }
}