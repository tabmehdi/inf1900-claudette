/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-11-21
 * Description : Programme de test de la détection d'un poteau.
 *   À chaque appui sur Interrupt : le robot pivote lentement vers la gauche
 *   en cherchant le poteau (moyenne mobile du capteur de distance), s'arrête,
 *   attend 1 s, joue 3 sons de 500 ms séparés de 250 ms, puis fait clignoter
 *   la DEL à 4 Hz pendant 2 s, et attend 2 s.
 *   Poteau détecté : sons aigus et DEL verte. Aucun poteau : sons graves et DEL rouge.
 * Matériel : DEL PA0-PA1 ; distance PA2 ; Maker Line PA3-PA7 ;
 *   roue gauche PB2 (direction) et PB3 (PWM) ; roue droite PB5 (direction) et PB4 (PWM) ;
 *   Interrupt PD2 (cavalier IntEN) ; piézo PD5 (OC1A) et PD4 (masse).
 */

#include <avr/io.h>
#include "LED.hpp"
#include "Sound.hpp"
#include "Wheel.hpp"
#include "Delay.hpp"
#include "LineSensor.hpp"
#include "DistanceSensor.hpp"
#include "Navigator.hpp"

namespace {
constexpr Note FOUND_NOTE = Note::A5;          // aigu : poteau détecté (énoncé)
constexpr Note MISSING_NOTE = Note::A3;        // grave : aucun poteau (énoncé)
constexpr uint8_t BEEP_COUNT = 3;
constexpr uint16_t BEEP_MS = 500;
constexpr uint16_t BEEP_PAUSE_MS = 250;
constexpr uint8_t BLINK_COUNT = 8;             // 4 Hz pendant 2 s
constexpr uint16_t BLINK_HALF_PERIOD_MS = 125;
constexpr uint16_t WAIT_BEFORE_SIGNAL_MS = 1000;
constexpr uint16_t WAIT_AFTER_SIGNAL_MS = 2000;
constexpr uint16_t DEBOUNCE_MS = 30;
}

void waitForInterrupt()
{
    while (!(PIND & (1 << PD2))) {}   // attendre l'appui (Interrupt est actif haut)
    Delay::wait(DEBOUNCE_MS);
    while (PIND & (1 << PD2)) {}      // attendre le relâchement
    Delay::wait(DEBOUNCE_MS);
}

void playBeeps(Sound& sound, Note note)
{
    for (uint8_t i = 0; i < BEEP_COUNT; i++) {
        sound.play(note);
        Delay::wait(BEEP_MS);
        sound.stop();
        if (i < BEEP_COUNT - 1) {
            Delay::wait(BEEP_PAUSE_MS);
        }
    }
}

void blink(LED& led, Color color)
{
    for (uint8_t i = 0; i < BLINK_COUNT; i++) {
        led.setColor(color);
        Delay::wait(BLINK_HALF_PERIOD_MS);
        led.setColor(Color::NONE);
        Delay::wait(BLINK_HALF_PERIOD_MS);
    }
}

void signalResult(LED& led, Sound& sound, bool isPoleFound)
{
    playBeeps(sound, isPoleFound ? FOUND_NOTE : MISSING_NOTE);
    blink(led, isPoleFound ? Color::GREEN : Color::RED);
}

int main()
{
    DDRD &= ~(1 << PD2);

    LED led(&DDRA, &PORTA, PA0, PA1);
    Sound sound(&DDRD, &PORTD, PD4);
    Wheel leftWheel(Channel::A, &DDRB, &PORTB, PB2);
    Wheel rightWheel(Channel::B, &DDRB, &PORTB, PB5);
    LineSensor lineSensor(&DDRA, &PINA, PA3);
    DistanceSensor distanceSensor(PA2);
    Navigator navigator(leftWheel, rightWheel, lineSensor, distanceSensor);

    while (true) {
        waitForInterrupt();

        bool isPoleFound = navigator.pointToPole(Side::LEFT);

        Delay::wait(WAIT_BEFORE_SIGNAL_MS);
        signalResult(led, sound, isPoleFound);
        Delay::wait(WAIT_AFTER_SIGNAL_MS);
    }
}