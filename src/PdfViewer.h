#pragma once
#include <QString>

class QWidget;

namespace PdfViewer {
// Ouvre un PDF : visionneuse intégrée si Qt PDF est disponible, sinon le lecteur PDF du système.
void open(const QString& path, const QString& title, QWidget* parent);
}
