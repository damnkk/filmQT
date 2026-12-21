#pragma once
#include "engine/Parameters.h"
#include <QWidget>

class QLineEdit;
class Controls final : public QWidget {
    Q_OBJECT
public:
    explicit Controls(const film::Parameters &initial);
    const film::Parameters &parameters() const { return draft; }
    void setPath(const QString &path);

signals:
    void edited();
    void browse();
    void preview();

private:
    film::Parameters draft;
    QLineEdit *filePath = nullptr;
};
