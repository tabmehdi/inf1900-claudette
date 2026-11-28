/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-26
 * Description : Communication UART permettant d'envoyer
 *               du texte et des nombres vers un ordinateur.
 * Matériel : USART0 : RXD0 (PD0) et TXD0 (PD1), câble USB vers l'ordinateur.
 */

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
