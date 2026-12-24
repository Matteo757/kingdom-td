#ifndef KTD_SLOTMENU_H
#define KTD_SLOTMENU_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "ktd/Game.h"

namespace ktd {

// De torens die op een lege bouwplek gebouwd kunnen worden, in de volgorde van het menu.
// De Cannon Tower is tijdelijk uit het spel: zet TowerType::Cannon hier terug (en 4 weer op 5) om hem opnieuw te kunnen bouwen.
// Het bouwmenu heeft vier vakjes (kPlaces in GameViewBuildMenu.cpp), dus een vijfde toren heeft daar ook een plek nodig.
constexpr std::array<TowerType, 4> kBuildableTowers = {
    TowerType::Archer, TowerType::Mage, TowerType::Barracks, TowerType::Artillery
};

enum class MenuAction : std::uint8_t { Build, Upgrade, MaxLevel, Sell };

// Eén regel van het bouw- of upgrademenu van een bouwplek.
struct MenuEntry {
    MenuAction action;
    TowerType type;      // bij Build: de toren die gebouwd wordt
    int price;           // 0 bij MaxLevel; bij Sell het bedrag dat de verkoop oplevert
    bool enabled;        // true zolang de speler genoeg goud heeft
    std::string text;    // leeg bij Build: het bouwmenu toont een icoon en de prijs
};

// Zuivere logica (geen Qt): bepaalt de regels van het menu van één bouwplek aan de hand van de toestand van Game.
// Het goud wordt bij elke aanroep opnieuw uit Game gelezen (Game blijft de enige bron). De GUI roept deze functie
// opnieuw aan zodra het goud verandert, zodat een open menu meteen bijgewerkt wordt.
// Een ongeldige bouwplek geeft een lege lijst.
std::vector<MenuEntry> slotMenuEntries(const Game& game, std::size_t slot);

}

#endif  // KTD_SLOTMENU_H
