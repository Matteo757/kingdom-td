#include <QtTest>
#include <algorithm>
#include <cmath>
#include "ktd/ObjModel.h"

using namespace ktd;

class TestObjModel : public QObject {
    Q_OBJECT

private:
    static bool near(float a, float b) { return std::abs(a - b) < 1e-5f; }

private slots:
    void triangleGivesThreeVerticesWithNormal() {
        const auto vertices = parseObj("v 0 0 0\nv 1 0 0\nv 0 2 0\nf 1 2 3\n");
        QCOMPARE(vertices.size(), std::size_t(3));
        for (const ModelVertex& vertex : vertices) {
            QVERIFY(near(vertex.normal[0], 0.0f) && near(vertex.normal[1], 0.0f) && near(vertex.normal[2], 1.0f));
        }
    }

    void quadBecomesTwoTriangles() {
        QCOMPARE(parseObj("v 0 0 0\nv 1 0 0\nv 1 2 0\nv 0 2 0\nf 1/1/1 2/2/1 3//1 4\n").size(), std::size_t(6));
    }

    void negativeIndicesCountFromTheEnd() {
        QCOMPARE(parseObj("v 0 0 0\nv 1 0 0\nv 0 2 0\nf -3 -2 -1\n").size(), std::size_t(3));
    }

    void colorsComeFromTheMaterialFile() {
        const std::string points = "v 0 0 0\nv 1 0 0\nv 0 2 0\n";
        const auto vertices = parseObj(points + "usemtl Goud\nf 1 2 3\nusemtl Onbekend\nf 1 2 3\n", "newmtl Goud\r\nKd 1 0.5 0\r\n");
        QVERIFY(near(vertices[0].color[0], 1.0f) && near(vertices[0].color[1], 0.5f) && near(vertices[0].color[2], 0.0f));
        QVERIFY(near(vertices[3].color[0], vertices[3].color[2]));   // onbekend materiaal: grijs
    }

    void longestSideBecomesTheHeight_data() {
        QTest::addColumn<QString>("points");
        QTest::newRow("x") << "v 10 0 0\nv 50 0 0\nv 10 3 1\n";
        QTest::newRow("y") << "v 0 10 0\nv 0 50 0\nv 1 10 3\n";
        QTest::newRow("z") << "v 0 0 10\nv 0 0 50\nv 3 1 10\n";
    }

    void longestSideBecomesTheHeight() {
        QFETCH(QString, points);
        const auto vertices = parseObj(points.toStdString() + "f 1 2 3\n");
        const auto [low, high] = std::minmax_element(vertices.begin(), vertices.end(),
            [](const ModelVertex& a, const ModelVertex& b) { return a.position[1] < b.position[1]; });
        QVERIFY(near(low->position[1], -1.0f));
        QVERIFY(near(high->position[1], 1.0f));
    }

    void invalidModelsAreRejected() {
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj(""));
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj("v 0 0 0\nv 1 0 0\nf 1 2\n"));
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n"));
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 x\n"));
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj("v 0 nul 0\n"));
        QVERIFY_THROWS_EXCEPTION(ModelError, parseObj("v 1 1 1\nf 1 1 1\n"));
    }
};

QTEST_APPLESS_MAIN(TestObjModel)
#include "test_objmodel.moc"
