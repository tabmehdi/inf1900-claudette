// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-19
// Description : Implémentation de DistanceSensor (voir DistanceSensor.hpp).
// Matériel : voir DistanceSensor.hpp.

#include "DistanceSensor.hpp"

namespace {
constexpr uint16_t DETECTION_THRESHOLD = 200;   // À calibrer sur la table.
}


DistanceSensor::DistanceSensor(uint8_t pin)
    : pin_(pin), sum_(0), nextIndex_(0), nSamples_(0) {
    DDRA &= ~(1 << pin);   // Le CAN ne lit que le port A.
}


uint16_t DistanceSensor::read() {
    return converter_.lecture(pin_);
}


bool DistanceSensor::isObjectDetected() {
    // Tampon circulaire : la nouvelle mesure remplace la plus ancienne,
    // et la somme est mise à jour sans tout recalculer.
    uint16_t value = read();
    if (nSamples_ == WINDOW_SIZE) {
        sum_ -= samples_[nextIndex_];
    } else {
        nSamples_++;
    }
    samples_[nextIndex_] = value;
    sum_ += value;
    nextIndex_ = (nextIndex_ + 1) % WINDOW_SIZE;

    if (nSamples_ < WINDOW_SIZE) {
        return false;   // Pas encore assez de mesures pour une moyenne fiable.
    }
    return sum_ / WINDOW_SIZE > DETECTION_THRESHOLD;
}


void DistanceSensor::reset() {
    sum_ = 0;
    nextIndex_ = 0;
    nSamples_ = 0;
}
