// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-25
// Description : Implémentation de Navigator (voir Navigator.hpp).
// Matériel : voir Navigator.hpp.

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
constexpr uint16_t LOOP_PERIOD_MS = 5;               // Période de lecture du suiveur de ligne.

// Vitesses et arrêts (à calibrer).
constexpr uint8_t STRAIGHT_SPEED_PERCENT = 65;   // Vitesse en ligne droite et en suivi de ligne.
constexpr uint8_t PIVOT_SPEED_PERCENT = 50;      // Vitesse des pivots.
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 94;   // Vitesse de la roue droite par rapport à la gauche, pour rouler droit.
constexpr uint16_t BRAKE_PULSE_MS = 170;         // Durée de l'impulsion inverse du freinage actif.
constexpr uint16_t ACTION_PAUSE_MS = 500;        // Pause après chaque action, pour que le robot soit immobile.

// alignTo() (à calibrer).
constexpr uint16_t ALIGN_TOLERANCE_MS = 30;   // Écart maximal accepté entre le premier contact et la cible.
constexpr uint16_t ALIGN_STEP_MS = 20;        // Durée d'un petit pas de pivot.
constexpr uint8_t ALIGN_MAX_TRIES = 8;        // Nombre maximal d'essais avant d'abandonner.

// scootOver() (à calibrer).
constexpr uint16_t SCOOT_STEP_MS = 700;   // Durée de chaque pas d'une seule roue.
}


Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel_(leftWheel), rightWheel_(rightWheel), lineSensor_(lineSensor),
      distanceSensor_(distanceSensor), isMirrored_(false),
      speedPercent_(STRAIGHT_SPEED_PERCENT), pivotSpeedPercent_(PIVOT_SPEED_PERCENT),
      lastMotion_(Motion::STOPPED) {
}


void Navigator::mirror(bool isEnabled) {
    isMirrored_ = isEnabled;
}


bool Navigator::getMirrored() const {
    return isMirrored_;
}


bool Navigator::followUntil(LinePosition target, LinePosition linePlacement) {
    if (isMirrored_) {
        target = LineSensor::mirrored(target);
        linePlacement = LineSensor::mirrored(linePlacement);
    }

    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor_.getPosition();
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


bool Navigator::alignTo(LinePosition target, Direction direction) {
    // Met le robot d'équerre sur la ligne perpendiculaire (target), en s'en approchant dans le sens
    // direction. Retourne false si aucune ligne n'est trouvée.
    // Le temps entre le premier contact et la cible mesure l'angle du robot : s'il est trop long,
    // le robot recule, pivote d'un petit pas et recommence.
    if (isMirrored_) {
        target = LineSensor::mirrored(target);
    }
    bool isForward = (direction == Direction::FORWARD);
    Direction retreat = isForward ? Direction::BACKWARD : Direction::FORWARD;

    // Vrai si le capteur voit la ligne perpendiculaire (un bout de la barre ou toute la barre).
    // Le milieu seul (CENTER, SLIGHT_LEFT, SLIGHT_RIGHT) est la ligne suivie, pas la perpendiculaire.
    auto isCrossLine = [](LinePosition position) {
        return position != LinePosition::LOST && position != LinePosition::CENTER
            && position != LinePosition::SLIGHT_LEFT && position != LinePosition::SLIGHT_RIGHT;
    };

    // Lit le capteur toutes les 1 ms tant que isWaiting est vrai ; retourne la dernière position.
    auto waitWhile = [&](auto isWaiting, uint16_t& elapsedMs) {
        LinePosition position = lineSensor_.getPosition();
        for (elapsedMs = 0; isWaiting(position) && elapsedMs < TIMEOUT_MS; elapsedMs++) {
            Delay::wait(1);
            position = lineSensor_.getPosition();
        }
        return position;
    };

    // Rouler dans un sens jusqu'à voir (isLineWanted) ou ne plus voir la ligne perpendiculaire.
    auto driveUntilLine = [&](Direction driveDirection, bool isLineWanted) {
        drive(speedPercent_, speedPercent_, driveDirection);
        for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
            if (isCrossLine(lineSensor_.getPosition()) == isLineWanted) {
                break;
            }
            Delay::wait(LOOP_PERIOD_MS);
        }
        stop();
    };

    if (isCrossLine(lineSensor_.getPosition())) {
        driveUntilLine(retreat, false);   // Se placer du côté de départ de la ligne.
    }

    for (uint8_t nTries = 0; nTries < ALIGN_MAX_TRIES; nTries++) {
        // Rouler vers la ligne jusqu'au premier contact.
        drive(speedPercent_, speedPercent_, direction);
        uint16_t elapsedMs = 0;
        LinePosition position = waitWhile([&](LinePosition p) { return !isCrossLine(p); }, elapsedMs);
        if (!isCrossLine(position)) {
            stop();
            return false;
        }

        // Côté touché en premier, ramené au repère d'un départ en A (comme dans catchLine).
        LinePosition firstContact = isMirrored_ ? LineSensor::mirrored(position) : position;
        bool isLeftFirst = (firstContact == LinePosition::FAR_LEFT
                         || firstContact == LinePosition::CORNER_LEFT);
        bool isRightFirst = (firstContact == LinePosition::FAR_RIGHT
                          || firstContact == LinePosition::CORNER_RIGHT);

        // Mesurer le temps jusqu'à la cible (ou jusqu'à ne plus voir la ligne).
        uint16_t gapMs = 0;
        position = waitWhile([&](LinePosition p) { return p != target && isCrossLine(p); }, gapMs);
        stop();
        if (position == target && gapMs <= ALIGN_TOLERANCE_MS) {
            return true;   // Les capteurs ont touché presque en même temps : aligné.
        }

        // Repasser du côté de départ (le robot est sur la ligne, ou l'a dépassée).
        if (!isCrossLine(lineSensor_.getPosition())) {
            driveUntilLine(retreat, true);   // Ligne dépassée : revenir dessus.
        }
        driveUntilLine(retreat, false);

        // Petit pas de pivot pour ramener le côté touché en premier (en avance) :
        // vers ce côté en avançant, vers l'autre en reculant.
        if (isLeftFirst || isRightFirst) {
            bool isTurningLeft = isForward ? isLeftFirst : isRightFirst;
            turnFor(isTurningLeft ? Side::LEFT : Side::RIGHT, ALIGN_STEP_MS);
        }
    }
    return false;
}


