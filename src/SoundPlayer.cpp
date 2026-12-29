#include "ktd/SoundPlayer.h"

#include <QDebug>
#include <QUrl>

namespace ktd {

SoundPlayer::SoundPlayer(QObject* parent)
    : QObject(parent)
{
    // Naam in assets/sounds, hoeveel er tegelijk mogen klinken en het volume (0 tot 1; de muziek staat op 0.4).
    addVoices(Sound::Build, "Build", 2, 0.6f);
    addVoices(Sound::Coins, "Coins", 2, 0.6f);
    addVoices(Sound::Wave, "Wave", 1, 0.6f);
    addVoices(Sound::Slam, "Slam", 1, 0.8f);
    addVoices(Sound::FireFall, "FireFall", 2, 0.4f);
    addVoices(Sound::Roar, "Roar", 1, 0.8f);      // de eindbaas verschijnt
    // De inslagen van de vuurregen wisselen af tussen drie toonhoogtes. Er klinken er veel door elkaar, dus elk is stiller.
    for (int i = 0; i < 2; ++i) {
        for (const char* name : {"FireHit1", "FireHit2", "FireHit3"}) {
            addVoices(Sound::FireHit, name, 1, 0.4f);
        }
    }
}

void SoundPlayer::addVoices(Sound sound, const QString& name, int count, float volume)
{
    for (int i = 0; i < count; ++i) {
        auto* effect = new QSoundEffect(this);
        connect(effect, &QSoundEffect::statusChanged, this, [effect, name]() {
            if (effect->status() == QSoundEffect::Error) {
                qWarning() << "Geluid kan niet geladen worden:" << name;
            }
        });
        effect->setVolume(volume);
        effect->setSource(QUrl(QString("qrc:/assets/sounds/%1.wav").arg(name)));
        m_voices[sound].push_back(effect);
    }
}

void SoundPlayer::play(Sound sound)
{
    if (m_muted) {
        return;
    }
    const std::vector<QSoundEffect*>& voices = m_voices.at(sound);
    std::size_t& next = m_next[sound];
    for (std::size_t i = 0; i < voices.size(); ++i) {
        QSoundEffect* voice = voices[(next + i) % voices.size()];
        if (!voice->isPlaying()) {
            voice->play();
            next = (next + i + 1) % voices.size();
            return;
        }
    }
}

void SoundPlayer::setMuted(bool muted)
{
    m_muted = muted;
    for (const auto& [sound, voices] : m_voices) {
        for (QSoundEffect* voice : voices) {
            voice->setMuted(muted);   // ook wat nu nog klinkt, wordt stil
        }
    }
}

}
