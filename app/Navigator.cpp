// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-25
// Description : Implémentation de Navigator (voir Navigator.hpp).
// Matériel : voir Navigator.hpp.

#include "Navigator.hpp"
#include "Delay.hpp"

namespace {
constexpr uint8_t RIGHT_WHEEL_RATIO_PERCENT = 100;   // Vitesse de la roue droite par rapport à la gauche (à calibrer au besoin).
constexpr uint16_t LOOP_PERIOD_MS = 5;               // Période de lecture du suiveur de ligne.
constexpr uint16_t TIMEOUT_MS = 10000;               // Délai maximal avant d'abandonner une action.

// alignTo() (à calibrer).
constexpr uint16_t ALIGN_TOLERANCE_MS = 30;          // Écart maximal accepté entre le premier contact et la cible.
constexpr uint16_t ALIGN_STEP_MS = 20;               // Durée d'un petit pas de pivot.
constexpr uint8_t ALIGN_MAX_TRIES = 8;               // Nombre maximal d'essais avant d'abandonner.

// scootOver() (à calibrer).
constexpr uint16_t SCOOT_STEP_MS = 700;              // Durée de chaque pas d'une seule roue.
}


Navigator::Navigator(Wheel& leftWheel, Wheel& rightWheel,
                     LineSensor& lineSensor, DistanceSensor& distanceSensor)
    : leftWheel_(leftWheel), rightWheel_(rightWheel), lineSensor_(lineSensor),
      distanceSensor_(distanceSensor), isMirrored_(false),
      speedPercent_(65), pivotSpeedPercent_(50),   // Vitesses en ligne droite et en pivot (à calibrer).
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
    // Met le robot d'équerre sur une ligne perpendiculaire, jusqu'à lire target :
    // CROSSING (11111), CORNER_LEFT (00111, ligne à gauche) ou CORNER_RIGHT (11100, ligne à droite).
    // direction : sens de l'approche. FORWARD : la ligne est devant le capteur ;
    // BACKWARD : la ligne est derrière le capteur, le robot recule vers elle.
    // Une ligne sous le milieu du capteur (CENTER, SLIGHT_LEFT, SLIGHT_RIGHT) est ignorée,
    // comme LOST : c'est la ligne suivie dans le sens de la marche, pas la ligne perpendiculaire.
    // En roulant tout droit vers la ligne, le temps entre le premier contact et target mesure
    // l'angle du robot. Court : aligné. Sinon : repasser du côté de départ de la ligne,
    // pivoter d'un petit pas, puis recommencer.
    // Le côté qui touche en premier est en avance dans le sens de l'approche :
    //   en avançant, pivoter vers ce côté (ligne vue à gauche : petit pivot à gauche) ;
    //   en reculant, pivoter vers l'autre côté (ligne vue à gauche : petit pivot à droite).
    // En miroir, seule la cible est inversée (CORNER_LEFT <-> CORNER_RIGHT) ; le côté du pas
    // suit ce que le capteur voit physiquement.
    if (isMirrored_) {
        target = LineSensor::mirrored(target);
    }

    bool isForward = (direction == Direction::FORWARD);
    Direction retreat = isForward ? Direction::BACKWARD : Direction::FORWARD;

    // Aucune ligne perpendiculaire sous le capteur.
    auto isNoLine = [](LinePosition position) {
        return position == LinePosition::LOST
            || position == LinePosition::CENTER
            || position == LinePosition::SLIGHT_LEFT
            || position == LinePosition::SLIGHT_RIGHT;
    };

    // Rouler dans un sens jusqu'à voir (isLineWanted) ou ne plus voir la ligne perpendiculaire.
    auto driveUntilLine = [&](Direction driveDirection, bool isLineWanted) {
        drive(speedPercent_, speedPercent_, driveDirection);
        for (uint16_t elapsedMs = 0; elapsedMs < TIMEOUT_MS; elapsedMs += LOOP_PERIOD_MS) {
            if (isNoLine(lineSensor_.getPosition()) != isLineWanted) {
                break;
            }
            Delay::wait(LOOP_PERIOD_MS);
        }
        stop();
    };

    if (!isNoLine(lineSensor_.getPosition())) {
        driveUntilLine(retreat, false);   // Se placer du côté de départ de la ligne.
    }

    for (uint8_t nTries = 0; nTries < ALIGN_MAX_TRIES; nTries++) {
        // Rouler vers la ligne jusqu'au premier contact.
        drive(speedPercent_, speedPercent_, direction);
        LinePosition position = lineSensor_.getPosition();
        for (uint16_t elapsedMs = 0; isNoLine(position) && elapsedMs < TIMEOUT_MS; elapsedMs++) {
            Delay::wait(1);
            position = lineSensor_.getPosition();
        }
        if (isNoLine(position)) {
            stop();
            return false;   // Aucune ligne dans le sens de l'approche.
        }

        bool isLeftFirst = (position == LinePosition::FAR_LEFT
                         || position == LinePosition::CORNER_LEFT);
        bool isRightFirst = (position == LinePosition::FAR_RIGHT
                          || position == LinePosition::CORNER_RIGHT);

        // Mesurer le temps jusqu'à la cible (ou jusqu'à ne plus voir la ligne).
        uint16_t gapMs = 0;
        while (position != target && !isNoLine(position) && gapMs < TIMEOUT_MS) {
            Delay::wait(1);
            gapMs++;
            position = lineSensor_.getPosition();
        }
        stop();

        if (position == target && gapMs <= ALIGN_TOLERANCE_MS) {
            return true;   // Les capteurs ont touché presque en même temps : aligné.
        }

        // Repasser du côté de départ (le robot est sur la ligne, ou l'a dépassée).
        if (isNoLine(lineSensor_.getPosition())) {
            driveUntilLine(retreat, true);    // Ligne dépassée : revenir dessus.
        }
        driveUntilLine(retreat, false);

        // Petit pas de pivot (voir le sens plus haut).
        // pivot() inverse le côté en miroir : on passe le côté opposé pour l'annuler.
        if (isLeftFirst || isRightFirst) {
            bool isTurningLeft = isForward ? isLeftFirst : isRightFirst;
            Side side = (isTurningLeft != isMirrored_) ? Side::LEFT : Side::RIGHT;
            turnFor(side, ALIGN_STEP_MS);
        }
    }
    return false;
}


