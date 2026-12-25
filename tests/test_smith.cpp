#include <QtTest>
#include <cmath>
#include <memory>
#include <vector>
#include "ktd/ArcherTower.h"
#include "ktd/Game.h"
#include "ktd/LevelData.h"
#include "ktd/Orc.h"
#include "ktd/Skeleton.h"
#include "ktd/Smith.h"

using namespace ktd;

namespace {

constexpr double kStep = 0.05;
constexpr double kMiddle = 500.0;   // hier begint de Smid op een weg van 1000 px

// Een rechte weg op hoogte 100. De enige wave wacht op de knop en start dus nooit, zodat het spel niet meteen gewonnen is.
Game makeGame()
{
    Wave wave;
    wave.enemies = {EnemyType::Skeleton};
    Game game(Path({{0, 100}, {1000, 100}}), Player(0, 5), WaveManager(std::vector<Wave>{wave}, 0.0, 20.0, StartMode::Manual));
    game.addSmith();
    return game;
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

class TestSmith : public QObject {
    Q_OBJECT

private slots:
    void isBoughtOnceForGold() {
        LevelData data;
        data.route = {{0, 100}, {1000, 100}};
        data.waveCount = 1;
        data.startLives = 5;
        data.startGold = Smith::kPrice - 1;
        Game poor = Game::fromLevel(data);
        QVERIFY(poor.smith() == nullptr);
        QVERIFY(!poor.buySmith());
        QCOMPARE(poor.player().gold(), Smith::kPrice - 1);

        data.startGold = 3 * Smith::kPrice;
        Game game = Game::fromLevel(data);
        game.setPaused(true);
        QVERIFY(!game.buySmith());
        game.setPaused(false);
        QVERIFY(game.buySmith());
        QVERIFY(game.smith() != nullptr);
        QCOMPARE(game.player().gold(), 2 * Smith::kPrice);
        QVERIFY(!game.buySmith());   // hij is er al
        QCOMPARE(game.player().gold(), 2 * Smith::kPrice);
    }

    void walksSlowlyToTheChosenPlace() {
        Game game = makeGame();
        QVERIFY(game.moveSmith({580, 110}));
        run(game, 1.0);
        QVERIFY(std::abs(game.smith()->position().x - (kMiddle + Smith::kSpeed)) < 1.0);
        QVERIFY(Smith::kSpeed < Soldier::kSpeed);
        run(game, 3.0);
        QCOMPARE(game.smith()->position().x, 580.0);
    }

    void refusesPlacesOffTheRoadAndDuringPause() {
        Game game = makeGame();
        QVERIFY(!game.moveSmith({500, 200}));
        QVERIFY(!game.moveSmith({-10, 100}));
        game.setPaused(true);
        QVERIFY(!game.moveSmith({580, 100}));
        QVERIFY(!game.slamSmith());
    }

    void holdsAndHitsAnEnemy() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Orc>(kMiddle - 20));
        const double health = game.enemies().front()->health();
        run(game, 1.0);
        QVERIFY(game.enemies().front()->isBlocked());
        QVERIFY(game.enemies().front()->health() < health);
        QVERIFY(game.smith()->body().health() < Smith::kHealth);
    }

