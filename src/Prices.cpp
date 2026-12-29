#include "ktd/Prices.h"

#include <array>
#include <map>

namespace ktd {

int buildCost(TowerType type)
{
    static const std::map<TowerType, int> costs = {
        {TowerType::Archer, 70},
        {TowerType::Cannon, 120},
        {TowerType::Mage, 100},
        {TowerType::Barracks, 70},
        {TowerType::Artillery, 125},
    };
    return costs.at(type);
}

int sellRefund(int totalInvested)
{
    return totalInvested > 0 ? totalInvested * kSellPercent / 100 : 0;   // gehele deling = naar beneden afgerond
}

int upgradeCost(TowerType type, std::uint8_t currentLevel)
{
    // De prijs van elke upgrade zelf: eerst van level 1 naar 2, dan van 2 naar 3.
    static const std::map<TowerType, std::array<int, 2>> costs = {
        {TowerType::Archer, {110, 160}},
        {TowerType::Cannon, {190, 280}},
        {TowerType::Mage, {160, 240}},
        {TowerType::Barracks, {110, 160}},
        {TowerType::Artillery, {220, 320}},
    };
    return costs.at(type).at(currentLevel - 1);
}

}