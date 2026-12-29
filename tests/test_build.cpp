#include <QtTest>
#include "ktd/Game.h"
#include "ktd/Soldier.h"

using namespace ktd;

namespace {

Game makeGame(int gold)
{
    return Game(Path({{0, 0}, {1000, 0}}), Player(gold, 5),
                WaveManager(std::vector<Wave>{}), {{500, 50}, {300, 50}});
}

}

class TestBuild : public QObject {
    Q_OBJECT

private slots:
    void buildSpendsGoldAndPlacesTower() {
        Game game = makeGame(200);
        QVERIFY(game.buildTower(0, TowerType::Archer));
        QCOMPARE(game.player().gold(), 200 - buildCost(TowerType::Archer));
        QVERIFY(game.buildSlots()[0].tower != nullptr);
        QCOMPARE(int(game.buildSlots()[0].tower->type()), int(TowerType::Archer));
        QCOMPARE(game.towers().size(), std::size_t(1));
    }

    void buildFailsWithoutEnoughGold() {
        Game game = makeGame(50);
        QVERIFY(!game.canBuild(0, TowerType::Archer));
        QVERIFY(!game.buildTower(0, TowerType::Archer));
        QCOMPARE(game.player().gold(), 50);
        QVERIFY(game.buildSlots()[0].tower == nullptr);
    }

    void buildFailsOnOccupiedSlot() {
        Game game = makeGame(500);
        QVERIFY(game.buildTower(0, TowerType::Archer));
        QVERIFY(!game.buildTower(0, TowerType::Mage));
        QCOMPARE(game.towers().size(), std::size_t(1));
    }

    void buildFailsOnInvalidSlot() {
        Game game = makeGame(500);
        QVERIFY(!game.buildTower(9, TowerType::Archer));
        QCOMPARE(game.player().gold(), 500);
    }

    void everyTowerTypeCanBeBuilt() {
        Game game = makeGame(1000);
        QVERIFY(game.buildTower(0, TowerType::Barracks));
        QVERIFY(game.buildTower(1, TowerType::Artillery));
        QCOMPARE(int(game.buildSlots()[0].tower->type()), int(TowerType::Barracks));
        QCOMPARE(int(game.buildSlots()[1].tower->type()), int(TowerType::Artillery));
    }

    void upgradeSpendsGoldAndRaisesLevel() {
        Game game = makeGame(300);
        game.buildTower(0, TowerType::Archer);
        QVERIFY(game.upgradeTower(0));
        QCOMPARE(int(game.buildSlots()[0].tower->level()), 2);
        QCOMPARE(game.player().gold(), 300 - buildCost(TowerType::Archer) - upgradeCost(TowerType::Archer, 1));
    }

    void upgradeFailsWithoutGold() {
        Game game = makeGame(buildCost(TowerType::Archer));
        game.buildTower(0, TowerType::Archer);
        QVERIFY(!game.canUpgrade(0));
        QVERIFY(!game.upgradeTower(0));
        QCOMPARE(int(game.buildSlots()[0].tower->level()), 1);
    }

    void upgradeFailsOnEmptySlot() {
        Game game = makeGame(500);
        QVERIFY(!game.upgradeTower(0));
        QCOMPARE(game.player().gold(), 500);
    }

    void upgradeStopsAtMaxLevel() {
        Game game = makeGame(1000);
        game.buildTower(0, TowerType::Archer);
        for (int level = 1; level < Tower::kMaxLevel; ++level) {
            QVERIFY(game.upgradeTower(0));
        }
        const int gold = game.player().gold();
        QVERIFY(!game.upgradeTower(0));
        QCOMPARE(int(game.buildSlots()[0].tower->level()), int(Tower::kMaxLevel));
        QCOMPARE(game.player().gold(), gold);
    }

    void upgradeCostsRiseWithLevel() {
        for (const TowerType type : {TowerType::Archer, TowerType::Cannon, TowerType::Mage, TowerType::Barracks, TowerType::Artillery}) {
            QVERIFY(upgradeCost(type, 1) > buildCost(type));
            QVERIFY(upgradeCost(type, 2) > upgradeCost(type, 1));
        }
    }

    void pricesOfATowerUpToLevelThree() {
        const auto total = [](TowerType type) { return buildCost(type) + upgradeCost(type, 1) + upgradeCost(type, 2); };
        QCOMPARE(total(TowerType::Archer), 340);
        QCOMPARE(total(TowerType::Barracks), 340);
        QCOMPARE(total(TowerType::Mage), 500);
        QCOMPARE(total(TowerType::Artillery), 665);
    }

    void soldierUpgradeRaisesHealth() {
        Soldier soldier(40.0, 10.0, 1.0, 8.0);
        soldier.upgrade();
        QCOMPARE(soldier.health(), 40.0 * Soldier::kUpgradeFactor);
    }
};

QTEST_APPLESS_MAIN(TestBuild)
#include "test_build.moc"