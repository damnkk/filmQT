#include "ui/MainWindow.h"
#include "ui/Canvas.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QFile>
#include "ui/Controls.h"
#include "ui/VulkanSurface.h"
#include "engine/Engine.h"
#include <QRhiWidget>
#include <QScreen>
#include <QTimer>

static void waitForPaint() {
    QEventLoop loop;
    QTimer::singleShot(500, &loop, &QEventLoop::quit);
    loop.exec();
}

static int testWindowPreview() {
    QTemporaryDir dir;
    QFile file(dir.filePath("preview.ppm"));
    if (!file.open(QIODevice::WriteOnly)) return 6;
    file.write("P6\n2 1\n255\nabcdef");
    file.close();

    film::ImagePtr uploaded;
    auto &engine = film::Engine::instance();
    {
        MainWindow window;
        window.show();
        if (!initializeVulkanEngine(window)) return 12;
        auto scratch = engine.createImage({8, 8}, VK_FORMAT_R16G16B16A16_SFLOAT);
        if (!scratch->m_image || !scratch->m_view || !scratch->m_memory) return 13;
        engine.destroyImage(scratch);
        if (scratch) return 14;
        auto *canvas = window.findChild<Canvas *>();
        auto *autoPreview = window.findChild<QCheckBox *>("simulation.auto_preview");
        auto *boost = window.findChild<QDoubleSpinBox *>("halation.boost_ev");
        int updates = 0;
        QObject::connect(canvas, &Canvas::statusChanged, &window, [&] { ++updates; });
        autoPreview->setChecked(false);
        window.open(file.fileName());
        waitForPaint();
        uploaded = engine.getResultImage();
        if (!uploaded || uploaded->m_currentLayout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) return 7;
        updates = 0;
        boost->setValue(2);
        if (updates != 0) return 15;
        bool clicked = false;
        for (auto *button : window.findChildren<QPushButton *>()) {
            if (button->text() == "PREVIEW") {
                button->click();
                clicked = true;
            }
        }
        if (!clicked || engine.getResultImage() != uploaded || updates != 1) return 8;
        autoPreview->setChecked(true);
        updates = 0;
        boost->setValue(3);
        if (updates != 1 || engine.getResultImage() != uploaded) return 16;
        waitForPaint();
        auto *widget = window.findChild<QRhiWidget *>();
        if (!widget) return 9;
        const auto pixels = widget->grabFramebuffer();
        if (pixels.size() != QSize(2, 1) || pixels.pixelColor(0, 0) != QColor('a', 'b', 'c') ||
            pixels.pixelColor(1, 0) != QColor('d', 'e', 'f')) return 10;
    }
    // This test retains the wrapper beyond Qt device teardown.
    return uploaded->m_image || uploaded->m_device ? 11 : 0;
}

static int testVulkan() {
    Canvas canvas;
    canvas.resize(400, 300);
    canvas.show();
    if (!initializeVulkanEngine(canvas)) return 12;
    film::ImagePtr result;
    auto *widget = canvas.findChild<QRhiWidget *>();
    QTemporaryDir dir;
    QFile rgb(dir.filePath("rgb.ppm")), gray(dir.filePath("gray.pgm"));
    if (!rgb.open(QIODevice::WriteOnly) || !gray.open(QIODevice::WriteOnly)) return 6;
    rgb.write("P6\n2 2\n255\n");
    rgb.write(QByteArray::fromHex("ff000000ff000000ffffffff"));
    rgb.close();
    gray.write("P5\n1 1\n255\n{");
    gray.close();

    using Trigger = film::Engine::Trigger;
    auto &engine = film::Engine::instance();
    film::Parameters params;
    for (int i = 0; i < 4; ++i) {
        if (i == 2) canvas.setZoom(180);
        else {
            const auto path = i == 1 ? QString{} : i == 3 ? gray.fileName() : rgb.fileName();
            const auto trigger = i == 1 ? Trigger::Preview : Trigger::Open;
            if (!engine.dispatchCompute(params, trigger, path.toStdString())) return 4;
            auto gpu = engine.getResultImage();
            if (!gpu || !gpu->m_image || !gpu->m_device || gpu->m_format != VK_FORMAT_R8G8B8A8_UNORM) return 4;
            if (i == 1 && gpu != result) return 4;
            if (i != 1 && gpu->m_currentLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) return 4;
            result = gpu;
            canvas.present(gpu, path);
        }
        waitForPaint();
        if (result->m_currentLayout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL ||
            result->m_access != VK_ACCESS_TRANSFER_READ_BIT) return 5;
        if (widget->fixedColorBufferSize() != (i == 3 ? QSize(1, 1) : QSize(2, 2))) return 1;
        // The desktop compositor can lag Qt submission. Poll the visible region for up to 2s.
        const auto pos = canvas.mapToGlobal(QPoint()) - canvas.screen()->geometry().topLeft();
        const int delta = qRound(widget->width() * canvas.devicePixelRatioF() / 4);
        for (int attempt = 0; ; ++attempt) {
            const auto screen = canvas.screen()->grabWindow(
                0, pos.x(), pos.y(), canvas.width(), canvas.height()).toImage();
            if (screen.isNull()) return 1;
            const QPoint center(screen.width() / 2, screen.height() / 2);
            const auto first = screen.pixelColor(center - QPoint(delta, delta));
            const auto second = screen.pixelColor(center + QPoint(delta, -delta));
            const auto third = screen.pixelColor(center + QPoint(-delta, delta));
            if (i == 3 ? first == QColor(123,123,123) :
                first == QColor(Qt::red) && second == QColor(Qt::green) && third == QColor(Qt::blue)) break;
            if (attempt == 4) {
                qWarning() << "Unexpected preview" << i << pos << widget->geometry()
                           << first << second << third << widget->grabFramebuffer().pixelColor(0,0);
                return 3;
            }
            waitForPaint();
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    if (app.arguments().contains("--window-preview")) return testWindowPreview();
    if (app.arguments().contains("--vulkan")) return testVulkan();
    Controls controls;
    int edits = 0;
    QObject::connect(&controls, &Controls::edited, [&] { ++edits; });
    controls.findChild<QDoubleSpinBox *>("halation.halation_strength.1")->setValue(0.125);
    controls.findChild<QSpinBox *>("halation.halation_n_bounces")->setValue(4);
    controls.findChild<QComboBox *>("simulation.film_stock")->setCurrentIndex(0);
    controls.findChild<QCheckBox *>("camera.auto_exposure")->setChecked(false);
    const auto &params = controls.parameters();
    if (params.halation.halation_strength != std::array<double, 3>{0.08, 0.125, 0.0} ||
        params.halation.halation_n_bounces != 4 || params.camera.auto_exposure ||
        params.simulation.film_stock != "kodak_ektar_100")
        qFatal("Parameter binding mismatch");

    if (edits != 4) qFatal("Expected one signal per edit");
}
