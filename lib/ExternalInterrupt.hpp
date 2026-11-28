// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Configuration des interruptions externes INT0 (PD2), INT1 (PD3) et INT2 (PB2).
// Matériel : INT0 (PD2), INT1 (PD3), INT2 (PB2).
//
// La routine d'interruption reste dans l'application, par exemple :
//   volatile bool isButtonPressed = false;
//   ISR(INT0_vect) { isButtonPressed = true; }
//
//   ExternalInterrupt interrupt(InterruptLine::LINE_0, Edge::RISING);
//   interrupt.enable();
//   sei();

#pragma once
#include <avr/io.h>

enum class InterruptLine : uint8_t { LINE_0, LINE_1, LINE_2 };

// Valeurs des bits ISCn1:ISCn0 de EICRA (fiche technique, section « External Interrupts »).
enum class Edge : uint8_t { LOW_LEVEL = 0, ANY = 1, FALLING = 2, RISING = 3 };

class ExternalInterrupt {
public:
    ExternalInterrupt(InterruptLine line, Edge edge);

    void setEdge(Edge edge);
    void enable();
    void disable();
    void clearFlag();

private:
    uint8_t index_;
};
