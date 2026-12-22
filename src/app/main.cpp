#include "ui/MainWindow.h"
#include "ui/VulkanSurface.h"
#include <QApplication>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    MainWindow window;
    window.show();
    if (!initializeVulkanEngine(window)) return 1;
    if (app.arguments().size() > 1) window.open(app.arguments().at(1));
    return app.exec();
}
