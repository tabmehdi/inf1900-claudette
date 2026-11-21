/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Description : Teste le câblage du robot du projet final.
 *   1. DEL : rouge, vert, puis ambre (1 s chacune).
 *   2. Piézo : une note grave, puis une note aiguë.
 *   3. Roues : gauche avant puis arrière, droite avant puis arrière.
 *   4. En boucle : affiche par UART le Maker Line, le capteur de distance
 *      et les deux boutons ; la DEL devient verte (blanc) ou rouge (Interrupt).
 * Matériel : DEL PA0-PA1 ; distance PA2 ; Maker Line D1-D5 sur PA3-PA7 ;
 *   PWM PB3 (OC0A) et PB4 (OC0B) ; directions PB2 et PB5 ;
 *   piézo PD5 (OC1A) et PD4 (masse) ; Interrupt PD2 ; bouton blanc PD3.
 */

#include <avr/io.h>
#include "LED.hpp"
#include "Sound.hpp"
#include "Wheel.hpp"
#include "Delay.hpp"
#include "UART.hpp"
#include "can.h"

namespace {
constexpr uint8_t LINE_FIRST_PIN = PA3;
constexpr uint8_t LINE_SENSOR_COUNT = 5;
constexpr uint8_t LINE_MASK = 0b11111;
constexpr uint8_t DISTANCE_CHANNEL = PA2;
constexpr uint16_t STEP_MS = 1000;
constexpr uint16_t NOTE_MS = 500;
constexpr uint16_t AMBER_CYCLE_MS = 10;
constexpr uint8_t TEST_SPEED_PERCENT = 60;
constexpr uint16_t REFRESH_MS = 300;
}

void testLed(LED& led)
{
    UART::send("Test DEL : rouge, vert, ambre\r\n");
    led.setColor(Color::RED);
    Delay::wait(STEP_MS);
    led.setColor(Color::GREEN);
    Delay::wait(STEP_MS);
    // L'ambre alterne rouge et vert : un appel = un cycle de 10 ms.
    for (uint16_t i = 0; i < STEP_MS / AMBER_CYCLE_MS; i++) {
        led.setColor(Color::AMBER);
    }
    led.setColor(Color::NONE);
}

void testSound(Sound& sound)
{
    UART::send("Test piezo : grave, aigu\r\n");
    sound.play(Note::A3);
    Delay::wait(NOTE_MS);
    sound.play(Note::A5);
    Delay::wait(NOTE_MS);
    sound.stop();
}

void testWheel(Wheel& wheel, const char* name)
{
    UART::send(name);
    UART::send(" : avant, puis arriere\r\n");
    wheel.setDirection(Direction::FORWARD);
    wheel.setSpeed(TEST_SPEED_PERCENT);
    Delay::wait(STEP_MS);
    wheel.setDirection(Direction::BACKWARD);
    Delay::wait(STEP_MS);
    wheel.stop();
}

void printLineSensor()
{
    uint8_t bits = (PINA >> LINE_FIRST_PIN) & LINE_MASK;
    char text[LINE_SENSOR_COUNT + 1];
    for (uint8_t i = 0; i < LINE_SENSOR_COUNT; i++) {
        text[i] = (bits & (1 << i)) ? '1' : '0';   // text[0] = D1 (gauche)
    }
    text[LINE_SENSOR_COUNT] = '\0';
    UART::send("Ligne D1-D5 : ");
    UART::send(text);
}

int main()
{
    UART::initialize();

    DDRA &= ~((LINE_MASK << LINE_FIRST_PIN) | (1 << DISTANCE_CHANNEL));
    DDRD &= ~((1 << PD2) | (1 << PD3));
    PORTD |= (1 << PD3);   // pull-up interne du bouton blanc (actif bas)

    LED led(&DDRA, &PORTA, PA0, PA1);
    Sound sound(&DDRD, &PORTD, PD4);
    Wheel leftWheel(Channel::A, &DDRB, &PORTB, PB2);
    Wheel rightWheel(Channel::B, &DDRB, &PORTB, PB5);
    can converter;

    testLed(led);
    testSound(sound);
    testWheel(leftWheel, "Roue gauche");
    testWheel(rightWheel, "Roue droite");

    UART::send("Lecture des capteurs en continu\r\n");
    while (true) {
        bool isWhitePressed = !(PIND & (1 << PD3));
        bool isInterruptPressed = PIND & (1 << PD2);

        printLineSensor();
        UART::send("  Distance : ");
        UART::send(converter.lecture(DISTANCE_CHANNEL));
        UART::send(isWhitePressed ? "  Blanc : oui" : "  Blanc : non");
        UART::send(isInterruptPressed ? "  Interrupt : oui\r\n" : "  Interrupt : non\r\n");

        if (isWhitePressed) {
            led.setColor(Color::GREEN);
        } else if (isInterruptPressed) {
            led.setColor(Color::RED);
        } else {
            led.setColor(Color::NONE);
        }
        Delay::wait(REFRESH_MS);
    }
}