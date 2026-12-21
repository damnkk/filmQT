#include "Controls.h"
#include "Canvas.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QTabBar>

namespace {
QIcon headerIcon(QChar glyph, bool expanded) {
    QPixmap icon(36, 18);
    icon.fill(Qt::transparent);
    QPainter p(&icon);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#ff965e"), 1.4));
    const QPolygonF arrow = expanded ? QPolygonF{{2,7},{6,11},{10,7}}
                                     : QPolygonF{{4,5},{8,9},{4,13}};
    p.drawPolyline(arrow);
    p.setFont(QFont("Segoe MDL2 Assets", 10));
    p.drawText(QRect(16,0,20,18), Qt::AlignCenter, QString(glyph));
    return QIcon(icon);
}

QVBoxLayout *page(QTabWidget *tabs, QString name) {
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 10, 6, 6);
    layout->setSpacing(2);
    layout->setAlignment(Qt::AlignTop);
    scroll->setWidget(content);
    tabs->addTab(scroll, name);
    return layout;
}

class Section {
    QFormLayout *form;
public:
    Section(QVBoxLayout *page, QString title, char16_t glyph, bool expanded = false) {
        auto *header = new QPushButton(title);
        header->setProperty("section", true);
        header->setCheckable(true);
        header->setIconSize({36,18});
        auto *line = new QFrame;
        line->setFixedHeight(1);
        line->setStyleSheet("background:#161616");
        auto *row = new QHBoxLayout;
        row->addWidget(header);
        row->addWidget(line, 1);
        page->addLayout(row);

        auto *body = new QWidget;
        form = new QFormLayout(body);
        form->setContentsMargins(23, 7, 6, 9);
        form->setSpacing(5);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        page->addWidget(body);
        auto toggle = [=](bool open) {
            header->setIcon(headerIcon(glyph, open));
            body->setVisible(open);
        };
        QObject::connect(header, &QPushButton::toggled, body, toggle);
        header->setChecked(expanded);
        toggle(expanded);
    }

    Section &number(QString label, double value) {
        auto *box = new QDoubleSpinBox;
        box->setButtonSymbols(QAbstractSpinBox::NoButtons);
        box->setRange(-100000, 100000);
        box->setSingleStep(0.1);
        box->setValue(value);
        form->addRow(label, box);
        return *this;
    }

    Section &check(QString label, bool value = true) {
        auto *box = new QCheckBox;
        box->setChecked(value);
        form->addRow(label, box);
        return *this;
    }

    Section &choice(QString label, QStringList options) {
        auto *box = new QComboBox;
        box->addItems(options);
        form->addRow(label, box);
        return *this;
    }

    void file(Canvas *canvas) {
        auto *row = new QHBoxLayout;
        auto *path = new QLineEdit;
        path->setReadOnly(true);
        auto *button = new QPushButton("select file");
        row->addWidget(path, 1);
        row->addWidget(button);
        form->addRow(row);
        if (canvas) {
            QObject::connect(button, &QPushButton::clicked, canvas, &Canvas::browse);
            QObject::connect(canvas, &Canvas::loaded, path, &QLineEdit::setText);
        } else {
            button->setEnabled(false);
            path->setPlaceholderText("RAW import unavailable");
        }
    }

    void placeholder(QString text) {
        auto *button = new QPushButton(text);
        button->setEnabled(false);
        form->addRow(button);
    }
};
}

QWidget *createControls(Canvas *canvas) {
    auto *panel = new QWidget;
    panel->setMinimumWidth(350);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(8, 6, 12, 6);
    auto *tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    tabs->tabBar()->setDrawBase(false);
    layout->addWidget(tabs, 1);

    auto *main = page(tabs, "MAIN");
    Section(main, "import rgb", 0xe91b, true).file(canvas);
    Section raw(main, "import raw", 0xe8b9);
    raw.file(nullptr);
    raw.choice("white balance", {"as_shot", "auto", "custom"})
       .number("temperature", 5500).number("tint", 1).placeholder("reprocess raw");
    Section(main, "preview and crop", 0xe7a8).number("preview scale", 0.5).check("crop", false);
    Section(main, "input", 0xe896).choice("input color space", {"sRGB", "ProPhoto RGB", "Adobe RGB"})
        .check("decode transfer function");
    Section(main, "camera", 0xe722).number("film format mm", 35).number("lens blur", 0);
    Section(main, "profiles", 0xe8a1, true)
        .choice("film profile", {"kodak_kodachrome_64", "kodak_portra_400", "kodak_gold_200"})
        .choice("print profile", {"kodak_supra_endura", "kodak_2383"});
    Section(main, "exposure control", 0xe706, true)
        .check("camera auto exposure").number("camera compensation ev", 0)
        .check("print auto compensation").number("print exposure", 1);
    Section(main, "enlarger", 0xe8d4, true).number("print y filter shift", 0).number("print m filter shift", 0);
    Section(main, "scanner", 0xe8fe).number("lens blur", 0).number("unsharp mask", 0);
    Section(main, "output", 0xe898).choice("output color space", {"sRGB", "Display P3", "ProPhoto RGB"})
        .check("encode transfer function");

    auto *film = page(tabs, "FILM");
    Section(film, "halation", 0xe706, true).check("active").number("strength", 1).number("size", 1);
    Section(film, "couplers", 0xe8ab, true).check("active").number("amount", 1).number("diffusion", 1);
    Section(film, "grain", 0xe80a, true).check("active").number("particle area", 0.2).number("blur", 1);
    Section(film, "camera diffusion", 0xe722).check("active", false).number("strength", 1);

    auto *print = page(tabs, "PRINT");
    Section(print, "chemistry", 0xe9d9, true).number("film gamma", 1).number("print gamma", 1);
    Section(print, "glare", 0xe706, true).check("active").number("percent", 0.1).number("blur", 1);
    Section(print, "preflash", 0xe945).number("exposure", 0).number("y filter", 0).number("m filter", 0);
    Section(print, "enlarger diffusion", 0xe8d4).check("active", false).number("strength", 1);

    auto *advanced = page(tabs, "ADVANCED");
    Section(advanced, "spectral upsampling", 0xe9d9, true).choice("method", {"hanatos2025", "mallett2019"});
    Section(advanced, "input gamut compress", 0xe896).check("active").number("threshold", 1);
    Section(advanced, "output gamut compress", 0xe898).check("active").number("threshold", 1);
    Section(advanced, "tune", 0xe9e9).number("contrast", 1).number("saturation", 1);
    Section(advanced, "experimental", 0xe7be).check("debug", false);

    auto *config = page(tabs, "CONFIG");
    Section(config, "gui", 0xe713, true).check("remember directories");
    Section(config, "display", 0xe7f4, true).check("gray 18 canvas").check("paper border");
    Section(config, "napari layers", 0xe81e).placeholder("layers");

    auto *scan = new QCheckBox("scan film");
    scan->setLayoutDirection(Qt::RightToLeft);
    scan->setChecked(true);
    layout->addWidget(scan, 0, Qt::AlignAbsolute | Qt::AlignLeft);
    auto *actions = new QHBoxLayout;
    actions->setSpacing(4);
    for (auto label : {"PREVIEW", "SCAN", "SAVE"}) {
        auto *button = new QPushButton(label);
        button->setProperty("action", true);
        button->setEnabled(false);
        actions->addWidget(button, 1);
    }
    layout->addLayout(actions);
    return panel;
}
