// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-10-23
// Description : Configuration des interruptions externes INT0 (PD2), INT1 (PD3) et INT2 (PB2).
// Matériel : voir ExternalInterrupt.hpp.

#include "ExternalInterrupt.hpp"

namespace {
// Broches imposées par le matériel pour chaque ligne d'interruption externe.
volatile uint8_t* const DDR_LINE_0 = &DDRD;
volatile uint8_t* const DDR_LINE_1 = &DDRD;
volatile uint8_t* const DDR_LINE_2 = &DDRB;

constexpr uint8_t PIN_LINE_0 = PD2;
constexpr uint8_t PIN_LINE_1 = PD3;
constexpr uint8_t PIN_LINE_2 = PB2;

// EICRA : 2 bits ISCn1:ISCn0 par ligne (ISC00 au bit 0, ISC10 au bit 2, ISC20 au bit 4).
constexpr uint8_t ISC_BITS_PER_LINE = 2;
constexpr uint8_t ISC_MASK = 0b11;
}


ExternalInterrupt::ExternalInterrupt(InterruptLine line, Edge edge)
    : index_(static_cast<uint8_t>(line)) {
    switch (line) {
        case InterruptLine::LINE_0:
            *DDR_LINE_0 &= ~(1 << PIN_LINE_0);
            break;
        case InterruptLine::LINE_1:
            *DDR_LINE_1 &= ~(1 << PIN_LINE_1);
            break;
        case InterruptLine::LINE_2:
            *DDR_LINE_2 &= ~(1 << PIN_LINE_2);
            break;
    }

    setEdge(edge);
}


void ExternalInterrupt::setEdge(Edge edge) {
    // La fiche technique recommande de désactiver INTn pendant qu'on change ISCn, puis d'effacer le drapeau,
    // car le changement de mode peut déclencher une interruption parasite.
    const bool isEnabled = (EIMSK & (1 << index_)) != 0;
    disable();

    const uint8_t shift = index_ * ISC_BITS_PER_LINE;
    EICRA = (EICRA & ~(ISC_MASK << shift)) | (static_cast<uint8_t>(edge) << shift);

    clearFlag();
    if (isEnabled) {
        enable();
    }
}


void ExternalInterrupt::enable() {
    EIMSK |= (1 << index_);   // EIMSK : bit INTn active l'interruption externe n.
}


void ExternalInterrupt::disable() {
    EIMSK &= ~(1 << index_);
}


void ExternalInterrupt::clearFlag() {
    EIFR = (1 << index_);   // EIFR : on efface INTFn en y écrivant un 1.
}
