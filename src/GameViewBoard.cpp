#include "ktd/GameView.h"

namespace ktd {

// Wat de speler op het PSoC-bord doet. Game controleert zelf of het mag (niet in pauze, de Smid leeft nog, ...).

void GameView::walkSmith(int direction)
{
    m_game.walkSmith(direction);
}


void GameView::slamSmith()
{
    m_game.slamSmith();
}


void GameView::updateBoardLight()
{
    const BoardLight light = boardLightFor(m_game);
    if (m_boardLight != light) {
        m_boardLight = light;
        emit boardLightChanged(light);
    }
}

} // namespace ktd
