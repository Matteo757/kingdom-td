#ifndef KTD_MUSICPLAYER_H
#define KTD_MUSICPLAYER_H

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QString>

namespace ktd {

class MusicPlayer : public QObject {
public:
    explicit MusicPlayer(QObject* parent = nullptr);

    void playFolder(const QString& folder);
    void setMuted(bool muted);   // de muziek loopt onhoorbaar door, dus ze gaat daarna gewoon verder
    bool isMuted() const;

private:
    QMediaPlayer m_player;
    QAudioOutput m_output;
};

}

#endif  // KTD_MUSICPLAYER_H
