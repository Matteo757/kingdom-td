#ifndef KTD_BARRACKSTOWER_H
#define KTD_BARRACKSTOWER_H

#include <cstddef>
#include <memory>
#include <vector>
#include "ktd/RouteBounds.h"
#include "ktd/Soldier.h"
#include "ktd/Tower.h"

namespace ktd {

// Vereiste 6: 6. useful and correct object composition (explain why)
// BarracksTower bevat zijn Soldiers (has-a): ze bestaan alleen zolang de toren bestaat, worden door de toren aangestuurd en hebben buiten de toren geen eigen levensduur nodig.
class BarracksTower : public Tower {
public:
    static constexpr std::size_t kSoldierCount = 3;
    static constexpr double kReach = 40.0;

    BarracksTower(const Vec2& position, const Path& path);

    // De barracks schiet niet: attack() laat een soldaat een vijand overnemen en geeft daarom altijd nullopt (geen kogel).
    // update() vervangt bewust de standaard-update van Tower: die werkt met een cooldown tussen schoten (m_cooldown),
    // terwijl de barracks elke tick soldaten moet laten lopen, vechten en herboren worden. Tower::m_cooldown blijft hier
    // dus ongebruikt; elke Soldier heeft zijn eigen cooldown voor zijn slagen.
    std::optional<Projectile> attack(Enemy& target, const Path& path) override;
    void upgrade() override;
    std::optional<Projectile> update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies, const Path& path) override;
    TowerType type() const override { return TowerType::Barracks; }
    std::vector<Vec2> unitPositions() const override;
    void onSold(const std::vector<std::unique_ptr<Enemy>>& enemies) override;

    const std::vector<Soldier>& soldiers() const;

    // Vereiste 60: 60. a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
    // De extra is de barracks met verplaatsbare vlag. Andere torens schieten alleen; hier bepaalt de speler zelf waar op de weg
    // drie soldaten de vijanden tegenhouden. Wat daar allemaal bij kwam kijken:
    // - De soldaten lopen langs de route naar de vlag, volgen dus de bochten en blijven altijd op de weg (walkTo(), RouteBounds).
    // - Ze houden een vijand vast en vechten ermee. Sneuvelt een soldaat, dan loopt die vijand door en verschijnt de soldaat na
    //   8 seconden opnieuw bij de barracks. Verplaats je de vlag, dan laten ze hun vijand los en lopen ze naar de nieuwe plek.
    // - Een vijand kan intussen door een andere toren gedood en verwijderd zijn. Daarom onthoudt een soldaat ook het unieke
    //   Enemy::id() en kijkt stillExists() eerst of die vijand nog bestaat; zo wordt nooit een ongeldige pointer gebruikt.
    // - Tijdens het plaatsen volgt een vlag de muis: groen als het mag, rood met een kruis naast de weg of buiten het bereik.
    // Dit gedrag wordt getest in tests/test_flag.cpp.

    // --- De vlag (rally point) ---
    // De soldaten lopen naar de vlag en bewaken het stuk weg eromheen. Een nieuwe barracks heeft zijn vlag op het
    // punt van de weg dat het dichtst bij de toren ligt.
    // setFlag() weigert (false) alles wat niet binnen de begaanbare weg (RouteBounds) ligt. Waar de vlag verder
    // niet mag staan (buiten de kaart, op een bouwplek) beslist Game::canPlaceFlag().
    bool setFlag(const Vec2& point);
    const Vec2& flag() const;
    double flagDistance() const;   // positie van de vlag langs de route

private:
    bool hasFreeSoldier() const;
    static bool stillExists(const Soldier& soldier, const std::vector<std::unique_ptr<Enemy>>& enemies);
    double formationOffset(std::size_t index) const;     // afstand langs de weg ten opzichte van de vlag
    Vec2 positionOf(const Soldier& soldier, std::size_t index) const;

    Path m_path;
    RouteBounds m_bounds;   // de onzichtbare muren: soldaten blijven binnen de weg
    double m_homeDistance;  // het punt van de weg bij de barracks zelf (hier verschijnt een nieuwe soldaat)
    double m_flagDistance;
    Vec2 m_flagPoint;
    bool m_releaseFighters = false;   // na een verplaatste vlag laten vechtende soldaten hun vijand los
    std::vector<Soldier> m_soldiers;
};

}

#endif  // KTD_BARRACKSTOWER_H
