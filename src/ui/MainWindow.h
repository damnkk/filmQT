#pragma once
#include "PhotoSurface.h"
#include "editor/Editor.h"
#include <QSplitter>
#include <QTimer>

class Canvas;
class Controls;

class MainWindow final : public QSplitter {
public:
    MainWindow(film::Editor &editor, const SurfaceFactory &createSurface);
    void open(const QString &path);

private:
    void collectFrame();
    film::Editor &editor;
    Canvas *canvas;
    Controls *controls;
    QTimer poll;
    std::uint64_t displayedSource = 0;
};
