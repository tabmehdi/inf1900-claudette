/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-26
 * Description : Messages de débogage par UART, envoyés seulement avec « make debug » (-DDEBUG).
 *               Sans DEBUG, les macros deviennent du code mort retiré par le compilateur.
 *
 * Exemple :
 *   DEBUG_INIT();
 *   DEBUG_PRINT("Capteur : ");
 *   DEBUG_PRINT(valeur);
 *   DEBUG_PRINT("\n");
 */

#pragma once
#include <stdint.h>

class Debug {
public:
  static void initialize();
  static void print(const char *text);
  static void print(uint16_t value);
};

#ifdef DEBUG
  #define DEBUG_INIT() Debug::initialize()
  #define DEBUG_PRINT(message) Debug::print(message)
#else
  #define DEBUG_INIT() do {} while (0)
  #define DEBUG_PRINT(message) do {} while (0)
#endif