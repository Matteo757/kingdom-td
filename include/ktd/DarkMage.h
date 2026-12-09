#ifndef KTD_DARKMAGE_H
#define KTD_DARKMAGE_H

#include "ktd/Enemy.h"

namespace ktd {

// Heeft veel magic resist: een MageTower doet weinig, een ArcherTower werkt beter.
class DarkMage : public Enemy {
public:
    DarkMage() : Enemy(120.0, 0, 50) {}

    double speed() const override { return 55.0; }
    std::string name() const override { return "DarkMage"; }
    int reward() const override { return 30; }
    double attackPower() const override { return 3.0; }   // een tovenaar is zwak in melee: soldaten houden hem makkelijk tegen
};

}

#endif  // KTD_DARKMAGE_H
