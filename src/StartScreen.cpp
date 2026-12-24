#include "ktd/StartScreen.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "ktd/SwordView.h"

namespace ktd {

StartScreen::StartScreen(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("startScreen");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet("#startScreen { background: #1b2430; }"
                  "QLabel { color: white; }"
                  "QPushButton { background: #2e8c3c; color: white; border: 2px solid white; border-radius: 10px; padding: 12px 36px; }"
                  "QPushButton:hover { background: #3aa84b; }");

    auto* title = new QLabel("Kingdom TD", this);
    title->setFont(QFont("Arial", 40, QFont::Bold));
    auto* subtitle = new QLabel("Kies een level", this);
    subtitle->setFont(QFont("Arial", 16));

    auto* menu = new QVBoxLayout;
    menu->setSpacing(18);
    menu->addStretch();
    menu->addWidget(title, 0, Qt::AlignCenter);
    menu->addWidget(subtitle, 0, Qt::AlignCenter);
    for (const int number : {1, 3}) {
        auto* button = new QPushButton(QString("Level %1").arg(number), this);
        button->setFont(QFont("Arial", 16, QFont::Bold));
        connect(button, &QPushButton::clicked, this, [this, number]() { emit levelChosen(number); });
        menu->addWidget(button, 0, Qt::AlignCenter);
    }
    menu->addStretch();

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 40, 0);
    layout->addWidget(new SwordView(this), 1);
    layout->addLayout(menu, 1);
}

}
