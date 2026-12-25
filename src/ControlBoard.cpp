#include "ktd/ControlBoard.h"

#include <QByteArray>
#include <QDebug>
#include <QIODevice>
#include <QSerialPortInfo>
#include <optional>
#include <string>

namespace ktd {

namespace {

constexpr quint16 kCypressVendor = 0x04B4;   // de maker van KitProg3, de USB-chip op het bord
constexpr int kSearchMs = 3000;              // zo dikwijls zoeken we een bord
constexpr int kKeepAliveMs = 1000;           // het bord dooft zijn led als het 3 s niets hoort
constexpr int kWalkTimeoutMs = 600;          // het bord herhaalt "WALK" ongeveer elke 0,15 s zolang een knop ingedrukt is
constexpr qint64 kLongestLine = 64;

}

ControlBoard::ControlBoard(QObject* parent)
    : QObject(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, &ControlBoard::readLines);
    // Pas na de fout zelf afhandelen: de poort sluiten terwijl ze nog bezig is, mag niet.
    connect(&m_port, &QSerialPort::errorOccurred, this, &ControlBoard::handleError, Qt::QueuedConnection);
    connect(&m_timer, &QTimer::timeout, this, &ControlBoard::checkConnection);
    m_walkTimeout.setSingleShot(true);
    m_walkTimeout.setInterval(kWalkTimeoutMs);
    connect(&m_walkTimeout, &QTimer::timeout, this, [this]() { setWalk(0); });
    m_timer.start(kSearchMs);
    checkConnection();
}

bool ControlBoard::open(const QString& portName)
{
    m_port.close();
    m_port.setPortName(portName);
    m_port.setBaudRate(QSerialPort::Baud115200);   // 8 databits, geen pariteit en 1 stopbit zijn de standaard
    if (!m_port.open(QIODevice::ReadWrite)) {
        if (!m_warned) {
            qWarning() << "Bord gevonden op" << portName << "maar niet te openen:" << m_port.errorString();
            m_warned = true;
        }
        return false;
    }
    m_warned = false;
    qInfo() << "Verbonden met het bord op" << portName;
    m_timer.start(kKeepAliveMs);
    sendLight();
    return true;
}

bool ControlBoard::isConnected() const
{
    return m_port.isOpen();
}

void ControlBoard::setLight(BoardLight light)
{
    m_light = light;
    sendLight();
}

void ControlBoard::checkConnection()
{
    if (m_port.isOpen()) {
        sendLight();
        return;
    }
    for (const QSerialPortInfo& info : QSerialPortInfo::availablePorts()) {
        if (info.vendorIdentifier() == kCypressVendor && open(info.portName())) {
            return;
        }
    }
}

void ControlBoard::readLines()
{
    while (m_port.canReadLine()) {
        const std::string line = m_port.readLine().trimmed().toStdString();
        const std::optional<BoardCommand> command = parseBoardLine(line);
        if (!command.has_value()) {
            continue;
        }
        switch (command->type) {
        case BoardCommand::Type::Walk:
            setWalk(command->direction);
            break;
        case BoardCommand::Type::Slam:
            emit slamPressed();
            break;
        }
    }
    if (m_port.bytesAvailable() > kLongestLine) {
        m_port.readAll();   // geen regels: dit is ons programma niet
    }
}

void ControlBoard::handleError()
{
    // error() is leeg als de melding nog van een vorige, mislukte poging was en deze poort gewoon werkt.
    if (!m_port.isOpen() || m_port.error() == QSerialPort::NoError) {
        return;
    }
    qWarning() << "Verbinding met het bord verbroken:" << m_port.errorString();
    m_port.close();
    m_timer.start(kSearchMs);
}

void ControlBoard::setWalk(int direction)
{
    if (direction == 0) {
        m_walkTimeout.stop();
    } else {
        m_walkTimeout.start();   // begint bij elke herhaling opnieuw
    }
    if (m_walk != direction) {
        m_walk = direction;
        emit walkChanged(direction);
    }
}

void ControlBoard::sendLight()
{
    if (m_port.isOpen()) {
        m_port.write(QByteArray::fromStdString(boardLightLine(m_light)));
    }
}

}
