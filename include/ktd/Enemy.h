#ifndef KTD_ENEMY_H
#define KTD_ENEMY_H

#include <cstdint>
#include <string>
#include "ktd/Damage.h"

namespace ktd {

// Vereiste 7: 7. useful and correct base class
// Enemy is de basisklasse van Goblin, Skeleton, Orc, DarkMage en StoneGolem. Health, armor, magic resist en de positie op de route staan
// hier één keer, samen met de code die ermee werkt (takeDamage(), advance(), setBlocked()). Een afgeleide klasse geeft haar
// stats door aan deze constructor, vult speed(), name() en reward() in en erft de rest; een aanpassing aan de schadeformule
// geldt zo meteen voor elke vijand.
// Vereiste 8: 8. useful and correct abstract base class
// Enemy heeft pure virtual functies (speed, name) en kan dus nooit zelf aangemaakt worden; het bundelt wat elke vijand gemeen heeft (health, armor, positie op het pad).
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// health, armor en magic resist zijn private; de enige manier om schade toe te brengen is takeDamage(), zodat de schadeformule nergens omzeild kan worden.
class Enemy {
public:
    Enemy(double health, std::uint8_t armor, std::uint8_t magicResist);
    explicit Enemy(double health);   // vijand zonder armor en magic resist (bv. Goblin)
    virtual ~Enemy();

    // Niet kopieerbaar: zie Tower. Bovendien is het id hieronder daardoor echt uniek per vijand.
    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;


    // Vereiste 9: 9. useful and correct virtual function
    // speed(), name(), reward() en attackPower() zijn per vijandtype anders; via een Enemy-pointer wordt automatisch de juiste versie van Skeleton, Goblin, Orc, DarkMage of StoneGolem opgeroepen.
    // attackPower() heeft een standaardwaarde (Skeleton en Goblin gebruiken die), Orc, DarkMage en StoneGolem overschrijven hem: virtual met een zinnige default.
    virtual double speed() const = 0;
    virtual std::string name() const = 0;
    virtual int reward() const = 0;
    // Schade per seconde die deze vijand een soldaat toebrengt die hem tegenhoudt.
    virtual double attackPower() const { return 5.0; }
    virtual int livesCost() const { return 1; }           // zoveel levens verliest de speler als hij het einde haalt
    virtual double stunFactor() const { return 1.0; }     // 0.5 = een verdoving duurt bij hem maar half zo lang
    virtual bool isBoss() const { return false; }         // een eindbaas krijgt een grote levensbalk bovenaan

    // Uniek nummer, nooit hergebruikt tijdens een programma-run. Wie een Enemy* bewaart (Soldier) onthoudt ook het id,
    // zodat hij kan controleren of die vijand nog bestaat zonder dat een nieuw object op hetzelfde adres hem kan misleiden.
    std::uint64_t id() const;
    void update(double dt);
    void takeDamage(const Damage& damage);
    
    // Vereiste 32: 32. useful getters and setters for member variables
    // m_blocked en m_lateral zijn private; andere klassen lezen en wijzigen ze alleen via deze functies.
    // - setBlocked()/isBlocked(): BarracksTower zet een vijand stil als een soldaat hem aanvalt en laat hem later weer los;
    //   advance() laat hem dan niet lopen en GameView toont de aanvalsanimatie.
    // - setLateral()/lateral(): Game kiest bij het verschijnen hoe ver de vijand naast het midden van de weg loopt en
    //   enemyPosition() gebruikt die afstand om hem op de juiste plek te tekenen.
    // health en distance hebben bewust alleen een getter: die veranderen enkel via takeDamage() en advance().
    void setBlocked(bool blocked);
    bool isBlocked() const;

    // Verdoofd: de vijand staat stil en doet geen schade. recover() laat de verdoving uitwerken; Game roept het elke tick op.
    void stun(double seconds);
    bool isStunned() const;
    void recover(double dt);

    // Beweging met botsing: Game bepaalt hoever een vijand vooruit en zijwaarts gaat (zie Game::moveEnemies).
    void advance(double distance);   // loopt zo ver langs de route (niet als hij dood is of tegengehouden wordt)
    double lateral() const;          // zijwaartse afstand tot het midden van de weg in px (zie Game::enemyPosition)
    void setLateral(double offset);
    double health() const;
    double maxHealth() const;
    double distance() const;
    bool isDead() const;

private:
    double m_health;
    double m_maxHealth;
    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // Armor en magic resist zijn percentages van 0 tot 100. Dat past in één byte (uint8_t is een unsigned char, 0 tot 255),
    // terwijl een int er vier gebruikt. Negatieve waarden bestaan hier niet, dus unsigned past ook bij de betekenis.
    std::uint8_t m_armor;
    std::uint8_t m_magicResist;
    double m_distance = 0.0;
    bool m_blocked = false;
    double m_stunTime = 0.0;    // hoe lang hij nog verdoofd is (s)
    double m_lateral = 0.0;
    std::uint64_t m_id;
};

}

#endif  // KTD_ENEMY_H
