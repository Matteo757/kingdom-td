#ifndef KTD_STARTSCREEN_H
#define KTD_STARTSCREEN_H

#include <QWidget>

namespace ktd {

// Het eerste scherm van het spel: links het draaiende 3D-zwaard (SwordView), rechts de titel en een knop per level.
class StartScreen : public QWidget {
    Q_OBJECT

public:
    explicit StartScreen(QWidget* parent = nullptr);

signals:
    void levelChosen(int number);
};

}

#endif  // KTD_STARTSCREEN_H
