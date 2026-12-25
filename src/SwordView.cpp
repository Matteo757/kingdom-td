#include "ktd/SwordView.h"

#include <QDebug>
#include <QFile>
#include <QMatrix4x4>
#include <QSurfaceFormat>
#include <algorithm>
#include <cstddef>

namespace ktd {
namespace {

constexpr float kDegreesPerSecond = 45.0f;
constexpr float kDegreesPerPixel = 0.5f;
constexpr float kMaxPitch = 80.0f;
constexpr float kLean = -18.0f;            // het zwaard staat een beetje schuin
constexpr float kCameraDistance = 3.4f;
constexpr float kViewAngle = 34.0f;        // openingshoek van de camera, in graden

const char* const kVertexShader = R"(
    attribute highp vec3 position;
    attribute highp vec3 normal;
    attribute mediump vec3 color;
    uniform highp mat4 model;
    uniform highp mat4 camera;
    varying mediump vec3 surfaceNormal;
    varying mediump vec3 surfaceColor;
    void main()
    {
        surfaceNormal = (model * vec4(normal, 0.0)).xyz;
        surfaceColor = color;
        gl_Position = camera * model * vec4(position, 1.0);
    }
)";

const char* const kFragmentShader = R"(
    varying mediump vec3 surfaceNormal;
    varying mediump vec3 surfaceColor;
    void main()
    {
        mediump vec3 n = normalize(surfaceNormal);
        if (n.z < 0.0) {
            n = -n;
        }
        mediump vec3 lamp = normalize(vec3(-0.5, 0.6, 0.8));
        mediump float light = max(dot(n, lamp), 0.0);
        mediump float shine = pow(light, 24.0) * 0.35;
        // Blender bewaart kleuren lineair; een scherm verwacht sRGB. Zonder deze omzetting is alles te donker.
        mediump vec3 screenColor = pow(surfaceColor, vec3(1.0 / 2.2));
        gl_FragColor = vec4(screenColor * (0.45 + 0.75 * light) + vec3(shine), 1.0);
    }
)";

std::string readResource(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Modelbestand niet gevonden:" << path;
        return {};
    }
    return file.readAll().toStdString();
}

}

SwordView::SwordView(QWidget* parent)
    : QOpenGLWidget(parent)
{
    QSurfaceFormat surface = format();
    surface.setDepthBufferSize(24);
    surface.setSamples(4);   // gladde randen
    surface.setAlphaBufferSize(8);
    setFormat(surface);
    setAttribute(Qt::WA_AlwaysStackOnTop);   // anders is de achtergrond van het startscherm niet te zien achter het zwaard
    setCursor(Qt::OpenHandCursor);

    try {
        m_vertices = parseObj(readResource(":/assets/models/sword.obj"), readResource(":/assets/models/sword.mtl"));
    } catch (const ModelError& error) {
        qWarning() << "Zwaard kon niet geladen worden:" << error.what();   // het startscherm werkt ook zonder zwaard
    }

    connect(&m_timer, &QTimer::timeout, this, &SwordView::turn);
    m_timer.start(16);
    m_clock.start();
}

SwordView::~SwordView()
{
    makeCurrent();   // de buffer staat op de grafische kaart en kan alleen met een actieve context vrijgegeven worden
    m_buffer.destroy();
    doneCurrent();
}

void SwordView::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);   // doorzichtig: achter het zwaard blijft het startscherm zichtbaar
    glEnable(GL_DEPTH_TEST);

    const bool ready = m_program.addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader)
                       && m_program.addShaderFromSourceCode(QOpenGLShader::Fragment, kFragmentShader)
                       && m_program.link();
    if (!ready) {
        qWarning() << "Shaders werken niet:" << m_program.log();
    }

    m_buffer.create();
    m_buffer.bind();
    m_buffer.allocate(m_vertices.data(), static_cast<int>(m_vertices.size() * sizeof(ModelVertex)));
    m_buffer.release();
}

void SwordView::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_vertices.empty() || !m_program.isLinked()) {
        return;
    }

    // Matrices werken van achter naar voor: eerst rond de eigen as draaien, dan schuin zetten, dan naar de kijker kantelen.
    QMatrix4x4 model;
    model.rotate(m_pitch, 1.0f, 0.0f, 0.0f);
    model.rotate(kLean, 0.0f, 0.0f, 1.0f);
    model.rotate(m_yaw, 0.0f, 1.0f, 0.0f);

    QMatrix4x4 camera;
    camera.perspective(kViewAngle, static_cast<float>(width()) / static_cast<float>(std::max(1, height())), 0.1f, 20.0f);
    camera.translate(0.0f, 0.0f, -kCameraDistance);

    m_program.bind();
    m_program.setUniformValue("model", model);
    m_program.setUniformValue("camera", camera);

    // Vertelt OpenGL waar positie, normaal en kleur staan in elk ModelVertex van de buffer.
    m_buffer.bind();
    const auto connectAttribute = [this](const char* name, std::size_t offset) {
        m_program.enableAttributeArray(name);
        m_program.setAttributeBuffer(name, GL_FLOAT, static_cast<int>(offset), 3, sizeof(ModelVertex));
    };
    connectAttribute("position", offsetof(ModelVertex, position));
    connectAttribute("normal", offsetof(ModelVertex, normal));
    connectAttribute("color", offsetof(ModelVertex, color));

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_vertices.size()));

    m_program.disableAttributeArray("position");
    m_program.disableAttributeArray("normal");
    m_program.disableAttributeArray("color");
    m_buffer.release();
    m_program.release();
}

void SwordView::turn()
{
    const float seconds = static_cast<float>(m_clock.restart()) / 1000.0f;
    if (m_dragging) {
        return;   // de speler draait nu zelf
    }
    m_yaw += kDegreesPerSecond * seconds;
    update();
}

void SwordView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_lastMouse = event->position();
        setCursor(Qt::ClosedHandCursor);
    }
}

void SwordView::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging) {
        return;
    }
    const QPointF moved = event->position() - m_lastMouse;
    m_lastMouse = event->position();
    m_yaw += static_cast<float>(moved.x()) * kDegreesPerPixel;
    m_pitch = std::clamp(m_pitch + static_cast<float>(moved.y()) * kDegreesPerPixel, -kMaxPitch, kMaxPitch);
    update();
}

void SwordView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
    }
}

}
