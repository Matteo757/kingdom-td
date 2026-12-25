#include <QtTest>
#include <cmath>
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
    void readsButtonsAndSlider() {
        QVERIFY(parseBoardLine("BUTTON 1")->type == BoardCommand::Type::Slam);
        QVERIFY(parseBoardLine("BUTTON 2")->type == BoardCommand::Type::NextWave);
        const auto slider = parseBoardLine("SLIDER 25");
        QVERIFY(slider.has_value() && slider->type == BoardCommand::Type::MoveSmith);
        QCOMPARE(slider->part, 0.25);
        QCOMPARE(parseBoardLine("SLIDER 0")->part, 0.0);
        QCOMPARE(parseBoardLine("SLIDER 100")->part, 1.0);
    }

    void ignoresBrokenLines() {
        for (const char* line : {"", "BUTTON", "BUTTON 3", "TTON 1", "SLIDER", "SLIDER ", "SLIDER 101", "SLIDER -1", "SLIDER 5x", "LED G"}) {
            QVERIFY2(!parseBoardLine(line).has_value(), line);
        }
    }

    void sliderEndsAreTheVisibleEndsOfTheRoad() {
        Game game = makeGame();
        QVERIFY(game.steerSmith(0.0));
        run(game, 40.0);
        QVERIFY(std::abs(game.smith()->position().x) <= 1.0);
        QVERIFY(game.steerSmith(0.5));
        run(game, 40.0);
        QVERIFY(std::abs(game.smith()->position().x - kMapWidth / 2) <= 1.0);
        QVERIFY(game.steerSmith(1.0));
        run(game, 40.0);
        QVERIFY(std::abs(game.smith()->position().x - kMapWidth) <= 1.0);
    }

    void sliderDoesNothingDuringPauseOrWithoutSmith() {
        Game game = makeGame();
        game.setPaused(true);
        QVERIFY(!game.steerSmith(0.2));
        Game plain(Path({{0, 100}, {1000, 100}}), Player(0, 5), WaveManager(std::vector<Wave>{}, 0.0));
        QVERIFY(!plain.steerSmith(0.2));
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
