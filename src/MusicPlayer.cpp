#include "ktd/MusicPlayer.h"

#include <QDir>
#include <QUrl>

namespace ktd {

namespace {

constexpr float kVolume = 0.4f;

}

MusicPlayer::MusicPlayer(QObject* parent)
    : QObject(parent)
    , m_player(this)
    , m_output(this)
{
    m_output.setVolume(kVolume);
    m_player.setAudioOutput(&m_output);
    m_player.setLoops(QMediaPlayer::Infinite);
}

// Speelt het eerste geluidsbestand in de map af; een lege of ontbrekende map betekent gewoon geen muziek.
void MusicPlayer::playFolder(const QString& folder)
{
    const QDir dir(folder);
    const QStringList files = dir.entryList({"*.mp3", "*.ogg", "*.wav", "*.flac"}, QDir::Files, QDir::Name);
    if (files.isEmpty()) {
        return;
    }
    m_player.setSource(QUrl::fromLocalFile(dir.absoluteFilePath(files.first())));
    m_player.play();
}

void MusicPlayer::setMuted(bool muted)
{
    m_output.setMuted(muted);
}

bool MusicPlayer::isMuted() const
{
    return m_output.isMuted();
}

}
