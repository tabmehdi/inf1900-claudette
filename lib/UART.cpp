// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-26
// Description : Communication UART permettant d'envoyer
//               du texte et des nombres vers un ordinateur.
// Matériel : voir UART.hpp.

#include "UART.hpp"
#include <avr/io.h>
#include <stdlib.h>

namespace {
constexpr uint32_t BAUD_RATE = 2400;

// UBRR0 = F_CPU / (16 * baud) - 1 = 8 000 000 / (16 * 2400) - 1 = 207 (fiche technique, section USART, mode normal).
constexpr uint16_t BAUD_RATE_REGISTER_VALUE = F_CPU / (16UL * BAUD_RATE) - 1;

// Un uint16_t a au plus 5 chiffres (65535), plus le caractère nul.
constexpr uint8_t UINT16_BUFFER_SIZE = 6;
constexpr uint8_t DECIMAL_BASE = 10;
}


void UART::initialize() {
    UBRR0H = static_cast<uint8_t>(BAUD_RATE_REGISTER_VALUE >> 8);
    UBRR0L = static_cast<uint8_t>(BAUD_RATE_REGISTER_VALUE);

    // UCSR0A : vitesse normale (U2X0 = 0).
    UCSR0A = 0;

    // UCSR0B : active la transmission (TXEN0), sans interruptions.
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);

    // UCSR0C : mode asynchrone, 8 bits de données (UCSZ01:UCSZ00), sans parité, 1 bit d'arrêt.
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}


void UART::sendCharacter(char character) {
    // UDRE0 : le tampon de transmission est vide et prêt à recevoir un octet.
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
    char buffer[UINT16_BUFFER_SIZE];

    utoa(number, buffer, DECIMAL_BASE);

    send(buffer);
}


uint8_t UART::receive() {
    // RXC0 : un octet reçu attend d'être lu dans UDR0.
    while (!(UCSR0A & (1 << RXC0))) {
    }

    return UDR0;
}
