/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-26
 * Description : Messages de débogage par UART, envoyés seulement avec « make debug » (-DDEBUG).
 * Matériel : voir Debug.hpp.
 */

#include "Debug.hpp"
#include "UART.hpp"

void Debug::initialize() {
    UART::initialize();
}

void Debug::print(const char* text) {
    UART::send(text);
}

void Debug::print(uint16_t value) {
    UART::send(value);
}
