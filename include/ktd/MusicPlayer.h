#ifndef KTD_MUSICPLAYER_H
#define KTD_MUSICPLAYER_H

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QString>
#include <QStringList>

namespace ktd {

// Speelt de achtergrondmuziek. Eén nummer herhaalt zich; meerdere nummers komen in willekeurige volgorde na elkaar.
class MusicPlayer : public QObject {
public:
    explicit MusicPlayer(QObject* parent = nullptr);

    // Speelt alle nummers in 'folder' waarvan de bestandsnaam met 'name' begint. Spelen die al, dan gaan ze gewoon verder.
    void play(const QString& folder, const QString& name);
    void setMuted(bool muted);   // de muziek loopt onhoorbaar door, dus ze gaat daarna gewoon verder
    bool isMuted() const;

private:
    void playNext();
    void handleStatus();

    QMediaPlayer m_player;
    QAudioOutput m_output;
    QString m_name;
    QStringList m_tracks;
    QStringList m_queue;   // de nummers die deze ronde nog moeten komen
    QString m_current;
    int m_failures = 0;    // hoeveel bestanden na elkaar niet afgespeeld konden worden
};

}

#endif  // KTD_MUSICPLAYER_H
