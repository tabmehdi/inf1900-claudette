// Auteurs : Jana El Farji, Mehdi Tabti, Adlane Makhlouf
// Date : 2026-11-03
// Description : Joue une note sur le piézo avec la minuterie 1 en mode CTC.
//               Le fil rouge est imposé sur OC1A (PD5) ; le fil noir va sur une broche au choix, maintenue à 0 V.
//               Sans durée, le son joue sans bloquer le programme jusqu'à l'appel de stop().
//               Avec une durée, play() attend (avec Delay, minuterie 2) puis arrête le son.
//               Utilise la minuterie 1 : ne pas utiliser Sound et Timer dans le même programme.
// Matériel : piézo : fil rouge sur OC1A (PD5), fil noir sur une broche de sortie
//            au choix (ex. PD4) ; minuterie 1.

#pragma once
#include <stdint.h>

// Valeur = numéro MIDI (opérande de sgo). _SHARP = dièse : A_SHARP2 = La#2, C_SHARP3 = Do#3, etc.
enum class Note : uint8_t {
    A2 = 45, A_SHARP2, B2,
    C3, C_SHARP3, D3, D_SHARP3, E3, F3, F_SHARP3, G3, G_SHARP3, A3, A_SHARP3, B3,
    C4, C_SHARP4, D4, D_SHARP4, E4, F4, F_SHARP4, G4, G_SHARP4, A4, A_SHARP4, B4,
    C5, C_SHARP5, D5, D_SHARP5, E5, F5, F_SHARP5, G5, G_SHARP5, A5
};

class Sound {
public:
    Sound(volatile uint8_t* groundDdr, volatile uint8_t* groundPort, uint8_t groundPin);

    void play(Note note, uint16_t durationMs = 0);
    void stop();
};
