#ifndef KTD_COOLDOWN_H
#define KTD_COOLDOWN_H

#include <algorithm>

namespace ktd {

// Vereiste 34: 34. useful template function or class
// Cooldown telt een wachttijd af en is een template op het type van de tijd (T). Tower (tijd tussen twee schoten), Soldier
// (tijd tussen twee slagen) en Spell (herlaadtijd van de vuurbal) gebruiken alle drie Cooldown<double>, omdat Game in
// seconden rekent. Voor een teller in hele milliseconden werkt dezelfde klasse als Cooldown<int>, zonder kopie van de code.
template <typename T>
class Cooldown {
public:
    explicit Cooldown(T interval) : m_interval(interval), m_remaining(0) {}

    void update(T dt) { m_remaining = std::max<T>(0, m_remaining - dt); }
    bool ready() const { return m_remaining <= 0; }
    T remaining() const { return m_remaining; }
    double progress() const { return 1.0 - static_cast<double>(m_remaining) / m_interval; }   // 0 = net gebruikt, 1 = klaar
    void reset() { m_remaining = m_interval; }

private:
    T m_interval;
    T m_remaining;
};

}

#endif  // KTD_COOLDOWN_H
