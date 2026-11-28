/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Implémentation de Signals (voir Signals.hpp).
 * Matériel : voir Signals.hpp.
 */

#include "Signals.hpp"
#include "Delay.hpp"

Signals::Signals(LED& led, Sound& sound)
    : led(led), sound(sound) {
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
        led.setColor(Color::AMBER);
    }
    while (!interruptButton.isReleased()) {
        led.setColor(Color::AMBER);
    }
    off();
    Delay::wait(2000);
}

void Signals::pole(bool isPoleFound) {
    // Séquence de l'énoncé : attendre 1 s, puis EN MÊME TEMPS pendant 2 s :
    // 3 sons de 500 ms séparés de 250 ms (aigus si poteau, graves sinon)
    // et DEL à 4 Hz ; puis attendre 2 s.
    // Les 2 s sont découpées en 16 tranches de 125 ms :
    //   son  : allumé aux tranches 0-3, 6-9 et 12-15 (500 ms on, 250 ms off)
    //   DEL  : allumée aux tranches paires (125 ms on, 125 ms off = 4 Hz)
    // Le son est lancé sans durée (non bloquant) pour que la DEL clignote pendant qu'il joue.
    constexpr uint16_t SLOT_MS = 125;
    constexpr uint8_t SLOT_COUNT = 16;

    Delay::wait(1000);
    Note note = isPoleFound ? Note::A5 : Note::A3;
    Color color = isPoleFound ? Color::GREEN : Color::RED;
    for (uint8_t slot = 0; slot < SLOT_COUNT; slot++) {
        if (slot == 0 || slot == 6 || slot == 12) {
            sound.play(note);   // début d'un son de 500 ms
        } else if (slot == 4 || slot == 10) {
            sound.stop();       // début d'une pause de 250 ms
        }

        if (slot % 2 == 0) {
            led.setColor(color, SLOT_MS);   // allumée 125 ms, puis éteinte
        } else {
            Delay::wait(SLOT_MS);
        }
    }
    sound.stop();
    Delay::wait(2000);
}

void Signals::parking(Button& interrupt) {
    // Stationnement (énoncé) : alterner rouge/vert à 8 Hz (un cycle rouge + vert toutes les 125 ms)
    // jusqu'au bouton Interrupt, puis DEL éteinte et attente de 2 s.
    while (!interrupt.isPressed()) {
        led.setColor(Color::RED, 62);
        led.setColor(Color::GREEN, 63);
    }
    while (!interrupt.isReleased()) {}
    off();
    Delay::wait(2000);
}

void Signals::arrival(uint8_t poleCount) {
    // Arrivée (énoncé) : attendre 1 s, puis en boucle : rouge 1 s, éteinte 1 s,
    // vert à 1 Hz pendant X s (X = nombre de poteaux détectés), éteinte 500 ms.
    Delay::wait(1000);
    while (true) {
        led.setColor(Color::RED, 1000);
        Delay::wait(1000);
        blink(Color::GREEN, 500, poleCount);
        Delay::wait(500);
    }
}

void Signals::failedStep(uint8_t step) {
    // Débogage seulement (hors énoncé) : clignote le numéro de l'étape en rouge,
    // 3 fois de suite, avec une pause entre chaque.
    for (uint8_t repeat = 0; repeat < 3; repeat++) {
        blink(Color::RED, 250, step);
        Delay::wait(1500);
    }
}

void Signals::off() {
    led.setColor(Color::NONE);
}

void Signals::blink(Color color, uint16_t halfPeriodMs, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        led.setColor(color, halfPeriodMs);   // allumée pendant halfPeriodMs, puis éteinte
        Delay::wait(halfPeriodMs);
    }
}
