#include "PdfImport.h"

#ifdef CHAUNY_HAS_QTPDF
#include <QPdfDocument>
#include <QPdfSelection>
#include <QRectF>
#include <algorithm>
#include <vector>

namespace {
struct Glyph {
    QString text;
    QRectF rect;
};

QString rebuildPage(QPdfDocument& doc, int page)
{
    const QString all = doc.getAllText(page).text();
    if (all.size() > 40000) return all; // très gros document : on garde le texte brut

    // On garde le texte de pdfium (avec ses espaces) mais on s'appuie sur la position des lettres
    // pour savoir si l'on change de ligne ou si l'on passe à la colonne suivante d'un tableau.
    QString out;
    QRectF last;
    bool pendingBreak = false;
    bool pendingSpace = false;
    for (int i = 0; i < all.size(); ++i) {
        const QPdfSelection sel = doc.getSelectionAtIndex(page, i, 1);
        const QString t = sel.text();
        const QRectF r = sel.boundingRectangle();
        if (t.isEmpty()) continue;
        if (t.trimmed().isEmpty() || r.isEmpty()) {
            if (t.contains('\n') || t.contains('\r')) pendingBreak = true;
            else pendingSpace = true;
            continue;
        }
        if (!last.isNull()) {
            const double h = std::max(last.height(), r.height());
            const bool sameLine = std::abs(r.center().y() - last.center().y()) < h * 0.6;
            const double gap = r.left() - last.right();
            if (!sameLine) out += '\n';
            else if (gap > h * 1.6 || (pendingBreak && gap > 0)) out += " | ";
            else if (pendingSpace || pendingBreak || gap > h * 0.6) out += ' ';
        }
        out += t;
        last = r;
        pendingBreak = pendingSpace = false;
    }
    return out.isEmpty() ? all : out;
}
} // namespace

bool PdfImport::available() { return true; }

QString PdfImport::extractText(const QString& path, QString* error)
{
    QPdfDocument doc;
    if (doc.load(path) != QPdfDocument::Error::None) {
        if (error) *error = "Impossible d'ouvrir ce PDF (fichier abîmé ou protégé par mot de passe).";
        return {};
    }
    QStringList pages;
    for (int p = 0; p < doc.pageCount(); ++p) pages << rebuildPage(doc, p);
    const QString text = pages.join('\n');
    if (text.trimmed().isEmpty() && error)
        *error = "Ce PDF ne contient pas de texte lisible (c'est sans doute une image ou un scan).";
    return text;
}

#else
bool PdfImport::available() { return false; }
QString PdfImport::extractText(const QString&, QString* error)
{
    if (error) *error = "Cette version a été compilée sans le module Qt PDF : la lecture automatique des PDF est indisponible.";
    return {};
}
#endif
