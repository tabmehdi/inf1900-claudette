/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-11-19
 * Description : Implémentation de DistanceSensor (voir DistanceSensor.hpp).
 * Matériel : voir DistanceSensor.hpp.
 */

#include "DistanceSensor.hpp"

namespace {
constexpr uint16_t DETECTION_THRESHOLD = 200;   // à calibrer sur la table
}

DistanceSensor::DistanceSensor(uint8_t pin)
    : pin(pin), sum(0), nextIndex(0), sampleCount(0) {
    DDRA &= ~(1 << pin);   // le CAN ne lit que le port A
}

uint16_t DistanceSensor::read() {
    return converter.lecture(pin);
}

bool DistanceSensor::isObjectDetected() {
    // Tampon circulaire : la nouvelle mesure remplace la plus ancienne,
    // et la somme est mise à jour sans tout recalculer.
    uint16_t value = read();
    if (sampleCount == WINDOW_SIZE) {
        sum -= samples[nextIndex];
    } else {
        sampleCount++;
    }
    samples[nextIndex] = value;
    sum += value;
    nextIndex = (nextIndex + 1) % WINDOW_SIZE;

    if (sampleCount < WINDOW_SIZE) {
        return false;   // pas encore assez de mesures pour une moyenne fiable
    }
    return sum / WINDOW_SIZE > DETECTION_THRESHOLD;
}

void DistanceSensor::reset() {
    sum = 0;
    nextIndex = 0;
    sampleCount = 0;
}
