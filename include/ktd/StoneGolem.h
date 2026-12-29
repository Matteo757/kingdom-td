#ifndef KTD_STONEGOLEM_H
#define KTD_STONEGOLEM_H

#include "ktd/Enemy.h"

namespace ktd {

// De eindbaas: hij sluit de laatste wave van elk level af. Traag, met heel veel health en een huid van steen: pijlen doen
// weinig, magie werkt goed. Een soldaat houdt hem maar even tegen, en haalt hij het einde, dan kost dat veel levens.
class StoneGolem : public Enemy {
public:
    static constexpr double kHealth = 1800.0;     // een orc heeft 250

    StoneGolem() : Enemy(kHealth, 50, 10) {}

    double speed() const override { return 28.0; }
    std::string name() const override { return "StoneGolem"; }
    int reward() const override { return 100; }
    double attackPower() const override { return 28.0; }
    int livesCost() const override { return 10; }
    double stunFactor() const override { return 0.5; }
    bool isBoss() const override { return true; }
};

}

#endif  // KTD_STONEGOLEM_H
