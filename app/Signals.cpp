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
    // Confirmation d'un choix (énoncé) : DEL à 4 Hz pendant 2 s, soit 8 fois 125 ms.
    blink(color, 125, 8);
}


void Signals::ready(Button& interruptButton) {
    // Prêt (énoncé) : DEL ambre jusqu'à un appui complet sur Interrupt,
    // puis DEL éteinte et attente de 2 s.
    // Chaque setColor(AMBER) ne fait qu'un cycle de 10 ms : on le répète en boucle.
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
    // Séquence de l'énoncé : attendre 1 s, puis EN MÊME TEMPS pendant 2 s :
    // 3 sons de 500 ms séparés de 250 ms (aigus si poteau, graves sinon)
    // et DEL à 4 Hz ; puis attendre 2 s.
    // Les 2 s sont découpées en 16 tranches de 125 ms :
    //   son  : allumé aux tranches 0-3, 6-9 et 12-15 (500 ms allumé, 250 ms éteint)
    //   DEL  : allumée aux tranches paires (125 ms allumée, 125 ms éteinte = 4 Hz)
    // Le son est lancé sans durée (non bloquant) pour que la DEL clignote pendant qu'il joue.

    Delay::wait(500);                             // Avec les 500 ms de Navigator::stop() juste avant, cela fait 1 s après l'arrêt.
    Note note = isPoleFound ? Note::A5 : Note::A3;
    Color color = isPoleFound ? Color::GREEN : Color::RED;
    for (uint8_t slot = 0; slot < 16; slot++) {   // Les 2 s de la séquence, en 16 tranches de 125 ms.
        if (slot == 0 || slot == 6 || slot == 12) {
            sound_.play(note);                    // Début d'un son de 500 ms.
        } else if (slot == 4 || slot == 10) {
            sound_.stop();                        // Début d'une pause de 250 ms.
        }

        if (slot % 2 == 0) {
            led_.setColor(color, 125);   // Allumée 125 ms, puis éteinte.
        } else {
            Delay::wait(125);            // Éteinte 125 ms.
        }
    }
    sound_.stop();
    Delay::wait(2000);
}


void Signals::parking(Button& interrupt) {
    // Stationnement (énoncé) : alterner rouge/vert à 8 Hz (un cycle rouge + vert toutes les 125 ms)
    // jusqu'au bouton Interrupt, puis DEL éteinte et attente de 2 s.
    while (!interrupt.isPressed()) {
        led_.setColor(Color::RED, 62);   // Rouge 62 ms + vert 63 ms = un cycle de 125 ms (8 Hz).
        led_.setColor(Color::GREEN, 63);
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
