#ifndef KTD_LAUNCHPOINTS_H
#define KTD_LAUNCHPOINTS_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include "ktd/TowerType.h"

namespace ktd {

// Een plek op de toren waar een kogel zichtbaar vandaan komt, in pixels t.o.v. het MIDDEN VAN DE BOUWPLEK
// (de positie van de toren): x naar rechts, y naar BENEDEN, dus een negatieve y ligt boven dat midden.
struct LaunchPoint {
    double x;
    double y;
};

// ---- Archer Tower: de twee boogschutters ----
// Dit is dé plek om de boogschutters te verplaatsen. Eén rij per toren-level (1, 2, 3), per rij twee schutters. De
// pijlen beginnen precies hier; de GUI zet de voeten van de schutter kArcherBowHeight lager, zodat de pijl altijd uit
// zijn boog komt. De schutters schieten om de beurt: eerst de eerste, dan de tweede, dan weer de eerste enzovoort.
inline constexpr double kArcherBowHeight = 15.5;
inline constexpr std::array<std::array<LaunchPoint, 2>, 3> kArcherLaunchPoints = {{
    {{{-8.0, -50.5}, {8.0, -50.5}}},    // level 1
    {{{-7.3, -50.8}, {8.7, -50.8}}},    // level 2
    {{{-8.0, -56.8}, {8.0, -56.8}}},    // level 3
}};

// ---- Mage Tower: het magiërtje ----
// Eén punt per level (1, 2, 3): het midden van de bovenkant van de toren. De magiebol begint hier en de paarse
// stip op de toren wordt hier ook getekend.
inline constexpr std::array<std::array<LaunchPoint, 1>, 3> kMageLaunchPoints = {{
    {{{0.0, -41.4}}},     // level 1 (midden van de open top)
    {{{-1.6, -56.2}}},    // level 2 (midden van de bol)
    {{{-1.2, -70.7}}},    // level 3 (midden van de bol)
}};

// De lanceerpunten van een toren op dit level. Een lege lijst betekent: nog geen eigen punten, de kogels
// beginnen dan in het midden van de toren (zo is het bij de andere torens nu nog). Nieuwe torens voeg je
// hier toe met een eigen tabel zoals hierboven.
inline std::span<const LaunchPoint> launchPoints(TowerType type, std::uint8_t level)
{
    if (type == TowerType::Archer) {
        const std::size_t row = std::clamp<std::size_t>(level, 1, kArcherLaunchPoints.size()) - 1;
        return kArcherLaunchPoints[row];
    }
    if (type == TowerType::Mage) {
        const std::size_t row = std::clamp<std::size_t>(level, 1, kMageLaunchPoints.size()) - 1;
        return kMageLaunchPoints[row];
    }
    return {};
}

}

#endif  // KTD_LAUNCHPOINTS_H
