#include "Canvas.h"
#include "Controls.h"
#include <QApplication>
#include <QFileDialog>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QVBoxLayout>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { background: black; color: #d6d6d6; font: 12px "Segoe UI"; }
        QSplitter::handle { background: #191919; }
        QTabWidget::pane, QScrollArea { border: none; }
        QTabBar::tab { border: 0; background: black; font-weight: bold; padding: 11px 9px; color: #919191; }
        QTabBar::tab:selected, QTabBar::tab:hover { color: #ff965e; }
        QLineEdit, QComboBox, QDoubleSpinBox, QPushButton {
            border: none; background: #121212; padding: 3px 6px; min-height: 18px;
        }
        QComboBox QAbstractItemView { selection-background-color: #66351e; }
        QPushButton:hover, QComboBox:hover, QDoubleSpinBox:hover { background: #292929; }
        QPushButton:pressed { color: #ff965e; }
        QPushButton[section="true"] { text-align: left; color: #ff965e; background: black; padding: 4px; }
        QPushButton[section="true"]:hover { background: #15100e; }
        QPushButton[action="true"] { font-weight: bold; min-height: 25px; color: white; }
        QScrollBar:vertical { width: 6px; background: black; }
        QScrollBar::handle:vertical { background: #414141; min-height: 24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QLabel#status { background: #1c1c1c; padding: 6px; color: #bbbbbb; }
    )");

    QSplitter window;
    window.setWindowTitle("FilmQT");
    window.setHandleWidth(2);
    window.setChildrenCollapsible(false);
    auto *left = new QWidget;
    auto *column = new QVBoxLayout(left);
    column->setContentsMargins(14, 12, 10, 6);
    auto *canvas = new Canvas;
    column->addWidget(canvas, 1);
    auto *bar = new QHBoxLayout;
    bar->setSpacing(4);
    auto *status = new QLabel("Ready");
    status->setObjectName("status");
    status->setTextFormat(Qt::PlainText);
    status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    bar->addWidget(status, 1);
    QObject::connect(canvas, &Canvas::statusChanged, status, &QLabel::setText);
    for (int factor : {1, 2, 4}) {
        auto *button = new QPushButton(QString::number(100 * factor) + "%");
        bar->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, canvas, [=] { canvas->setZoom(factor); });
    }
    auto *reset = new QPushButton("reset view");
    QObject::connect(reset, &QPushButton::clicked, canvas, &Canvas::resetView);
    bar->addWidget(reset);
    column->addLayout(bar);
    window.addWidget(left);
    window.addWidget(createControls(canvas));
    window.setStretchFactor(0, 1);
    window.resize(1480, 940);
    window.setSizes({1060, 420});

    QObject::connect(canvas, &Canvas::browse, &window, [&] {
        const auto path = QFileDialog::getOpenFileName(&window, "Import RGB", {},
            "Images (*.jpg *.jpeg *.png *.tif *.tiff *.exr *.bmp *.hdr);;All files (*)");
        if (!path.isEmpty()) canvas->open(path);
    });
    new QShortcut(QKeySequence::Open, &window, [=] { emit canvas->browse(); });
    new QShortcut(QKeySequence("Ctrl+0"), &window, [=] { canvas->resetView(); });
    window.show();
    if (app.arguments().size() > 1) canvas->open(app.arguments().at(1));
    return app.exec();
}
