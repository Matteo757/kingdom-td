#include "ktd/MusicPlayer.h"

#include <QDebug>
#include <QDir>
#include <QRandomGenerator>
#include <QUrl>
#include <algorithm>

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
    // Via de wachtrij van Qt: zo laden we het volgende nummer pas als de speler klaar is met zijn eigen melding.
    connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, &MusicPlayer::handleStatus, Qt::QueuedConnection);
}

void MusicPlayer::play(const QString& folder, const QString& name)
{
    if (name == m_name) {
        return;
    }
    m_name = name;
    m_queue.clear();
    m_current.clear();
    m_tracks.clear();
    m_failures = 0;
    const QDir dir(folder);
    for (const QString& file : dir.entryList({"*.mp3", "*.ogg", "*.wav", "*.flac"}, QDir::Files, QDir::Name)) {
        if (file.startsWith(name, Qt::CaseInsensitive)) {
            m_tracks.append(dir.absoluteFilePath(file));
        }
    }
    if (m_tracks.isEmpty()) {
        qWarning() << "Geen muziek gevonden voor" << name << "in" << folder;
    }
    playNext();
}

// Elk nummer komt één keer aan de beurt voor er een tweede keer komt, en nooit twee keer na elkaar.
void MusicPlayer::playNext()
{
    if (m_tracks.isEmpty()) {
        m_player.stop();
        return;
    }
    if (m_queue.isEmpty()) {
        m_queue = m_tracks;
        std::shuffle(m_queue.begin(), m_queue.end(), *QRandomGenerator::global());
        if (m_queue.size() > 1 && m_queue.first() == m_current) {
            m_queue.swapItemsAt(0, m_queue.size() - 1);
        }
    }
    m_current = m_queue.takeFirst();
    m_player.setLoops(m_tracks.size() == 1 ? QMediaPlayer::Infinite : QMediaPlayer::Once);
    m_player.setSource(QUrl::fromLocalFile(m_current));
    m_player.play();
}

void MusicPlayer::handleStatus()
{
    // We vragen de toestand hier zelf op: sinds de melding kan er al een ander nummer gestart zijn.
    if (m_player.mediaStatus() == QMediaPlayer::EndOfMedia) {
        m_failures = 0;
        playNext();
    } else if (m_player.mediaStatus() == QMediaPlayer::InvalidMedia) {
        qWarning() << "Muziekbestand kan niet afgespeeld worden:" << m_current;
        if (++m_failures < m_tracks.size()) {   // anders blijven we eeuwig proberen als geen enkel bestand werkt
            playNext();
        }
    }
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
