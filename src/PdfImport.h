#pragma once
#include <QString>

namespace PdfImport {
// true si l'application a été compilée avec Qt PDF (nécessaire pour lire le texte d'un PDF)
bool available();
// Extrait le texte du PDF en reconstituant les lignes (et les colonnes des tableaux) d'après la position des lettres.
QString extractText(const QString& path, QString* error);
}
