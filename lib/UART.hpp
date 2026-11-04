
/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-26
 * Description : Communication UART permettant d'envoyer
 *               du texte et des nombres vers un ordinateur. */

#pragma once

#include <stdint.h>

class UART {
public:
    static void initialize();
    static void send(const char* text);
    static void send(uint16_t number);
    static uint8_t receive();

private:
    static void sendCharacter(char character);
};
