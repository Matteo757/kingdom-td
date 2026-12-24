#include <QtTest>
#include <memory>
#include "ktd/DarkMage.h"
#include "ktd/EnemyFactory.h"
#include "ktd/Goblin.h"
#include "ktd/Orc.h"
#include "ktd/Skeleton.h"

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

    void factoryCreatesCorrectTypes() {
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Goblin)->name()), QString("Goblin"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Skeleton)->name()), QString("Skeleton"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::Orc)->name()), QString("Orc"));
        QCOMPARE(QString::fromStdString(makeEnemy(EnemyType::DarkMage)->name()), QString("DarkMage"));
    }
};

QTEST_APPLESS_MAIN(TestEnemies)
#include "test_enemies.moc"