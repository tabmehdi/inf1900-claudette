/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-24
 * Description : Implémentation de Signals (voir Signals.hpp).
 */

#include "Signals.hpp"
#include "Delay.hpp"

Signals::Signals(LED& led, Sound& sound)
    : led(led), sound(sound)
{
}

void Signals::confirmChoice(Color color)
{
    // Confirmation d'un choix (énoncé) : DEL à 4 Hz pendant 2 s, soit 8 fois 125 ms.
    blink(color, 125, 8);
}

void Signals::showReady()
{
    // Un seul cycle d'ambre (10 ms) : à appeler en boucle pour garder la DEL ambre.
    led.setColor(Color::AMBER);
}

void Signals::pole(bool isPoleFound)
{
    // Séquence de l'énoncé : attendre 1 s, 3 sons de 500 ms séparés de 250 ms
    // (aigus si poteau, graves sinon), DEL à 4 Hz pendant 2 s, puis attendre 2 s.
    Delay::wait(1000);
    Note note = isPoleFound ? Note::A5 : Note::A3;
    for (uint8_t i = 0; i < 3; i++) {
        sound.play(note, 500);
        if (i < 2) {
            Delay::wait(250);
        }
    }
    blink(isPoleFound ? Color::GREEN : Color::RED, 125, 8);
    Delay::wait(2000);
}

void Signals::failedStep(uint8_t step)
{
    // Clignote le numéro de l'étape en rouge, 3 fois de suite, avec une pause entre chaque.
    for (uint8_t repeat = 0; repeat < 3; repeat++) {
        blink(Color::RED, 250, step);
        Delay::wait(1500);
    }
}

void Signals::off()
{
    led.setColor(Color::NONE);
}

void Signals::blink(Color color, uint16_t halfPeriodMs, uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        led.setColor(color, halfPeriodMs);   // allumée pendant halfPeriodMs, puis éteinte
        Delay::wait(halfPeriodMs);
    }
}