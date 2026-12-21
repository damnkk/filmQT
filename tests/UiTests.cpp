#include "ui/MainWindow.h"
#include "ui/Canvas.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QFile>

struct RecordingRenderer : film::Renderer {
    std::vector<film::RenderRequest> requests;
    void submit(film::RenderRequest request, Completion complete) override {
        requests.push_back(request);
        film::PreviewRenderer{}.submit(std::move(request), std::move(complete));
    }
};

struct TestSurface : PhotoSurface {
    using PhotoSurface::PhotoSurface;
    Viewport view;
    int frames = 0;
    void present(film::Frame) override { ++frames; }
    void setView(const Viewport &next) override { view = next; }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    RecordingRenderer renderer;
    film::Editor editor(renderer);
    TestSurface *surface = nullptr;
    MainWindow window(editor, [&](QWidget *parent) { return surface = new TestSurface(parent); });
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.show();
    app.processEvents();

    QTemporaryDir dir;
    const auto path = dir.filePath("test.ppm");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) qFatal("Cannot create test image");
    file.write("P6\n2 1\n255\nabcdef");
    file.close();
    window.open(path);
    auto *canvas = window.findChild<Canvas *>();
    const auto extent = surface->view.extent;
    for (int factor : {1, 2, 4}) {
        canvas->setZoom(factor);
        if (surface->view.extent != extent || surface->view.destination.width() != 2 * factor)
            qFatal("Unexpected viewport transformation");
    }
    if (renderer.requests.size() != 1) qFatal("Zoom triggered processing");

    window.findChild<QDoubleSpinBox *>("halation.halation_strength.1")->setValue(0.125);
    window.findChild<QSpinBox *>("halation.halation_n_bounces")->setValue(4);
    window.findChild<QComboBox *>("simulation.film_stock")->setCurrentIndex(0);
    window.findChild<QCheckBox *>("camera.auto_exposure")->setChecked(false);
    if (renderer.requests.size() != 5 || surface->frames != 5 || surface->view.destination.width() != 8)
        qFatal("Preview submission or zoom preservation failed");
    const auto &params = renderer.requests.back().parameters;
    if (params.halation.halation_strength != std::array<double, 3>{0.08, 0.125, 0.0} ||
        params.halation.halation_n_bounces != 4 || params.camera.auto_exposure ||
        params.simulation.film_stock != "kodak_ektar_100")
        qFatal("Parameter binding mismatch");

    window.findChild<QCheckBox *>("simulation.auto_preview")->setChecked(false);
    window.findChild<QDoubleSpinBox *>("halation.boost_ev")->setValue(2);
    if (surface->frames != 5) qFatal("Unexpected auto preview");
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "PREVIEW") button->click();
    if (surface->frames != 6 || renderer.requests.back().parameters.halation.boost_ev != 2)
        qFatal("Manual preview mismatch");

    Canvas raster(createRasterSurface);
    raster.resize(400, 300);
    raster.setAttribute(Qt::WA_DontShowOnScreen);
    raster.show();
    const auto image = renderer.requests.back().source;
    raster.present({2, 1, image}, path, true);
    app.processEvents();
    const auto output = raster.grab().toImage();
    if (output.pixelColor(output.width() / 4, output.height() / 2) != QColor('a', 'b', 'c'))
        qFatal("Raster preview does not match decoded RGB pixels");
}
