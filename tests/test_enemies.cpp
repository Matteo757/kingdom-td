#include <QtTest>
#include <memory>
#include "ktd/DarkMage.h"
#include "ktd/EnemyFactory.h"
#include "ktd/Goblin.h"
#include "ktd/Orc.h"
#include "ktd/Skeleton.h"
#include "ktd/StoneGolem.h"

using namespace ktd;

class TestEnemies : public QObject {
    Q_OBJECT

private slots:
    void orcResistsPhysicalDamage() {
        Orc orc;
        Skeleton skeleton;
        orc.takeDamage({40.0, DamageType::Physical});        // 40 * (100-40)/100 = 24
        skeleton.takeDamage({40.0, DamageType::Physical});   // 40 * (100-10)/100 = 36
        QCOMPARE(orc.health(), 226.0);
        QCOMPARE(skeleton.health(), 64.0);
    }

    void darkMageResistsMagicDamage() {
        DarkMage mage;
        mage.takeDamage({40.0, DamageType::Magic});          // 40 * (100-50)/100 = 20
        QCOMPARE(mage.health(), 160.0);
    }

    void darkMageTakesFullPhysicalDamage() {
        DarkMage mage;
        mage.takeDamage({40.0, DamageType::Physical});
        QCOMPARE(mage.health(), 140.0);
    }

    void goblinTakesFullDamageOfBothTypes() {
        Goblin goblin;   // gebruikt Enemy(health): geen armor en geen magic resist
        goblin.takeDamage({20.0, DamageType::Physical});
        QCOMPARE(goblin.health(), 40.0);
        goblin.takeDamage({20.0, DamageType::Magic});
        QCOMPARE(goblin.health(), 20.0);
    }

    void goblinIsFasterThanOrc() {
        Goblin goblin;
        Orc orc;
        QVERIFY(goblin.speed() > orc.speed());
    }

    void everyEnemyGetsItsOwnId() {
        Skeleton a;
        Skeleton b;
        Goblin c;
        QVERIFY(a.id() != 0);
        QVERIFY(a.id() != b.id());
        QVERIFY(b.id() != c.id());
        const std::uint64_t oldId = a.id();
        {
            auto temp = std::make_unique<Orc>();
            QVERIFY(temp->id() != oldId);
        }
        QVERIFY(Orc().id() > c.id());   // ids lopen alleen op, ook nadat een vijand verdwenen is
    }

    // Vereiste 27: 27. useful proven (dynamic) polymorphism
    // Alle vier de variabelen zijn van het type unique_ptr<Enemy>, toch geeft attackPower() per object een andere waarde.
    // Zonder virtual zou elke oproep Enemy::attackPower() (5.0) uitvoeren en zou deze test falen op de Orc en de DarkMage.
    void attackPowerIsPerEnemyTypeThroughABasePointer() {
        const std::unique_ptr<Enemy> skeleton = std::make_unique<Skeleton>();
        const std::unique_ptr<Enemy> goblin = std::make_unique<Goblin>();
        const std::unique_ptr<Enemy> orc = std::make_unique<Orc>();
        const std::unique_ptr<Enemy> mage = std::make_unique<DarkMage>();
        QCOMPARE(skeleton->attackPower(), 5.0);   // de standaard uit Enemy
        QCOMPARE(goblin->attackPower(), 5.0);
        QVERIFY(orc->attackPower() > skeleton->attackPower());
        QVERIFY(mage->attackPower() < skeleton->attackPower());
    }

    void golemIsStrongAgainstArrowsButNotAgainstMagic() {
        StoneGolem golem;
        golem.takeDamage({100.0, DamageType::Physical});
        QCOMPARE(golem.health(), StoneGolem::kHealth - 50.0);
        golem.takeDamage({100.0, DamageType::Magic});
        QCOMPARE(golem.health(), StoneGolem::kHealth - 140.0);
        QCOMPARE(golem.maxHealth(), StoneGolem::kHealth);
    }

    void golemIsTheOnlyBoss() {
        for (const EnemyType type : {EnemyType::Goblin, EnemyType::Skeleton, EnemyType::Orc, EnemyType::DarkMage}) {
            const std::unique_ptr<Enemy> enemy = makeEnemy(type);
            QVERIFY(!enemy->isBoss());
            QCOMPARE(enemy->livesCost(), 1);
        }
        const std::unique_ptr<Enemy> golem = makeEnemy(EnemyType::StoneGolem);
        QVERIFY(golem->isBoss());
        QVERIFY(golem->livesCost() > 1);
        QVERIFY(golem->speed() < Orc().speed());
    }

    void golemIsStunnedForAShorterTime() {
        const std::unique_ptr<Enemy> orc = std::make_unique<Orc>();
        const std::unique_ptr<Enemy> golem = std::make_unique<StoneGolem>();
        orc->stun(2.0);
        golem->stun(2.0);
        orc->recover(1.1);
        golem->recover(1.1);
        QVERIFY(orc->isStunned());
        QVERIFY(!golem->isStunned());
    }

    void factoryCreatesCorrectTypes() {
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::StoneGolem)->name()), QString("StoneGolem"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Goblin)->name()), QString("Goblin"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Skeleton)->name()), QString("Skeleton"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Orc)->name()), QString("Orc"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::DarkMage)->name()), QString("DarkMage"));
    }
};

QTEST_APPLESS_MAIN(TestEnemies)
#include "test_enemies.moc"