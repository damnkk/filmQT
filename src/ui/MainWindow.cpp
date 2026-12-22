#include "MainWindow.h"
#include <QMessageBox>
#include "Canvas.h"
#include "Controls.h"
#include <QApplication>
#include <QFileDialog>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QVBoxLayout>

MainWindow::MainWindow(film::Editor &session, const SurfaceFactory &createSurface)
    : editor(session), canvas(new Canvas(createSurface)), controls(new Controls(session.parameters())) {
    setStyleSheet(R"(
        QWidget { background: black; color: #d6d6d6; font: 12px "Segoe UI"; }
        QSplitter::handle { background: #191919; }
        QTabWidget::pane, QScrollArea { border: none; }
        QTabBar::tab { border: 0; background: black; font-weight: bold; padding: 11px 9px; color: #919191; }
        QTabBar::tab:selected, QTabBar::tab:hover { color: #ff965e; }
        QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox, QPushButton {
            border: none; background: #121212; padding: 3px 6px; min-height: 18px;
        }
        QCheckBox::indicator:unchecked { background: #171717; border: 1px solid #383838; }
        QCheckBox::indicator:unchecked:hover { border-color: #ff965e; }
        QComboBox QAbstractItemView { selection-background-color: #66351e; }
        QPushButton:hover, QComboBox:hover, QDoubleSpinBox:hover, QSpinBox:hover { background: #292929; }
        QPushButton:pressed { color: #ff965e; }
        QPushButton[section="true"] { text-align: left; color: #ff965e; background: black; padding: 4px 4px 4px 42px; }
        QPushButton[section="true"]:hover { background: #15100e; }
        QPushButton[action="true"] { font-weight: bold; min-height: 25px; color: white; }
        QScrollBar:vertical { width: 6px; background: black; }
        QScrollBar::handle:vertical { background: #414141; min-height: 24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QLabel#status { background: #1c1c1c; padding: 6px; color: #bbbbbb; }
    )");

    setWindowTitle("FilmQT");
    setHandleWidth(2);
    setChildrenCollapsible(false);
    auto *left = new QWidget;
    auto *column = new QVBoxLayout(left);
    column->setContentsMargins(14, 12, 10, 6);
    column->addWidget(canvas, 1);
    auto *bar = new QHBoxLayout;
    bar->setSpacing(4);
    auto *status = new QLabel("Ready");
    status->setObjectName("status");
    status->setTextFormat(Qt::PlainText);
    status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    bar->addWidget(status, 1);
    QObject::connect(canvas, &Canvas::statusChanged, status, &QLabel::setText);
    for (auto label : {"ccw rotate", "cw rotate"}) {
        auto *button = new QPushButton(label);
        button->setEnabled(false);
        bar->addWidget(button);
    }
    for (int factor : {1, 2, 4}) {
        auto *button = new QPushButton(QString::number(100 * factor) + "%");
        bar->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, canvas, [=] { canvas->setZoom(factor); });
    }
    auto *reset = new QPushButton("reset view");
    QObject::connect(reset, &QPushButton::clicked, canvas, &Canvas::resetView);
    bar->addWidget(reset);
    column->addLayout(bar);
    addWidget(left);
    addWidget(controls);
    setStretchFactor(0, 1);
    resize(1480, 940);
    setSizes({1060, 420});

    auto browse = [this] {
        const auto path = QFileDialog::getOpenFileName(this, "Import RGB", {},
            "Images (*.jpg *.jpeg *.png *.tif *.tiff *.exr *.bmp *.hdr);;All files (*)");
        if (!path.isEmpty()) open(path);
    };
    connect(canvas, &Canvas::browse, this, browse);
    connect(controls, &Controls::browse, this, browse);
    connect(canvas, &Canvas::openRequested, this, &MainWindow::open);
    connect(controls, &Controls::edited, this, [this] {
        editor.setParameters(controls->parameters());
        collectFrame();
    });
    connect(controls, &Controls::preview, this, [this] {
        editor.preview();
        collectFrame();
    });
    poll.setInterval(8);
    connect(&poll, &QTimer::timeout, this, &MainWindow::collectFrame);
    new QShortcut(QKeySequence::Open, this, browse);
    new QShortcut(QKeySequence("Ctrl+0"), this, [this] { canvas->resetView(); });
}

void MainWindow::open(const QString &path) {
    try {
        editor.open(path.toStdString());
    } catch (const std::exception &e) {
        QMessageBox::warning(this, "Import", QString::fromUtf8(e.what()));
        return;
    }
    collectFrame();
}

void MainWindow::collectFrame() {
    auto update = editor.takeUpdate();
    if (!update) {
        if (editor.pending() && !poll.isActive()) poll.start();
        return;
    }
    poll.stop();
    if (auto *error = std::get_if<film::RenderError>(&update->result)) {
        QMessageBox::warning(this, "Preview", QString::fromStdString(error->message));
        return;
    }
    const auto path = QString::fromStdString(update->path);
    controls->setPath(path);
    canvas->present(std::get<film::RenderRequest>(std::move(update->result)), path,
                    update->sourceId != displayedSource);
    displayedSource = update->sourceId;
}
