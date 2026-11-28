// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-24
// Description : Lit le suiveur de ligne Maker Line (5 capteurs numériques)
//               et indique où se trouve la ligne noire par rapport au robot.
//               Fournit aussi des outils sur les positions de ligne : comparer
//               à une cible, convertir en décalage et inverser en miroir.
// Matériel : sorties D1 à D5 du Maker Line sur PA3 à PA7,
//            D1 = capteur le plus à gauche.

#pragma once

#include <avr/io.h>
#include <stdint.h>

enum class LinePosition : uint8_t {
    LOST,           // Aucun capteur.
    CENTER,         // D3, ou D2 D3 D4.
    SLIGHT_LEFT,    // D2, ou D2 D3.
    FAR_LEFT,       // D1, ou D1 D2.
    SLIGHT_RIGHT,   // D4, ou D3 D4.
    FAR_RIGHT,      // D5, ou D4 D5.
    CORNER_LEFT,    // D1 D2 D3, ou D1 à D4 : la ligne tourne à gauche.
    CORNER_RIGHT,   // D3 D4 D5, ou D2 à D5 : la ligne tourne à droite.
    CROSSING,       // D1 à D5 : ligne perpendiculaire.
    UNKNOWN,        // Autre motif (bruit).
    ANY             // Jamais retourné par le capteur : cible « n'importe quelle ligne ».
};

class LineSensor {
public:
    LineSensor(volatile uint8_t* ddr, volatile uint8_t* pinRegister, uint8_t firstPin);
    LinePosition getPosition();
    LinePosition getLastKnownPosition() const;

    static bool isTargetReached(LinePosition position, LinePosition target);
    static int8_t toOffset(LinePosition position);
    static LinePosition mirrored(LinePosition position);

private:
    uint8_t getLineBits();
    LinePosition toPosition(uint8_t sensorBits);

    volatile uint8_t* pinRegister_;
    uint8_t firstPin_;
    LinePosition lastKnownPosition_;

    static constexpr uint8_t SENSOR_MASK = 0b11111;
};
