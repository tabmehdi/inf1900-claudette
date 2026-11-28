/*
 * Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
 * Date : 2026-10-23
 * Description : Contrôle de la DEL bicolore (rouge/verte) de la carte mère.
 * Matériel : DEL bicolore sur deux broches de sortie au choix (ex. PA0 vert, PA1 rouge).
 */

#pragma once
#include <avr/io.h>

enum class Color : uint8_t { NONE, RED, GREEN, AMBER };

class LED {
public:
    LED(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t greenPin, uint8_t redPin);

    void setColor(Color color, uint16_t durationMs = 0);

private:
    static constexpr uint8_t AMBER_DELAY_MS = 5;

    volatile uint8_t* port;
    uint8_t greenPin;
    uint8_t redPin;
};
