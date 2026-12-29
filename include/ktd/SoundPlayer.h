#ifndef KTD_SOUNDPLAYER_H
#define KTD_SOUNDPLAYER_H

#include <QObject>
#include <QSoundEffect>
#include <map>
#include <vector>

namespace ktd {

enum class Sound { Build, Coins, Wave, Slam, FireFall, FireHit, Roar };

// Speelt de korte geluidseffecten. Ze worden bij het starten al ingeladen (WAV, uit de resources), zodat ze zonder
// vertraging klinken. De muziek zit in MusicPlayer.
class SoundPlayer : public QObject {
public:
    explicit SoundPlayer(QObject* parent = nullptr);

    // Elk geluid heeft een vast aantal stemmen. Zijn die allemaal bezig, dan gebeurt er niets: zo wordt het nooit te druk.
    void play(Sound sound);
    void setMuted(bool muted);

private:
    void addVoices(Sound sound, const QString& name, int count, float volume);

    std::map<Sound, std::vector<QSoundEffect*>> m_voices;   // kinderen van deze SoundPlayer
    std::map<Sound, std::size_t> m_next;                    // welke stem het eerst aan de beurt is
    bool m_muted = false;
};

}

#endif  // KTD_SOUNDPLAYER_H
