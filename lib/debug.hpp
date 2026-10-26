/*
 * Auteurs : Jana El Farji, Mehdi Tabti,
 *           Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-26
 * Description : Permet d'envoyer des messages
 * de debogage par UART en mode DEBUG.
 */

#pragma once

#include "UART.hpp"

#ifdef DEBUG
    #define DEBUG_PRINT(message) UART::send(message)
#else
    #define DEBUG_PRINT(message) do {} while (0)
#endif