#include "ktd/BoardProtocol.h"

#include "ktd/Game.h"

namespace ktd {

std::optional<BoardCommand> parseBoardLine(const std::string& line)
{
    if (line == "SLAM") {
        return BoardCommand{BoardCommand::Type::Slam};
    }
    if (line == "WALK -1") {
        return BoardCommand{BoardCommand::Type::Walk, -1};
    }
    if (line == "WALK 0") {
        return BoardCommand{BoardCommand::Type::Walk, 0};
    }
    if (line == "WALK 1") {
        return BoardCommand{BoardCommand::Type::Walk, 1};
    }
    return std::nullopt;
}

std::string boardLightLine(BoardLight light)
{
    switch (light) {
    case BoardLight::Ready:
        return "LED G\n";
    case BoardLight::Charging:
        return "LED R\n";
    case BoardLight::Fallen:
        return "LED B\n";
    case BoardLight::Off:
        break;
    }
    return "LED O\n";
}

BoardLight boardLightFor(const Game& game)
{
    const Smith* smith = game.smith();
    if (smith == nullptr || game.isGameOver() || game.isWon()) {
        return BoardLight::Off;
    }
    if (!smith->body().alive()) {
        return BoardLight::Fallen;
    }
    return smith->canSlam() ? BoardLight::Ready : BoardLight::Charging;
}

}