bool Navigator::driveUntil(LinePosition target, uint16_t maxTimeMs, Direction direction) {
    // Roule tout droit (avant ou arrière) jusqu'à la cible, au plus maxTimeMs.
    // Retourne false si elle n'est pas atteinte.
    if (isMirrored_) {
        target = LineSensor::mirrored(target);
    }

    drive(speedPercent_, speedPercent_, direction);
    for (uint16_t elapsedMs = 0; elapsedMs < maxTimeMs; elapsedMs += LOOP_PERIOD_MS) {
        if (LineSensor::isTargetReached(lineSensor_.getPosition(), target)) {
            stop();
            return true;
        }
        Delay::wait(LOOP_PERIOD_MS);
    }
    stop();
    return false;
}


void Navigator::driveFor(uint16_t durationMs, Direction direction) {
    drive(speedPercent_, speedPercent_, direction);
    Delay::wait(durationMs);
    stop();
}


bool Navigator::turnUntil(Side side, LinePosition target) {
    // Pivote jusqu'à la cible, après avoir quitté la ligne de départ.
    if (isMirrored_) {
        target = LineSensor::mirrored(target);
    }

    bool hasLeftLine = false;
    pivot(side);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        LinePosition position = lineSensor_.getPosition();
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


bool Navigator::catchLine(LinePosition savedPosition, Side defaultSide) {
    // Pivote vers la ligne, du côté où elle a été vue (savedPosition),
    // sauf si elle est déjà sous le capteur.
    if (lineSensor_.getPosition() != LinePosition::LOST) {
        return true;
    }

    if (isMirrored_) {
        savedPosition = LineSensor::mirrored(savedPosition);
    }

    // Seules FAR et SLIGHT donnent un côté (décalage non nul) ; sinon, defaultSide.
    int8_t offset = LineSensor::toOffset(savedPosition);
    Side side = (offset > 0) ? Side::RIGHT : (offset < 0) ? Side::LEFT : defaultSide;
    return turnUntil(side);
}


LinePosition Navigator::getLinePosition() {
    return lineSensor_.getPosition();
}


void Navigator::scootOver(Side side, uint8_t nScoots) {
    // Décale le robot de côté, sans changer son cap, nScoots fois.
    bool isMovingRight = (side == Side::RIGHT) != isMirrored_;
    Side firstWheel = isMovingRight ? Side::LEFT : Side::RIGHT;
    Side secondWheel = isMovingRight ? Side::RIGHT : Side::LEFT;

    for (uint8_t scoot = 0; scoot < nScoots; scoot++) {
        driveOneWheel(firstWheel, Direction::FORWARD, SCOOT_STEP_MS);
        driveOneWheel(secondWheel, Direction::FORWARD, SCOOT_STEP_MS);
        driveOneWheel(firstWheel, Direction::BACKWARD, SCOOT_STEP_MS);
        driveOneWheel(secondWheel, Direction::BACKWARD, SCOOT_STEP_MS);
    }
}


void Navigator::turnFor(Side side, uint16_t durationMs) {
    pivot(side);
    Delay::wait(durationMs);
    stop();
}


ScanResult Navigator::scanForPole() {
    // Pivote jusqu'au poteau ou jusqu'à la prochaine ligne, et retourne ce qui a été trouvé.
    distanceSensor_.reset();
    bool hasLeftLine = false;
    uint8_t nLoops = 0;
    pivot(Side::RIGHT);
    for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
        bool isOnLine = (lineSensor_.getPosition() != LinePosition::LOST);
        if (!isOnLine) {
            hasLeftLine = true;
        } else if (hasLeftLine) {
            stop();
            return ScanResult::LINE_FOUND;
        }

        nLoops++;
        if (nLoops == 10) {   // Une mesure de distance toutes les 50 ms (le capteur en produit une toutes les ~40 ms).
            nLoops = 0;
            if (distanceSensor_.isObjectDetected()) {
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
    // Arrête le robot avec un freinage actif, puis marque une pause.
    switch (lastMotion_) {
        case Motion::FORWARD:
            leftWheel_.setDirection(Direction::BACKWARD);
            rightWheel_.setDirection(Direction::BACKWARD);
            break;
        case Motion::BACKWARD:
            leftWheel_.setDirection(Direction::FORWARD);
            rightWheel_.setDirection(Direction::FORWARD);
            break;
        case Motion::PIVOT_LEFT:
            leftWheel_.setDirection(Direction::FORWARD);
            rightWheel_.setDirection(Direction::BACKWARD);
            break;
        case Motion::PIVOT_RIGHT:
            leftWheel_.setDirection(Direction::BACKWARD);
            rightWheel_.setDirection(Direction::FORWARD);
            break;
        case Motion::STOPPED:   // Déjà arrêté : rien à freiner.
            break;
    }
    bool isMoving = (lastMotion_ != Motion::STOPPED);
    if (isMoving) {
        bool isStraight = (lastMotion_ == Motion::FORWARD || lastMotion_ == Motion::BACKWARD);
        uint8_t brakeSpeedPercent = isStraight ? speedPercent_ : pivotSpeedPercent_;
        leftWheel_.setSpeed(brakeSpeedPercent);
        rightWheel_.setSpeed(brakeSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
        Delay::wait(BRAKE_PULSE_MS);
    }
    leftWheel_.stop();
    rightWheel_.stop();
    lastMotion_ = Motion::STOPPED;

    // Seulement s'il bougeait : un stop() sur un robot déjà arrêté ne fait rien.
    if (isMoving) {
        Delay::wait(ACTION_PAUSE_MS);
    }
}


void Navigator::drive(uint8_t leftPercent, uint8_t rightPercent, Direction direction) {
    leftWheel_.setDirection(direction);
    rightWheel_.setDirection(direction);
    leftWheel_.setSpeed(leftPercent);
    rightWheel_.setSpeed(rightPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
    lastMotion_ = (direction == Direction::FORWARD) ? Motion::FORWARD : Motion::BACKWARD;
}


void Navigator::driveOneWheel(Side wheel, Direction direction, uint16_t durationMs) {
    // Fait tourner une seule roue pendant durationMs, sans freinage actif.
    Wheel& movingWheel = (wheel == Side::LEFT) ? leftWheel_ : rightWheel_;
    Wheel& stoppedWheel = (wheel == Side::LEFT) ? rightWheel_ : leftWheel_;

    stoppedWheel.stop();
    movingWheel.setDirection(direction);
    movingWheel.setSpeed(speedPercent_);
    Delay::wait(durationMs);
    movingWheel.stop();
    lastMotion_ = Motion::STOPPED;
}


void Navigator::pivot(Side side) {
    // Démarre un pivot sur place (côté inversé en miroir).
    bool isTurningLeft = (side == Side::LEFT) != isMirrored_;
    Motion motion = isTurningLeft ? Motion::PIVOT_LEFT : Motion::PIVOT_RIGHT;
    leftWheel_.setDirection(isTurningLeft ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel_.setDirection(isTurningLeft ? Direction::FORWARD : Direction::BACKWARD);

    // Au démarrage du pivot seulement : une impulsion à pleine puissance pendant 100 ms
    // pour vaincre la friction statique, puis la vitesse de pivot normale.
    if (lastMotion_ != motion) {
        leftWheel_.setSpeed(100);
        rightWheel_.setSpeed(100);
        Delay::wait(100);
    }
    leftWheel_.setSpeed(pivotSpeedPercent_);
    rightWheel_.setSpeed(pivotSpeedPercent_);
    lastMotion_ = motion;
}


void Navigator::correct(LinePosition position, LinePosition linePlacement) {
    // Ajuste la vitesse des roues pour ramener la ligne à la position voulue (linePlacement).
    int8_t offset = LineSensor::toOffset(position);
    if (position == LinePosition::LOST) {
        int8_t lastOffset = LineSensor::toOffset(lineSensor_.getLastKnownPosition());
        offset = (lastOffset < 0) ? -3 : (lastOffset > 0) ? 3 : 0;   // Au-delà des capteurs extrêmes (±2) : grand écart, pour tourner fort vers la ligne.
    }
    int8_t error = offset - LineSensor::toOffset(linePlacement);

    // Vitesse de la roue intérieure : la moitié pour un petit écart, le tiers pour un grand.
    uint8_t innerSpeedPercent = (error == 1 || error == -1) ? speedPercent_ / 2 : speedPercent_ / 3;

    if (error < 0) {
        drive(innerSpeedPercent, speedPercent_);   // Ligne trop à gauche : tourner à gauche.
    } else if (error > 0) {
        drive(speedPercent_, innerSpeedPercent);   // Ligne trop à droite : tourner à droite.
    } else {
        drive(speedPercent_, speedPercent_);       // Ligne à la position voulue : tout droit.
    }
}
