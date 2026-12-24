#include <QtTest>
#include <cmath>
#include <memory>
#include <vector>
#include "ktd/Farmers.h"
#include "ktd/Game.h"
#include "ktd/Orc.h"
#include "ktd/Skeleton.h"

using namespace ktd;

namespace {

constexpr double kStep = 0.05;
const Vec2 kPlace{500, 100};

// Een rechte weg op hoogte 100. De enige wave wacht op de knop en start dus nooit, zodat het spel niet meteen gewonnen is.
Game makeGame(int lives = 5)
{
    Wave wave;
    wave.enemies = {EnemyType::Skeleton};
    return Game(Path({{0, 100}, {1000, 100}}), Player(0, lives), WaveManager(std::vector<Wave>{wave}, 0.0, 20.0, StartMode::Manual));
}

template <typename EnemyClass>
std::unique_ptr<Enemy> enemyAt(double distance)
{
    auto enemy = std::make_unique<EnemyClass>();
    enemy->update(distance / enemy->speed());
    return enemy;
}

void run(Game& game, double seconds)
{
    for (int i = 0; i < std::lround(seconds / kStep); ++i) {
        game.update(kStep);
    }
}

}

class TestFarmers : public QObject {
    Q_OBJECT

private slots:
    void placesTwoFarmersOnTheRoad() {
        Game game = makeGame();
        QVERIFY(game.farmers().ready());
        QVERIFY(game.placeFarmers(kPlace));
        QVERIFY(game.farmers().active());
        QCOMPARE(game.farmers().members().size(), Farmers::kCount);
        for (std::size_t i = 0; i < Farmers::kCount; ++i) {
            const Vec2 position = game.farmers().positionOf(i);
            QVERIFY(std::hypot(position.x - kPlace.x, position.y - kPlace.y) < 20.0);
            QVERIFY(game.routeBounds().contains(position));
        }
    }

    void refusesPlacesOffTheRoadOrOutsideTheMap() {
        Game game = makeGame();
        QVERIFY(!game.placeFarmers({500, 200}));    // op het gras
        QVERIFY(!game.placeFarmers({-10, 100}));    // naast de kaart
        QVERIFY(game.farmers().ready());            // een geweigerde plek kost niets
    }

    void cannotBePlacedDuringPauseOrAfterGameOver() {
        Game game = makeGame(1);
        game.setPaused(true);
        QVERIFY(!game.placeFarmers(kPlace));
        game.setPaused(false);
        QVERIFY(game.canPlaceFarmers(kPlace));
        game.addEnemy(enemyAt<Skeleton>(1000));
        game.update(kStep);
        QVERIFY(game.isGameOver());
        QVERIFY(!game.placeFarmers(kPlace));
    }

    void holdAndDamageAnEnemy() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Skeleton>(480));
        QVERIFY(game.placeFarmers(kPlace));
        const double health = game.enemies().front()->health();
        run(game, 1.0);
        const Enemy& enemy = *game.enemies().front();
        QVERIFY(enemy.isBlocked());
        QVERIFY(enemy.distance() < 490.0);
        QVERIFY(enemy.health() < health);
    }

    void leaveAfterTheirTimeAndLetEnemiesGo() {
        Game game = makeGame();
        QVERIFY(game.placeFarmers(kPlace));
        run(game, Farmers::kActiveTime - 1.0);
        game.addEnemy(enemyAt<Orc>(480));
        run(game, 0.5);
        QVERIFY(game.enemies().front()->isBlocked());
        run(game, 1.0);
        QVERIFY(!game.farmers().active());
        QVERIFY(!game.enemies().front()->isBlocked());
    }

    void areReadyAgainAfterTheCooldown() {
        Game game = makeGame();
        QVERIFY(game.placeFarmers(kPlace));
        QVERIFY(!game.placeFarmers(kPlace));        // er staan er al twee
        QCOMPARE(game.farmers().charge(), 0.0);
        run(game, Farmers::kActiveTime + 0.5);
        run(game, Farmers::kCooldown - 1.0);
        QVERIFY(!game.placeFarmers(kPlace));
        QVERIFY(game.farmers().charge() > 0.8 && game.farmers().charge() < 1.0);
        run(game, 1.0);
        QVERIFY(game.placeFarmers(kPlace));
    }

    void timeStandsStillDuringPause() {
        Game game = makeGame();
        QVERIFY(game.placeFarmers(kPlace));
        const double left = game.farmers().timeLeft();
        game.setPaused(true);
        run(game, 5.0);
        QCOMPARE(game.farmers().timeLeft(), left);
    }

    void fallenFarmersStayDownAndStartTheCooldown() {
        Game game = makeGame();
        for (int i = 0; i < 2; ++i) {
            game.addEnemy(enemyAt<Orc>(480));
        }
        QVERIFY(game.placeFarmers(kPlace));
        run(game, 6.0);                              // een orc doet 8 schade per seconde
        for (const Soldier& farmer : game.farmers().members()) {
            QVERIFY(!farmer.alive());
        }
        QVERIFY(!game.farmers().active());
        QVERIFY(game.farmers().cooldownRemaining() > 0.0);
        for (const auto& enemy : game.enemies()) {
            QVERIFY(!enemy->isBlocked());
        }
    }

    void survivesATargetThatIsKilledByTheFireball() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Skeleton>(480));
        QVERIFY(game.placeFarmers(kPlace));
        run(game, 8.0);                              // skelet verzwakt door de boeren
        QVERIFY(game.castFireball({480, 100}));
        run(game, 1.0);
        QVERIFY(game.enemies().empty());
        for (const Soldier& farmer : game.farmers().members()) {
            QVERIFY(farmer.target() == nullptr);
        }
    }
};

QTEST_GUILESS_MAIN(TestFarmers)
#include "test_farmers.moc"
