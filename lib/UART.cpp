
/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Macklouf
 * Date : 2026-10-26
 * Description : Communication UART permettant d'envoyer
 * du texte et des nombres vers un ordinateur.
 */

#include "UART.hpp"
#include <avr/io.h>
#include <stdlib.h>

#define F_CPU 8000000UL
#define BAUD_RATE 2400UL

void UART::initialize() {
    UBRR0H = 0;
    UBRR0L = F_CPU / (16UL * BAUD_RATE) - 1;

    UCSR0A = 0;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void UART::sendCharacter(char character) {
    while (!(UCSR0A & (1 << UDRE0))) {
    }

    UDR0 = character;
}

void UART::send(const char* text) {
    while (*text != '\0') {
        sendCharacter(*text);
        text++;
    }
}

void UART::send(uint16_t number) {
    char buffer[6];

    utoa(number, buffer, 10);

    send(buffer);
}
