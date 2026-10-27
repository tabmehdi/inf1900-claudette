/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Yacine Fikry, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Génération d'un signal PWM matériel avec la minuterie 0. */

#pragma once
#include <avr/io.h>

enum class Channel { A, B };

class PWM {
public:
  explicit PWM(Channel channel);

  void setDutyCycle(uint8_t percent);

private:
  Channel channel;
};
