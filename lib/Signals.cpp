/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-23
 * Description : Implémentation de Signals (voir Signals.hpp).
 */

#include "Signals.hpp"
#include "Delay.hpp"

Signals::Signals(LED& led, Sound& sound)
    : led(led), sound(sound)
{
}

void Signals::pole(bool isPoleFound)
{
    // Séquence de l'énoncé : attendre 1 s, 3 sons (aigus si poteau, graves sinon),
    // DEL à 4 Hz pendant 2 s (8 clignotements de 125 ms), puis attendre 2 s.
    Delay::wait(1000);
    playBeeps(isPoleFound ? Note::A5 : Note::A3);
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

void Signals::ready()
{
    led.setColor(Color::GREEN);
}

void Signals::off()
{
    led.setColor(Color::NONE);
}

void Signals::blink(Color color, uint16_t halfPeriodMs, uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        led.setColor(color);
        Delay::wait(halfPeriodMs);
        led.setColor(Color::NONE);
        Delay::wait(halfPeriodMs);
    }
}

void Signals::playBeeps(Note note)
{
    // 3 sons de 500 ms séparés de 250 ms (énoncé)
    for (uint8_t i = 0; i < 3; i++) {
        sound.play(note);
        Delay::wait(500);
        sound.stop();
        if (i < 2) {
            Delay::wait(250);
        }
    }
}