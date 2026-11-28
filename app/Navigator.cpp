/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-11-25
 * Description : Implémentation de Navigator (voir Navigator.hpp).
 * Matériel : voir Navigator.hpp.
 */

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 100;   // vitesse de la roue droite par rapport à la gauche (à calibrer au besoin)
constexpr uint16_t LOOP_PERIOD_MS = 5;               // période de lecture du suiveur de ligne
constexpr uint16_t TIMEOUT_MS = 10000;               // délai maximal avant d'abandonner une action
}

Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel(leftWheel), rightWheel(rightWheel), lineSensor(lineSensor),
      distanceSensor(distanceSensor), isMirrored(false),
      speedPercent(60), pivotSpeedPercent(50),   // vitesses en ligne droite et en pivot (à calibrer)
      lastMotion(Motion::STOPPED) {
}

void Navigator::mirror(bool isEnabled) {
    isMirrored = isEnabled;
}

bool Navigator::getMirrored() const {
    return isMirrored;
}

bool Navigator::followUntil(LinePosition target, LinePosition linePlacement) {
    if (isMirrored) {
        target = LineSensor::mirrored(target);
        linePlacement = LineSensor::mirrored(linePlacement);
    }

    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (LineSensor::isTargetReached(position, target)) {
            stop();
            return true;
        }
        correct(position, linePlacement);
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::driveUntil(LinePosition target, Direction direction) {
    // Rouler tout droit (vers l'avant par défaut, ou vers l'arrière) jusqu'à la cible.
    // Le capteur est à l'avant : en reculant, le robot a déjà passé la ligne
    // quand le capteur la voit.
    if (isMirrored) {
        target = LineSensor::mirrored(target);
    }

    drive(speedPercent, speedPercent, direction);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        if (LineSensor::isTargetReached(lineSensor.getPosition(), target)) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

void Navigator::driveFor(uint16_t durationMs) {
    drive(speedPercent, speedPercent);
    Delay::wait(durationMs);
    stop();
}

bool Navigator::turnUntil(Side side, LinePosition target) {
    // Le robot est souvent encore sur l'ancienne ligne : il doit d'abord la
    // perdre (LOST) avant d'accepter la cible, sinon il s'arrêterait tout de suite.
    if (isMirrored) {
        target = LineSensor::mirrored(target);
    }

    bool hasLeftLine = false;
    pivot(side);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor.getPosition();
        if (position == LinePosition::LOST) {
            hasLeftLine = true;
        } else if (hasLeftLine && LineSensor::isTargetReached(position, target)) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}

bool Navigator::turnOntoLine(Side side, LinePosition target) {
    // Pivote vers la ligne seulement si aucun capteur ne la voit déjà.
    // Si un capteur la touche, ne pas tourner : turnUntil attendrait d'abord
    // LOST et ferait sortir le robot de la ligne qu'il doit suivre.
    // Le miroir est appliqué une seule fois, par turnUntil ; LOST est le même des deux côtés.
    if (lineSensor.getPosition() != LinePosition::LOST) {
        return true;
    }
    return turnUntil(side, target);
}

void Navigator::turnFor(Side side, uint16_t durationMs) {
    pivot(side);
    Delay::wait(durationMs);
    stop();
}

ScanResult Navigator::scanForPole() {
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
        if (loopCount == 10) {   // 10 tours × 5 ms = une mesure de distance toutes les 50 ms (le capteur en produit une toutes les ~40 ms)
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

void Navigator::stop() {
    // Freinage actif : une courte impulsion dans le sens opposé au dernier mouvement
    // annule l'élan du robot, au lieu de le laisser rouler sur sa lancée.
    switch (lastMotion) {
        case Motion::FORWARD:
            leftWheel.setDirection(Direction::BACKWARD);
            rightWheel.setDirection(Direction::BACKWARD);
            break;
        case Motion::BACKWARD:      // freiner une marche arrière : pousser vers l'avant
            leftWheel.setDirection(Direction::FORWARD);
            rightWheel.setDirection(Direction::FORWARD);
            break;
        case Motion::PIVOT_LEFT:    // freiner un pivot à gauche : pousser vers la droite
            leftWheel.setDirection(Direction::FORWARD);
            rightWheel.setDirection(Direction::BACKWARD);
            break;
        case Motion::PIVOT_RIGHT:   // freiner un pivot à droite : pousser vers la gauche
            leftWheel.setDirection(Direction::BACKWARD);
            rightWheel.setDirection(Direction::FORWARD);
            break;
        case Motion::STOPPED:       // déjà arrêté : rien à freiner
            break;
    }
    bool wasMoving = (lastMotion != Motion::STOPPED);
    if (wasMoving) {
        bool isStraight = (lastMotion == Motion::FORWARD || lastMotion == Motion::BACKWARD);
        uint8_t brakeSpeedPercent = isStraight ? speedPercent : pivotSpeedPercent;
        leftWheel.setSpeed(brakeSpeedPercent);
        rightWheel.setSpeed(brakeSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
        Delay::wait(140);           // impulsion de freinage, mesurée à 50 % en ligne droite et en pivot (piles NiMH)
    }
    leftWheel.stop();
    rightWheel.stop();
    lastMotion = Motion::STOPPED;

    // Pause de 500 ms après chaque action, pour que le robot soit immobile avant la suivante.
    // Seulement s'il bougeait : un stop() sur un robot déjà arrêté ne fait rien.
    if (wasMoving) {
        Delay::wait(500);
    }
}

void Navigator::drive(uint8_t leftPercent, uint8_t rightPercent, Direction direction) {
    leftWheel.setDirection(direction);
    rightWheel.setDirection(direction);
    leftWheel.setSpeed(leftPercent);
    rightWheel.setSpeed(rightPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
    lastMotion = (direction == Direction::FORWARD) ? Motion::FORWARD : Motion::BACKWARD;
}

void Navigator::pivot(Side side) {
    // En miroir, gauche et droite s'échangent.
    bool isTurningLeft = (side == Side::LEFT) != isMirrored;
    Motion motion = isTurningLeft ? Motion::PIVOT_LEFT : Motion::PIVOT_RIGHT;
    leftWheel.setDirection(isTurningLeft ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel.setDirection(isTurningLeft ? Direction::FORWARD : Direction::BACKWARD);

    // Au démarrage du pivot seulement : une impulsion à pleine puissance pendant 100 ms
    // pour vaincre la friction statique, puis la vitesse de pivot normale.
    if (lastMotion != motion) {
        leftWheel.setSpeed(100);
        rightWheel.setSpeed(100 * RIGHT_WHEEL_RATIO_PERCENT / 100);
        Delay::wait(100);   // durée de l'impulsion de démarrage
    }
    leftWheel.setSpeed(pivotSpeedPercent);
    rightWheel.setSpeed(pivotSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
    lastMotion = motion;
}

void Navigator::correct(LinePosition position, LinePosition linePlacement) {
    // Compare la position de la ligne à la position voulue (le centre par défaut,
    // ou un côté pour longer la ligne). Petit écart : la roue du côté de la ligne
    // passe à mi-vitesse ; grand écart (ligne loin ou perdue) : elle s'arrête,
    // pour tourner plus fort vers la ligne.
    // Ligne perdue : elle est sortie du côté où on l'a vue en dernier.
    // position vient du capteur : jamais inversée. linePlacement est déjà
    // inversée par followUntil si le robot est en miroir.
    int8_t offset = LineSensor::toOffset(position);
    if (position == LinePosition::LOST) {
        int8_t lastOffset = LineSensor::toOffset(lineSensor.getLastKnownPosition());
        offset = (lastOffset < 0) ? -3 : (lastOffset > 0) ? 3
                                                          : 0;
    }
    int8_t error = offset - LineSensor::toOffset(linePlacement);

    // Vitesse de la roue intérieure : mi-vitesse pour un petit écart, arrêt pour un grand.
    uint8_t innerSpeedPercent = (error == 1 || error == -1) ? speedPercent / 2 : 0;

    if (error < 0) {
        drive(innerSpeedPercent, speedPercent);   // ligne trop à gauche : tourner à gauche
    } else if (error > 0) {
        drive(speedPercent, innerSpeedPercent);   // ligne trop à droite : tourner à droite
    } else {
        drive(speedPercent, speedPercent);        // ligne à la position voulue : tout droit
    }
}
