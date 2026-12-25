#include "ktd/BoardProtocol.h"

#include <charconv>
#include "ktd/Game.h"

namespace ktd {

namespace {

const std::string kSlider = "SLIDER ";
constexpr int kSliderMax = 100;

}

std::optional<BoardCommand> parseBoardLine(const std::string& line)
{
    if (line == "BUTTON 1") {
        return BoardCommand{BoardCommand::Type::Slam};
    }
    if (line == "BUTTON 2") {
        return BoardCommand{BoardCommand::Type::NextWave};
    }
    if (line.rfind(kSlider, 0) != 0) {
        return std::nullopt;
    }
    int place = 0;
    const char* end = line.data() + line.size();
    const auto [stop, error] = std::from_chars(line.data() + kSlider.size(), end, place);
    if (error != std::errc() || stop != end || place < 0 || place > kSliderMax) {
        return std::nullopt;
    }
    return BoardCommand{BoardCommand::Type::MoveSmith, static_cast<double>(place) / kSliderMax};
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