bool Navigator::driveUntil(LinePosition target, uint16_t maxTimeMs, Direction direction) {
    // Rouler tout droit (vers l'avant par défaut, ou vers l'arrière) jusqu'à la cible.
    // Le capteur est à l'avant : en reculant, le robot a déjà passé la ligne
    // quand le capteur la voit.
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
    // Le robot est souvent encore sur l'ancienne ligne : il doit d'abord la
    // perdre (LOST) avant d'accepter la cible, sinon il s'arrêterait tout de suite.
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
    // Rattrape la ligne après un driveUntil() suivi d'un driveFor().
    // Si un capteur voit déjà une ligne : ne pas tourner (turnUntil attendrait d'abord
    // LOST et ferait sortir le robot de la ligne qu'il doit suivre).
    // Sinon, pivoter du côté où la ligne a été vue juste après le driveUntil() :
    // à droite (FAR_RIGHT, SLIGHT_RIGHT, CORNER_RIGHT), à gauche (FAR_LEFT, SLIGHT_LEFT, CORNER_LEFT),
    // ou vers defaultSide si le motif ne donne pas de côté (CENTER, CROSSING, UNKNOWN, LOST) ;
    // puis s'arrêter sur la première ligne touchée.
    // En miroir, savedPosition vient du capteur (jamais inversée) : on l'inverse ici pour la
    // comparer aux côtés tels qu'écrits ; le côté du pivot (et defaultSide) est inversé par turnUntil.
    if (lineSensor_.getPosition() != LinePosition::LOST) {
        return true;
    }

    if (isMirrored_) {
        savedPosition = LineSensor::mirrored(savedPosition);
    }

    Side side = defaultSide;
    switch (savedPosition) {
        case LinePosition::FAR_RIGHT:
        case LinePosition::SLIGHT_RIGHT:
        // case LinePosition::CORNER_RIGHT:
            side = Side::RIGHT;
            break;
        case LinePosition::FAR_LEFT:
        case LinePosition::SLIGHT_LEFT:
        // case LinePosition::CORNER_LEFT:
            side = Side::LEFT;
            break;
        default:   // CENTER, CROSSING, UNKNOWN, LOST : aucun côté, on suit le trajet.
            break;
    }
    return turnUntil(side);
}


LinePosition Navigator::getLinePosition() {
    return lineSensor_.getPosition();
}


