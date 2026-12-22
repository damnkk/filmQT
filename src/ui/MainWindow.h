#pragma once
#include "engine/Engine.h"
#include <QSplitter>

class Canvas;
class Controls;

class MainWindow final : public QSplitter {
public:
    MainWindow();
    void open(const QString &path);

private:
    void preview(film::Engine::Trigger trigger, const QString &path = {});
    Canvas *canvas;
    Controls *controls;
};
