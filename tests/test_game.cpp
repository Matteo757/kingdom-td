#include <QtTest>
#include "ktd/Game.h"
#include "ktd/MageTower.h"
#include "ktd/Skeleton.h"
#include "ktd/StoneGolem.h"

using namespace ktd;

namespace {

    Wave oneSkeleton()
    {
        Wave wave;
        wave.enemies = {EnemyType::Skeleton};
        return wave;
    }

    Game makeGame(double pathLength, std::uint8_t lives)
    {
        return Game(Path({{0, 0}, {pathLength, 0}}), Player(0, lives),
                    WaveManager(std::vector<Wave>{oneSkeleton()}, 0.0));
    }

}

class TestGame : public QObject {
    Q_OBJECT

private slots:
    void towerKillsEnemyAndGivesGold() {
        Game game = makeGame(2000.0, 5);
        game.addTower(std::make_unique<MageTower>(Vec2{500, 50}));

        int gold = 0;
        for (int i = 0; i < 300 && !game.isWon(); ++i) {
            gold += game.update(0.1).goldEarned;
        }
        QVERIFY(game.isWon());
        QCOMPARE(gold, 10);
        QCOMPARE(game.player().gold(), 10);
        QCOMPARE(int(game.player().lives()), 5);
    }

    void enemyReachingEndCostsLife() {
        Game game = makeGame(100.0, 3);

        int livesLost = 0;
        for (int i = 0; i < 40; ++i) {
            livesLost += game.update(0.1).livesLost;
        }
        QCOMPARE(livesLost, 1);
        QCOMPARE(int(game.player().lives()), 2);
        QVERIFY(game.enemies().empty());
    }

    void aBossThatReachesTheEndCostsMoreLives() {
        Game game = makeGame(100.0, 20);
        auto golem = std::make_unique<StoneGolem>();
        const int cost = golem->livesCost();
        golem->advance(200.0);
        game.addEnemy(std::move(golem));
        QCOMPARE(game.update(0.01).livesLost, cost);
        QCOMPARE(int(game.player().lives()), 20 - cost);
    }

    void starsFollowTheLivesThatAreLeft() {
        const auto starsAfterLosing = [](std::size_t lost) {
            Wave wave;
            wave.enemies.assign(lost, EnemyType::Skeleton);
            wave.spawnInterval = 0.1;
            Game game(Path({{0, 0}, {100, 0}}), Player(0, 20), WaveManager(std::vector<Wave>{wave}, 0.0));
            for (int i = 0; i < 200; ++i) {
                game.update(0.1);
            }
            return game.stars();
        };
        QCOMPARE(starsAfterLosing(1), 3);
        QCOMPARE(starsAfterLosing(2), 3);
        QCOMPARE(starsAfterLosing(3), 2);
        QCOMPARE(starsAfterLosing(10), 2);
        QCOMPARE(starsAfterLosing(11), 1);
        QCOMPARE(starsAfterLosing(19), 1);
        QCOMPARE(starsAfterLosing(20), 0);           // verloren
        QCOMPARE(makeGame(2000.0, 5).stars(), 0);    // nog bezig
    }

    void gameOverWhenNoLivesLeft() {
        Game game = makeGame(100.0, 1);
        for (int i = 0; i < 40; ++i) {
            game.update(0.1);
        }
        QVERIFY(game.isGameOver());
        QVERIFY(!game.isWon());
    }

    void spawnEventContainsEnemy() {
        Game game = makeGame(1000.0, 3);
        const FrameEvents events = game.update(0.1);
        QCOMPARE(events.spawned.size(), std::size_t(1));
        QCOMPARE(game.enemies().size(), std::size_t(1));
        QCOMPARE(events.spawned[0].enemy, game.enemies()[0].get());
    }
        void spawnedEnemiesAreSpreadAcrossTheRoadAndStayOnIt() {
        Wave wave;
        wave.enemies.assign(30, EnemyType::Skeleton);
        wave.spawnInterval = 0.1;
        Game game(Path({{0.0, 100.0}, {2000.0, 100.0}}), Player(0, 20),
                  WaveManager(std::vector<Wave>{wave}, 0.0));

        for (int i = 0; i < 60; ++i) {                 // 6 seconden: alle 30 zijn gespawnd
            game.update(0.1);
        }
        QCOMPARE(game.enemies().size(), std::size_t(30));

        double lowest = 1e9;
        double highest = -1e9;
        for (const auto& enemy : game.enemies()) {
            QVERIFY(std::abs(enemy->lateral()) <= kRoadHalfWidth);                    // binnen de weg
            QVERIFY(game.routeBounds().contains(game.enemyPosition(*enemy)));
            lowest = std::min(lowest, enemy->lateral());
            highest = std::max(highest, enemy->lateral());
        }
        QVERIFY(highest - lowest > 10.0);              // ze staan niet allemaal op één lijn
    }
};

QTEST_APPLESS_MAIN(TestGame)
#include "test_game.moc"