    void stepsTowardsAnEnemyInSightAndReturns() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Skeleton>(kMiddle - 70));
        run(game, 0.3);
        QVERIFY(game.smith()->position().x < kMiddle - 10);
        QVERIFY(!game.enemies().front()->isBlocked());   // hij houdt pas tegen als hij er is

        Game far = makeGame();
        far.addEnemy(enemyAt<Orc>(kMiddle + Smith::kSight + 1));
        run(far, 1.0);
        QCOMPARE(far.smith()->position().x, kMiddle);

        run(game, 40.0);
        QVERIFY(game.enemies().empty());
        QCOMPARE(game.smith()->position().x, kMiddle);
    }

    void anOrderOrABoardButtonGoesBeforeAnEnemyInSight() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Orc>(kMiddle + 60));
        game.walkSmith(-1);
        run(game, 1.0);
        QVERIFY(std::abs(game.smith()->position().x - (kMiddle - Smith::kSpeed)) < 1.0);
        QVERIFY(game.moveSmith({300, 100}));
        run(game, 1.0);
        QVERIFY(std::abs(game.smith()->position().x - (kMiddle - 2 * Smith::kSpeed)) < 1.0);
    }

    void healsWhenHeIsNotFighting() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Skeleton>(kMiddle - 20));
        while (!game.enemies().empty()) {
            game.update(kStep);
        }
        const double hurt = game.smith()->body().health();
        QVERIFY(hurt < Smith::kHealth);
        run(game, Smith::kHealDelay - 0.2);
        QCOMPARE(game.smith()->body().health(), hurt);
        run(game, 1.0);
        QVERIFY(game.smith()->body().health() > hurt);
        run(game, Smith::kHealth / Smith::kHealRate);
        QCOMPARE(game.smith()->body().health(), Smith::kHealth);   // nooit meer dan vol
    }

    void letsHisEnemyGoWhenHeIsSentAway() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Orc>(kMiddle - 20));
        run(game, 0.5);
        QVERIFY(game.enemies().front()->isBlocked());
        QVERIFY(game.moveSmith({700, 100}));
        run(game, 0.5);
        QVERIFY(!game.enemies().front()->isBlocked());
        QVERIFY(game.smith()->body().target() == nullptr);
    }

    void slamStunsEveryEnemyAroundHimForTwoSeconds() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Orc>(kMiddle + 50));
        game.addEnemy(enemyAt<Skeleton>(kMiddle - 60));
        game.addEnemy(enemyAt<Orc>(kMiddle + 150));   // te ver
        QVERIFY(game.slamSmith());
        QVERIFY(!game.enemies()[0]->isStunned());     // de hamer moet de grond nog raken
        run(game, Smith::kSlamHitTime + kStep);
        QCOMPARE(game.smith()->slamCount(), std::size_t{1});
        QVERIFY(game.enemies()[0]->isStunned());
        QVERIFY(game.enemies()[1]->isStunned());
        QVERIFY(!game.enemies()[2]->isStunned());
        const double stopped = game.enemies()[0]->distance();
        run(game, Smith::kStunTime - 0.2);
        QCOMPARE(game.enemies()[0]->distance(), stopped);
        run(game, 0.4);
        QVERIFY(!game.enemies()[0]->isStunned());
        QVERIFY(game.enemies()[0]->distance() > stopped);
        QCOMPARE(game.smith()->slamCount(), std::size_t{1});
    }

    void aStunnedEnemyDoesNotHitBack() {
        Game game = makeGame();
        game.addEnemy(enemyAt<Orc>(kMiddle - 20));
        QVERIFY(game.slamSmith());
        run(game, Smith::kSlamDuration + 0.1);
        const double health = game.smith()->body().health();
        run(game, 1.0);
        QCOMPARE(game.smith()->body().health(), health);
        run(game, 2.0);
        QVERIFY(game.smith()->body().health() < health);
    }

    void slamHasToRecharge() {
        Game game = makeGame();
        QVERIFY(game.slamSmith());
        run(game, Smith::kSlamCooldown - 1.0);
        QVERIFY(!game.slamSmith());
        run(game, 1.1);
        QVERIFY(game.slamSmith());
    }

    void standsUpAgainAfterHeFell() {
        Game game = makeGame();
        const auto addOrc = [&game]() { game.addEnemy(enemyAt<Orc>(game.smith()->position().x - 10)); };
        for (int i = 0; i < 2000 && game.smith()->body().alive(); ++i) {
            if (game.enemies().empty()) {
                addOrc();
            }
            game.update(kStep);
        }
        QVERIFY(!game.smith()->body().alive());
        QVERIFY(!game.slamSmith());
        QVERIFY(!game.moveSmith({600, 100}));
        for (const auto& enemy : game.enemies()) {
            QVERIFY(!enemy->isBlocked());
        }
        run(game, Smith::kRespawnTime - 1.0);
        QVERIFY(!game.smith()->body().alive());
        QVERIFY(game.smith()->respawnCharge() > 0.9);
        run(game, 1.2);
        QVERIFY(game.smith()->body().alive());
        QCOMPARE(game.smith()->body().health(), Smith::kHealth);
        QCOMPARE(game.smith()->position().x, kMiddle);
    }

    void towersNearHimShootFaster() {
        const auto shots = [](double smithPlace) {
            Game game = makeGame();
            game.moveSmith({smithPlace, 100});
            run(game, 15.0);
            game.addTower(std::make_unique<ArcherTower>(Vec2{200, 50}));
            for (int i = 0; i < 40; ++i) {
                game.addEnemy(enemyAt<Orc>(150));   // genoeg doelen om altijd te kunnen schieten
                run(game, 1.0);
            }
            return game.towers().front()->shotCount();
        };
        const double near = static_cast<double>(shots(280));
        const double far = static_cast<double>(shots(900));
        QVERIFY2(near > 1.12 * far && near < 1.28 * far, qPrintable(QString("%1 tegen %2").arg(near).arg(far)));
    }
};

QTEST_GUILESS_MAIN(TestSmith)
#include "test_smith.moc"