void Navigator::scootOver(Side side, uint8_t nScoots) {
    // Déplace le robot de côté, sans changer son cap, nScoots fois. Chaque décalage se fait
    // en 4 pas d'une seule roue : première roue en avant, seconde en avant,
    // première en arrière, seconde en arrière.
    // Commencer par la roue gauche décale le robot vers la droite, et inversement.
    // En miroir, le côté est inversé, comme pour les pivots.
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
    // Pivote vers la droite (vers la gauche en miroir) et s'arrête sur le poteau,
    // ou sur la prochaine ligne vue après avoir quitté la ligne de départ.
    // La ligne est lue toutes les 5 ms pour ne pas la manquer ; la distance,
    // une fois sur 10 (toutes les 50 ms), car le capteur ne fait une nouvelle
    // mesure que toutes les ~40 ms.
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
        if (nLoops == 10) {   // Une mesure de distance tous les 10 tours de 5 ms, soit toutes les 50 ms (le capteur en produit une toutes les ~40 ms).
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
    // Freinage actif : une courte impulsion dans le sens opposé au dernier mouvement
    // annule l'élan du robot, au lieu de le laisser rouler sur sa lancée.
    switch (lastMotion_) {
        case Motion::FORWARD:
            leftWheel_.setDirection(Direction::BACKWARD);
            rightWheel_.setDirection(Direction::BACKWARD);
            break;
        case Motion::BACKWARD:      // Freiner une marche arrière : pousser vers l'avant.
            leftWheel_.setDirection(Direction::FORWARD);
            rightWheel_.setDirection(Direction::FORWARD);
            break;
        case Motion::PIVOT_LEFT:    // Freiner un pivot à gauche : pousser vers la droite.
            leftWheel_.setDirection(Direction::FORWARD);
            rightWheel_.setDirection(Direction::BACKWARD);
            break;
        case Motion::PIVOT_RIGHT:   // Freiner un pivot à droite : pousser vers la gauche.
            leftWheel_.setDirection(Direction::BACKWARD);
            rightWheel_.setDirection(Direction::FORWARD);
            break;
        case Motion::STOPPED:       // Déjà arrêté : rien à freiner.
            break;
    }
    bool isMoving = (lastMotion_ != Motion::STOPPED);
    if (isMoving) {
        bool isStraight = (lastMotion_ == Motion::FORWARD || lastMotion_ == Motion::BACKWARD);
        uint8_t brakeSpeedPercent = isStraight ? speedPercent_ : pivotSpeedPercent_;
        leftWheel_.setSpeed(brakeSpeedPercent);
        rightWheel_.setSpeed(brakeSpeedPercent * RIGHT_WHEEL_RATIO_PERCENT / 100);
        Delay::wait(170);           // Impulsion de freinage, mesurée à 50 % en ligne droite et en pivot (piles NiMH).
    }
    leftWheel_.stop();
    rightWheel_.stop();
    lastMotion_ = Motion::STOPPED;

    // Pause de 500 ms après chaque action, pour que le robot soit immobile avant la suivante.
    // Seulement s'il bougeait : un stop() sur un robot déjà arrêté ne fait rien.
    if (isMoving) {
        Delay::wait(500);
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
    // Fait tourner une seule roue (côté physique, jamais inversé en miroir) à la vitesse
    // normale (speedPercent_) pendant durationMs ; l'autre roue reste arrêtée. Arrêt sans freinage actif
    // (l'impulsion de stop() pousserait les deux roues).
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
    // En miroir, gauche et droite s'échangent.
    bool isTurningLeft = (side == Side::LEFT) != isMirrored_;
    Motion motion = isTurningLeft ? Motion::PIVOT_LEFT : Motion::PIVOT_RIGHT;
    leftWheel_.setDirection(isTurningLeft ? Direction::BACKWARD : Direction::FORWARD);
    rightWheel_.setDirection(isTurningLeft ? Direction::FORWARD : Direction::BACKWARD);

    // Au démarrage du pivot seulement : une impulsion à pleine puissance pendant 100 ms
    // pour vaincre la friction statique, puis la vitesse de pivot normale.
    if (lastMotion_ != motion) {
        leftWheel_.setSpeed(100);
        rightWheel_.setSpeed(100);
        Delay::wait(100);   // Durée de l'impulsion de démarrage.
    }
    leftWheel_.setSpeed(pivotSpeedPercent_);
    rightWheel_.setSpeed(pivotSpeedPercent_);
    lastMotion_ = motion;
}


void Navigator::correct(LinePosition position, LinePosition linePlacement) {
    // Compare la position de la ligne à la position voulue (le centre par défaut,
    // ou un côté pour longer la ligne). Petit écart : la roue du côté de la ligne
    // passe à mi-vitesse ; grand écart (ligne loin ou perdue) : elle s'arrête,
    // pour tourner plus fort vers la ligne.
    // Ligne perdue : elle est sortie du côté où on l'a vue en dernier.
    // Le paramètre position vient du capteur : il n'est jamais inversé. Le paramètre
    // linePlacement est déjà inversé par followUntil si le robot est en miroir.
    int8_t offset = LineSensor::toOffset(position);
    if (position == LinePosition::LOST) {
        int8_t lastOffset = LineSensor::toOffset(lineSensor_.getLastKnownPosition());
        offset = (lastOffset < 0) ? -3 : (lastOffset > 0) ? 3 : 0;   // Au-delà des capteurs extrêmes (±2) : grand écart, pour tourner fort vers la ligne.
    }
    int8_t error = offset - LineSensor::toOffset(linePlacement);

    // Vitesse de la roue intérieure : mi-vitesse pour un petit écart, arrêt pour un grand.
    uint8_t innerSpeedPercent = (error == 1 || error == -1) ? speedPercent_ / 2 : speedPercent_ / 3;

    if (error < 0) {
        drive(innerSpeedPercent, speedPercent_);   // Ligne trop à gauche : tourner à gauche.
    } else if (error > 0) {
        drive(speedPercent_, innerSpeedPercent);   // Ligne trop à droite : tourner à droite.
    } else {
        drive(speedPercent_, speedPercent_);       // Ligne à la position voulue : tout droit.
    }
}
