#include "ktd/WaveFactory.h"

#include <algorithm>
#include <stdexcept>

namespace ktd {

Wave buildWave(int number)
{
    if (number < 1) {
        throw std::invalid_argument("Wave number must be at least 1");
    }

    // De eerste waves groeien rustig. Door de kwadraten groeit elke volgende wave harder dan de vorige.
    const int square = number * number;
    int skeletons = 2 + number + square / 8;
    int goblins = 1 + number + square / 6;
    int orcs = number >= 3 ? (number - 1) / 2 + square / 12 : 0;
    int darkMages = number >= 5 ? (number - 3) / 2 + square / 16 : 0;

    Wave wave;
    wave.spawnInterval = std::max(0.4, 1.4 - 0.1 * (number - 1));
    while (skeletons > 0 || goblins > 0 || orcs > 0 || darkMages > 0) {
        if (skeletons-- > 0) wave.enemies.push_back(EnemyType::Skeleton);
        if (goblins-- > 0) wave.enemies.push_back(EnemyType::Goblin);
        if (orcs-- > 0) wave.enemies.push_back(EnemyType::Orc);
        if (darkMages-- > 0) wave.enemies.push_back(EnemyType::DarkMage);
    }
    return wave;
}

std::vector<Wave> buildWaves(int count)
{
    std::vector<Wave> waves;
    for (int number = 1; number <= count; ++number) {
        waves.push_back(buildWave(number));
    }
    if (!waves.empty()) {
        waves.back().enemies.push_back(EnemyType::StoneGolem);
    }
    return waves;
}

}