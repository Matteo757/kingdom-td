#ifndef KTD_BOARDPROTOCOL_H
#define KTD_BOARDPROTOCOL_H

#include <optional>
#include <string>

namespace ktd {

class Game;

// De afspraken tussen het spel en het PSoC-bord. Elk bericht is een regel tekst; firmware/main.c gebruikt dezelfde woorden.
// Dit deel kent geen Qt en geen seriële poort, zodat het zonder bord getest kan worden.

struct BoardCommand {
    enum class Type { MoveSmith, Slam, NextWave };
    Type type = Type::Slam;
    double part = 0.0;   // alleen bij MoveSmith: 0 = begin van de weg, 1 = einde
};

// De kleur van de led op het bord.
enum class BoardLight { Off, Ready, Charging, Fallen };

// Leest een regel van het bord: "SLIDER 0" tot "SLIDER 100", "BUTTON 1" of "BUTTON 2". Leeg als het iets anders is, want
// bij het insteken van de kabel kan een halve regel binnenkomen.
std::optional<BoardCommand> parseBoardLine(const std::string& line);

std::string boardLightLine(BoardLight light);   // de regel voor het bord, met \n op het einde

// Welke kleur hoort er nu bij dit spel?
BoardLight boardLightFor(const Game& game);

}

#endif  // KTD_BOARDPROTOCOL_H
