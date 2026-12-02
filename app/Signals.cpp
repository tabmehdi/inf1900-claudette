// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-24
// Description : Implémentation de Signals (voir Signals.hpp).
// Matériel : voir Signals.hpp.

#include "Signals.hpp"
#include "Delay.hpp"

Signals::Signals(LED& led, Sound& sound)
    : led_(led), sound_(sound) {
}


void Signals::confirmChoice(Color color) {
    // Confirme un choix : DEL à 4 Hz pendant 2 s.
    blink(color, 125, 8);
}


void Signals::ready(Button& interruptButton) {
    // État prêt : DEL ambre jusqu'à un appui sur Interrupt, puis 2 s d'attente.
    while (!interruptButton.isPressed()) {
        led_.setColor(Color::AMBER);
    }
    while (!interruptButton.isReleased()) {
        led_.setColor(Color::AMBER);
    }
    off();
    Delay::wait(2000);
}


void Signals::pole(bool isPoleFound) {
    // Signale le résultat d'une détection (sons et DEL de l'énoncé), puis attend 2 s.
    // Les 2 s sont découpées en 16 tranches de 125 ms : son aux tranches 0-3, 6-9 et 12-15,
    // DEL aux tranches paires.

    Delay::wait(500);            // Avec les 500 ms de Navigator::stop() juste avant, cela fait 1 s après l'arrêt.
    Note note = isPoleFound ? Note::A5 : Note::A3;
    Color color = isPoleFound ? Color::GREEN : Color::RED;
    for (uint8_t slot = 0; slot < 16; slot++) {
        if (slot == 0 || slot == 6 || slot == 12) {
            sound_.play(note);   // Début d'un son de 500 ms.
        } else if (slot == 4 || slot == 10) {
            sound_.stop();       // Début d'une pause de 250 ms.
        }

        if (slot % 2 == 0) {
            led_.setColor(color, 125);
        } else {
            Delay::wait(125);
        }
    }
    sound_.stop();
    Delay::wait(2000);
}


void Signals::parking(Button& interrupt) {
    // Stationnement : alterne rouge et vert à 8 Hz jusqu'à un appui sur Interrupt,
    // puis 2 s d'attente.
    while (!interrupt.isPressed()) {
        led_.setColor(Color::RED, 125);     // 4 fois rouge et 4 fois vert par seconde, en alternance :
        led_.setColor(Color::GREEN, 125);   // un changement de couleur toutes les 125 ms (8 Hz).
    }
    while (!interrupt.isReleased()) {}
    off();
    Delay::wait(2000);
}


void Signals::arrival(uint8_t nPoles) {
    // Arrivée (énoncé) : attendre 1 s, puis en boucle : rouge 1 s, éteinte 1 s,
    // vert à 1 Hz pendant X s (X = nombre de poteaux détectés), éteinte 500 ms.
    Delay::wait(500);   // Avec les 500 ms de Navigator::stop() juste avant, cela fait 1 s après l'arrêt.
    while (true) {
        led_.setColor(Color::RED, 1000);
        Delay::wait(1000);
        blink(Color::GREEN, 500, nPoles);
        Delay::wait(500);
    }
}


void Signals::off() {
    led_.setColor(Color::NONE);
}


void Signals::blink(Color color, uint16_t halfPeriodMs, uint8_t nBlinks) {
    for (uint8_t i = 0; i < nBlinks; i++) {
        led_.setColor(color, halfPeriodMs);   // Allumée pendant halfPeriodMs, puis éteinte.
        Delay::wait(halfPeriodMs);
    }
}
