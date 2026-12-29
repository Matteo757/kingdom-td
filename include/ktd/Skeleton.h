#ifndef KTD_SKELETON_H
#define KTD_SKELETON_H

#include "ktd/Enemy.h"

namespace ktd {

// Vereiste 4: 4. useful and correct inheritance (explain why)
// Skeleton is een Enemy (is-a). De gedeelde logica (health, armor, takeDamage(), advance(), positie op de route,
// geblokkeerd worden door soldaten) staat één keer in Enemy. Skeleton, Goblin, Orc, DarkMage en StoneGolem geven in hun
// constructor alleen hun stats door (Enemy(100.0, 10, 0)) en overschrijven speed(), name() en reward(). Een nieuw
// vijandtype is zo een klasse van enkele regels, zonder dat schadeberekening of beweging gekopieerd wordt.
// Dezelfde opbouw geldt voor Tower met ArcherTower, MageTower, CannonTower, ArtilleryTower en BarracksTower.
class Skeleton : public Enemy {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // Default constructor zonder parameters: vult de basisklasse met de vaste stats van een skeleton.
    Skeleton() : Enemy(100.0, 10, 0) {}

    double speed() const override { return 60.0; }
    std::string name() const override { return "Skeleton"; }
    int reward() const override { return 10; }
};

}

#endif  // KTD_SKELETON_H
