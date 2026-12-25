#include <QtTest>
#include <cmath>
#include <string>
#include <vector>
#include "ktd/BoardProtocol.h"
#include "ktd/Game.h"
#include "ktd/Smith.h"

using namespace ktd;

namespace {

constexpr double kStep = 0.05;

// Een rechte weg die, zoals in de echte levels, buiten de kaart begint en eindigt.
Game makeGame()
{
    Wave wave;
    wave.enemies = {EnemyType::Skeleton};
    Game game(Path({{-50, 100}, {1100, 100}}), Player(0, 5), WaveManager(std::vector<Wave>{wave}, 0.0, 20.0, StartMode::Manual));
    game.addSmith();
    return game;
}

void run(Game& game, double seconds)
{
    for (int i = 0; i < std::lround(seconds / kStep); ++i) {
        game.update(kStep);
    }
}

}

class TestBoard : public QObject {
    Q_OBJECT

private slots:
    void readsButtons() {
        QVERIFY(parseBoardLine("SLAM")->type == BoardCommand::Type::Slam);
        for (int direction : {-1, 0, 1}) {
            const auto walk = parseBoardLine("WALK " + std::to_string(direction));
            QVERIFY(walk.has_value() && walk->type == BoardCommand::Type::Walk);
            QCOMPARE(walk->direction, direction);
        }
    }

    void ignoresBrokenLines() {
        for (const char* line : {"", "WALK", "WALK ", "WALK 2", "WALK -", "WALK 1x", "ALK 1", "SLA", "SLIDER 50", "BUTTON 1", "LED G"}) {
            QVERIFY2(!parseBoardLine(line).has_value(), line);
        }
    }

    void smithWalksWhileTheButtonIsHeldAndStopsAtOnce() {
        Game game = makeGame();
        const double start = game.smith()->position().x;
        game.walkSmith(1);
        run(game, 2.0);
        const double right = game.smith()->position().x;
        QVERIFY(std::abs(right - start - 2.0 * Smith::kSpeed) <= 0.01);
        game.walkSmith(0);
        run(game, 1.0);
        QCOMPARE(game.smith()->position().x, right);
        game.walkSmith(-1);
        run(game, 1.0);
        QVERIFY(std::abs(right - game.smith()->position().x - Smith::kSpeed) <= 0.01);
    }

    void smithStaysOnTheVisibleRoad() {
        Game game = makeGame();
        game.walkSmith(-1);
        run(game, 40.0);
        QVERIFY(std::abs(game.smith()->position().x) <= 1.0);
        game.walkSmith(1);
        run(game, 40.0);
        QVERIFY(std::abs(game.smith()->position().x - kMapWidth) <= 1.0);
    }

    void releasingDuringPauseStopsHim() {
        Game game = makeGame();
        game.walkSmith(1);
        run(game, 1.0);
        const double x = game.smith()->position().x;
        game.setPaused(true);
        run(game, 1.0);
        QCOMPARE(game.smith()->position().x, x);
        game.walkSmith(0);
        game.setPaused(false);
        run(game, 1.0);
        QCOMPARE(game.smith()->position().x, x);
    }

    void releasingDuringTheSlamStopsHim() {
        Game game = makeGame();
        game.walkSmith(1);
        run(game, 1.0);
        QVERIFY(game.slamSmith());
        run(game, 0.2);
        const double x = game.smith()->position().x;
        game.walkSmith(0);
        run(game, 2.0);
        QCOMPARE(game.smith()->position().x, x);
    }

    void mouseOrderSurvivesReleasingTheButton() {
        Game game = makeGame();
        game.walkSmith(1);
        run(game, 1.0);
        QVERIFY(game.moveSmith({450.0, 100.0}));
        game.walkSmith(0);
        run(game, 10.0);
        QVERIFY(std::abs(game.smith()->position().x - 450.0) <= 1.0);
    }

    void walkingWithoutSmithIsHarmless() {
        Game plain(Path({{0, 100}, {1000, 100}}), Player(0, 5), WaveManager(std::vector<Wave>{}, 0.0));
        plain.walkSmith(1);
        plain.walkSmith(0);
        QVERIFY(!plain.slamSmith());
        QVERIFY(plain.smith() == nullptr);
        QVERIFY(boardLightFor(plain) == BoardLight::Off);
    }

    void lightFollowsTheSmith() {
        Game game = makeGame();
        QVERIFY(boardLightFor(game) == BoardLight::Ready);
        QVERIFY(game.slamSmith());
        QVERIFY(boardLightFor(game) == BoardLight::Charging);
        run(game, Smith::kSlamCooldown + 1.0);
        QVERIFY(boardLightFor(game) == BoardLight::Ready);
        QCOMPARE(boardLightLine(BoardLight::Ready), std::string("LED G\n"));
        QCOMPARE(boardLightLine(BoardLight::Charging), std::string("LED R\n"));
        QCOMPARE(boardLightLine(BoardLight::Fallen), std::string("LED B\n"));
        QCOMPARE(boardLightLine(BoardLight::Off), std::string("LED O\n"));
    }
};

QTEST_GUILESS_MAIN(TestBoard)
#include "test_board.moc"
