  /*
    * Auteur : Jana El Farji, Mehdi Tabti, x, x
    * Date : 2026-10-23
    * Description : Librarie pour la gestion des delais sur le robot.
    */

#pragma once
#include <avr/io.h>

enum class InterruptLine : uint8_t { LINE_0, LINE_1, LINE_2 };

// Valeurs des bits ISCn1:ISCn0 de EICRA (doc section External Interrupts)
enum class Edge : uint8_t { LOW_LEVEL = 0, ANY = 1, FALLING = 2, RISING = 3 };

class ExternalInterrupt {
public:
  ExternalInterrupt(InterruptLine line, Edge edge);

  void setEdge(Edge edge);
  void enable();
  void disable();
  void clearFlag();

private:
  uint8_t index;
};