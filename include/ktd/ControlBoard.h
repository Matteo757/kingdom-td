#ifndef KTD_CONTROLBOARD_H
#define KTD_CONTROLBOARD_H

#include <QObject>
#include <QSerialPort>
#include <QString>
#include <QTimer>
#include "ktd/BoardProtocol.h"

namespace ktd {

// Vereiste 59: 59. project that communicates (e.g. UART, BT) with hardware
// ControlBoard praat via UART (over de USB-kabel, 115200 baud) met een PSoC 6-bord, de CY8CKIT-062-WIFI-BT. Het werkt in twee
// richtingen. Het bord stuurt wat de speler aanraakt: de slider zet de Smid op de weg, knop 1 is zijn hamerslag en knop 2
// start de volgende wave. Het spel stuurt de toestand van de Smid terug en het bord toont die met zijn RGB-led: groen = de
// hamerslag is klaar, rood = hij herlaadt, blauw = de Smid is gesneuveld. Het bord mag op elk moment ingestoken of
// uitgetrokken worden; zonder bord speel je gewoon met de muis. Het programma op het bord zelf staat in firmware/main.c.
class ControlBoard : public QObject {
    Q_OBJECT

public:
    explicit ControlBoard(QObject* parent = nullptr);

    bool open(const QString& portName);   // verbindt met deze poort; gebeurt vanzelf als er een bord ingestoken is
    bool isConnected() const;

public slots:
    void setLight(BoardLight light);

signals:
    void smithMoved(double part);   // 0 = begin van de weg, 1 = einde
    void slamPressed();
    void wavePressed();

private:
    void checkConnection();   // zoekt een bord of laat het verbonden bord weten dat het spel er nog is
    void readLines();
    void handleError();
    void sendLight();

    QSerialPort m_port;
    QTimer m_timer;
    BoardLight m_light = BoardLight::Off;
    bool m_warned = false;   // één waarschuwing volstaat als de poort bezet is
};

}

#endif  // KTD_CONTROLBOARD_H
