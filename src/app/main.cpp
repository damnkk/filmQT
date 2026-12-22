#include "ui/MainWindow.h"
#include <QApplication>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    film::PreviewRenderer renderer;
    film::Editor editor(renderer);
    MainWindow window(editor, createVulkanSurface);
    window.show();
    if (app.arguments().size() > 1) window.open(app.arguments().at(1));
    return app.exec();
}
