#ifndef KTD_SWORDVIEW_H
#define KTD_SWORDVIEW_H

#include <QElapsedTimer>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLWidget>
#include <QPointF>
#include <QTimer>
#include <vector>
#include "ktd/ObjModel.h"

namespace ktd {

// Vereiste 57: 57. usage of OpenGL or other 3D engine
// SwordView tekent met OpenGL een zwaard in 3D dat ronddraait op het startscherm; met de muis kan de speler het zelf draaien.
// - initializeGL() stuurt de hoekpunten van het model één keer naar het geheugen van de grafische kaart (vertex buffer).
// - De vertex shader berekent per hoekpunt waar het op het scherm komt. Daarvoor vermenigvuldigt hij de positie met een matrix
//   die de draaiing, de afstand tot de camera en het perspectief bevat.
// - De fragment shader berekent per pixel de kleur: hoe meer een vlak naar de lamp gericht is, hoe lichter.
// - De dieptebuffer zorgt dat de achterkant van het zwaard niet door de voorkant heen getekend wordt.
// Per beeld verandert alleen de matrix, dus paintGL() moet het model nooit opnieuw doorsturen.
class SwordView : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit SwordView(QWidget* parent = nullptr);
    ~SwordView() override;

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void turn();   // draait het zwaard een stukje verder, afhankelijk van de verstreken tijd

    std::vector<ModelVertex> m_vertices;
    QOpenGLShaderProgram m_program;
    QOpenGLBuffer m_buffer{QOpenGLBuffer::VertexBuffer};
    QTimer m_timer;
    QElapsedTimer m_clock;
    QPointF m_lastMouse;
    bool m_dragging = false;
    float m_yaw = 0.0f;      // draaiing rond de verticale as, in graden
    float m_pitch = 12.0f;   // kanteling naar de kijker toe, in graden
};

}

#endif  // KTD_SWORDVIEW_H
