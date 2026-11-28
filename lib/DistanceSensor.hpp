// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-19
// Description : Lit le capteur de distance infrarouge Sharp GP2Y0A21YK0F
//               par le CAN et détecte un objet (poteau) proche à l'aide
//               d'une moyenne mobile simple (SMA) des dernières mesures.
// Matériel : sortie Vo du capteur sur une broche du port A (ex. PA2),
//            Vcc sur le 5 V et GND sur la masse de la carte.

#pragma once

#include <stdint.h>
#include "can.h"

class DistanceSensor {
public:
    DistanceSensor(uint8_t pin);
    bool isObjectDetected();   // Ajoute une mesure ; appeler toutes les ~50 ms.
    void reset();              // Vide la moyenne, au début de chaque balayage.

private:
    uint16_t read();

    static constexpr uint8_t WINDOW_SIZE = 4;   // Taille du tableau : doit être dans le .hpp.

    can converter_;
    uint8_t pin_;
    uint16_t samples_[WINDOW_SIZE];
    uint16_t sum_;
    uint8_t nextIndex_;
    uint8_t nSamples_;
};
